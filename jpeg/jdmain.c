/*
 * jdmain.c
 *
 * Copyright (C) 1991, 1992, Thomas G. Lane.
 * This file is part of the Independent JPEG Group's software.
 * For conditions of distribution and use, see the accompanying README file.
 *
 */

/*
  Copyright 1992-1993 Sylvain Meunier

  Permission to use, copy, modify and distribute this software and
  its documentation for any purpose is hereby granted without fee,
  provided that the above copyright notice appear in all copies and that
  both that copyright notice and this permission notice appear in
  supporting documentation, and that the name of Sylvain Meunier not be used
  in advertising or publicity pertaining to distribution of the software
  without specific, written prior permission.  Sylvain Meunier makes no
  representations about the suitability of this software for any purpose.
  It is provided "as is" without express or implied warranty.

  Sylvain Meunier disclaims all warranties with regard to this software,
  including all implied warranties of merchantability and fitness, in no
  event shall Sylvain Meunier be liable for any special, indirect or
  consequential damages or any damages whatsoever resulting from loss of use,
  data or profits, whether in an action of contract, negligence or other
  tortious action, arising out of or in connection with the use or performance
  of this software.
*/


#include "../client/minitel.h"

#include "define.h"
#include "jinclude.h"
#include <stdlib.h>		/* to declare exit() */
#include <setjmp.h>

#include "jversion.h"		/* for version message */

#include <X11/Xlib.h>	
#include <X11/Xutil.h>	


static Drawable		j_draw_w=None;
static Display		*j_dpy=NULL;
static int		j_dest_x=1, j_dest_y=1, j_scalep=1;
static unsigned long	*j_pixels;
static XImage		*j_ximg=NULL;
static int		posy;
static int		ll, hh;
static GC		j_gc;

extern jmp_buf setjmp_buffer;   /* for return to caller */

GLOBAL void
jselwwin PP((decompress_info_ptr cinfo));


/* This routine gets control after the input file header has been read.
 * It must determine what output file format is to be written,
 * and make any other decompression parameter changes that are desirable.
 */

METHODDEF void
d_ui_method_selection (decompress_info_ptr cinfo)
{
cinfo->out_color_space = CS_GRAYSCALE;

jselwwin(cinfo);
}



/*
 * Optional routine to display a percent-done figure on stderr.
 * See jddeflts.c for explanation of the information used.
 */

#ifdef PROGRESS_REPORT

METHODDEF void
progress_monitor (decompress_info_ptr cinfo, long loopcounter, long looplimit)
{
  if (cinfo->total_passes > 1) {
    fprintf(stderr, "\rPass %d/%d: %3d%% ",
	    cinfo->completed_passes+1, cinfo->total_passes,
	    (int) (loopcounter*100L/looplimit));
  } else {
    fprintf(stderr, "\r %3d%% ",
	    (int) (loopcounter*100L/looplimit));
  }
  fflush(stderr);
}

#endif



/*
 * The main program.
 */

GLOBAL int
jdmain ( int block_smoothing, int nbr_cols, int grayscale, int max_mem,
	 int dither, int two_pass, Drawable given_draw_w, GC jpeg_gc,
	 Display *given_display, int given_scalep, FILE *infile,
	 int given_dest_x, int given_dest_y, unsigned long *given_pixels)
{
  struct Decompress_info_struct cinfo;
  struct Decompress_methods_struct dc_methods;
  struct External_methods_struct e_methods;
  char	in_buffer[JPEG_BUF_SIZE + MIN_UNGET];


  cinfo.input_buffer = in_buffer;
  cinfo.bytes_in_buffer = 0;
	
  /* Set up links to method structures. */
  cinfo.methods = &dc_methods;
  cinfo.emethods = &e_methods;

  {
    /* (Re-)initialize the system-dependent error and memory managers. */
    jselerror(cinfo.emethods);	/* error/trace message routines */
    e_methods.trace_level = 0;
    e_methods.num_warnings = 0;

    jselmemmgr(cinfo.emethods);	/* memory allocation routines */
    cinfo.methods->d_ui_method_selection = d_ui_method_selection;

    /* Set up default JPEG parameters. */
    j_d_defaults(&cinfo, FALSE);

    /* Scan command line options, adjust parameters */

    cinfo.do_block_smoothing = block_smoothing;

    if (nbr_cols>0) {
	cinfo.desired_number_of_colors = nbr_cols;
	cinfo.quantize_colors = TRUE;
	}

    cinfo.out_color_space = grayscale;

    if (max_mem>0)
	cinfo.emethods->max_memory_to_use = max_mem;

    cinfo.use_dithering = dither;

    cinfo.two_pass_quantize = two_pass;

    j_draw_w = given_draw_w;
    j_dpy = given_display;
    j_scalep = given_scalep;
    j_pixels = given_pixels;
    j_gc = jpeg_gc;

  }

    cinfo.input_file = infile;	/* default input file */
    cinfo.output_file = stdout;	/* always the output file */

    if (j_draw_w == None) {
       j_draw_w=DefaultRootWindow(j_dpy);
       }

    XSetFillStyle(j_dpy, j_gc, FillSolid);
    if (j_ximg==NULL) {
#ifdef FAST_XIMG
      if (win_atr.depth==8) {
	int	bpl=j_scalep*8*win_atr.depth/8;
	char *data= (char *)malloc(j_scalep*8*bpl);

	if (!data) {
	  fprintf(stderr,"Can't allocate data create JPEG bricks\n");
	  exit(1);
	  }
	if (!(j_ximg=XCreateImage(j_dpy, win_atr.visual, win_atr.depth, ZPixmap,
					 0, data, j_scalep*8, j_scalep*8,
					 8, bpl))) {
	  fprintf(stderr,"Can't allocate image create JPEG bricks\n");
	  exit (1);
	  }
	  j_ximg->bitmap_bit_order=MSBFirst;
      } else
#endif
        {
	if ((j_ximg=XGetImage(j_dpy, j_draw_w, 0,0, j_scalep*8, j_scalep*8,
				     AllPlanes, ZPixmap)) ==NULL) {
	    fprintf(stderr,"Can't allocate image get JPEG bricks\n");
	    exit (1);
	    }
	}
      }


  cinfo.desired_number_of_colors = nbr_cols;
  cinfo.quantize_colors = TRUE;
  
  jselrjfif(&cinfo);

#ifdef PROGRESS_REPORT
  /* Start up progress display, unless trace output is on */
  if (e_methods.trace_level == 0)
    dc_methods.progress_monitor = progress_monitor;
#endif



/*  fscanf(cinfo.input_file,"%d %d", &dest_x, &dest_y);*/
  j_dest_x=given_dest_x;
  j_dest_y=given_dest_y;
  j_dest_x--;
  j_dest_x*=8;
  j_dest_y*=10;

  /* Do it to it! */
  if (!setjmp(setjmp_buffer)) {
    jpeg_decompress(&cinfo);
    }
  else {
    (*cinfo.emethods->free_all)(); /* clean up memory allocation & tmp files */
    }

#ifdef PROGRESS_REPORT
  /* Clear away progress display */
  if (e_methods.trace_level == 0) {
    fprintf(stderr, "\r                \r");
    fflush(stderr);
  }
#endif

  XDestroyImage(j_ximg);
  j_ximg=NULL;

  /* All done. */
  return 0;
}

int	jread(file, buf, len)
FILE	*file;
char	*buf;
int	len;
{
long	current;
int	fd;
int	readed;

fd=fileno(file);

readed=((int)fread((void *) (buf), (size_t) 1, (size_t) (len), (file)));
/*fprintf(stderr,"Read %d\n",readed);*/
return(readed);
}

/*
 * Write the file header.
 */

METHODDEF void
output_init (decompress_info_ptr cinfo)
{
int	lmax, hmax;
lmax=40-(j_dest_x/8);
hmax=25-(j_dest_y/10);
posy=0;
ll=cinfo->image_width/8;
if (ll>lmax) ll=lmax;
hh=cinfo->image_height/10;
if (hh>hmax) hh=hmax;
  if (cinfo->out_color_space == CS_GRAYSCALE) {
    XRectangle	rtg;
    rtg.x=0; rtg.y=0; rtg.width=ll*8*j_scalep; rtg.height=hh*10*j_scalep;

    XSetClipRectangles(j_dpy, j_gc, j_dest_x*j_scalep, j_dest_y*j_scalep,
			      &rtg, 1, Unsorted);
/*
    fprintf(cinfo->output_file, "%d %d\n", ll, hh);
*/
  } else if (cinfo->out_color_space == CS_RGB) {
    /* emit header for raw PPM format */
    ERREXIT(cinfo->emethods, "X11 output must be grayscale");
  } else {
    ERREXIT(cinfo->emethods, "X11 output must be grayscale");
  }
}



METHODDEF void
put_gray_rows (decompress_info_ptr cinfo, int num_rows,
	       JSAMPIMAGE pixel_data)
{
  unsigned long pix;
  int	i,j;
  register long col, row;
#ifdef FAST_XIMG
  char *data=(char *)j_ximg->data;
#endif
  long	j_scalep8=j_scalep*8;
  long width = cinfo->image_width;
  long col0, row0;
 
num_rows=((posy+num_rows)>(hh*10))?(hh*10-posy):num_rows;
width=ll*8;

#ifdef FAST_XIMG
if (j_ximg->depth==8) {
  for (row0 = 0; row0 <num_rows; row0+=row) {
    for (col0 = 0; col0 <width; col0+=col) {
      for (row = 0; (row<8) && (row+row0) < num_rows; row++) {
	for (col = 0; (col < 8) && (col+col0)<width; col++) {
	  pix= j_pixels[ GETJSAMPLE( pixel_data[0][row+row0][col0+col])];
	  for (j=0; j<j_scalep; j++)
	    for (i=0; i<j_scalep; i++)
	      data[((j_scalep*row+j)*8+col)*j_scalep + i]=pix;
	      /*XFlush(j_dpy);*/
	  }
	}
      XPutImage(j_dpy, j_draw_w, j_gc, j_ximg, 0,0,
		     (j_dest_x+col0)*j_scalep, (j_dest_y+posy)*j_scalep,
		     j_scalep8, j_scalep8);
      if (((posy+1)/10) != ((posy+row+1)/10)) {
      /*
	int x=(j_dest_x+col0)/8+1;

	plan_jpeg[x/32][(j_dest_y+posy)/10]|=(1<<(x % 32));
	plan_attrib[(j_dest_x+col0)/8+1][(j_dest_y+posy)/10].jeu|=JEU_JPEG;
	*/

	/*
	fprintf(outfile, " %d,%d", (j_dest_x+col0)/8+1, (j_dest_y+posy)/10);
	fflush(outfile);
	*/
	}

      }

    if (((posy+1)/10) != ((posy+row+1)/10)) {
    /*
      fprintf(outfile, "\n");
      */
      w_update_zone(j_dest_x/8+1, (j_dest_y+posy)/10, ll, 1);
      }

      posy+=row;
    }
  } else
#endif
  {

  for (row0 = 0; row0 <num_rows; row0+=row) {
    for (col0 = 0; col0 <width; col0+=col) {
      for (row = 0; (row<8) && (row+row0) < num_rows; row++) {
	for (col = 0; (col < 8) && (col+col0)<width; col++) {
	  pix= j_pixels[ GETJSAMPLE( pixel_data[0][row+row0][col0+col])];
	  for (j=0; j<j_scalep; j++)
	    for (i=0; i<j_scalep; i++)
	      XPutPixel(j_ximg, col*j_scalep+i, row*j_scalep+j, pix);
	      /*XFlush(j_dpy);*/
	  }
	}
      XPutImage(j_dpy, j_draw_w, j_gc, j_ximg, 0,0,
		     (j_dest_x+col0)*j_scalep, (j_dest_y+posy)*j_scalep,
		     j_scalep8, j_scalep8);
      if (((posy+1)/10) != ((posy+row+1)/10)) {
      /*
	int x=(j_dest_x+col0)/8+1;

	plan_jpeg[x/32][(j_dest_y+posy)/10]|=(1<<(x % 32));
	plan_attrib[(j_dest_x+col0)/8+1][(j_dest_y+posy)/10].jeu|=JEU_JPEG;
	*/
	/*
	fprintf(outfile, " %d,%d", (j_dest_x+col0)/8+1, (j_dest_y+posy)/10);
	fflush(outfile);
	*/
	}
      }
    if (((posy+1)/10) != ((posy+row+1)/10)) {
    /*
      fprintf(outfile, "\n");
      */
      w_update_zone(j_dest_x/8+1, (j_dest_y+posy)/10, ll, 1);
      }

      posy+=row;
    }
  }

}



/*
 * Write the color map.
 * For X11 output, we just remember to demap the output data!
 */

METHODDEF void
put_color_map (decompress_info_ptr cinfo, int num_colors, JSAMPARRAY colormap)
{
/*
  if (cinfo->out_color_space == CS_RGB)
    cinfo->methods->put_pixel_rows = put_demapped_rgb;
  else
    cinfo->methods->put_pixel_rows = put_demapped_gray;
*/
}


/*
 * Finish up at the end of the file.
 */

METHODDEF void
output_term (decompress_info_ptr cinfo)
{
/*
  fprintf(cinfo->output_file,".\n");
  fflush(cinfo->output_file);
*/
}


/*
 * The method selection routine for X11 format output.
 * This should be called from d_ui_method_selection if X11 output is wanted.
 */

GLOBAL void
jselwwin (decompress_info_ptr cinfo)
{
  cinfo->methods->output_init = output_init;
  cinfo->methods->put_color_map = put_color_map;
  cinfo->methods->put_pixel_rows = put_gray_rows;
  cinfo->methods->output_term = output_term;
}

