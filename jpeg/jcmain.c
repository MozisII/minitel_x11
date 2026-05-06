/*
 * jcmain.c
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

#include "define.h"

#include "../client/minitel.h"

#include "jinclude.h"
#include <fcntl.h>		/* to declare setmode() */
#include <setjmp.h>


#ifdef INCLUDES_ARE_ANSI
#include <stdlib.h>		/* to declare exit() */
#endif

#include <X11/Xlib.h>	
#include <X11/Xutil.h>	


#include "jversion.h"		/* for version message */


static Drawable		j_draw_w=None;
static Display		*j_dpy=NULL;
static int		j_src_x=1, j_src_y=1, j_scalep=1;
static unsigned long	*j_pixels;
static XImage		*j_ximg=NULL;
static int		posy;
static int		ll, hh;
static GC		j_gc;
static int		j_nbr_cols;

extern jmp_buf		setjmp_buffer;   /* for return to caller */

static JSAMPLE * rescale;	/* => maxval-remapping array */

/*
 * This routine gets control after the input file header has been read.
 * It must determine what output JPEG file format is to be written,
 * and make any other compression parameter changes that are desirable.
 */

METHODDEF void
c_ui_method_selection (compress_info_ptr cinfo)
{
  /* If the input is gray scale, generate a monochrome JPEG file. */
  if (cinfo->in_color_space == CS_GRAYSCALE)
    j_monochrome_default(cinfo);
  /* For now, always select JFIF output format. */
#ifdef JFIF_SUPPORTED
  jselwjfif(cinfo);
#else
  You shoulda defined JFIF_SUPPORTED.   /* deliberate syntax error */
#endif
}



/*
 * The main program.
 */

GLOBAL int
jcmain (int smooth, int nbr_cols, int quality, int max_mem, int optimize, int restart, Drawable given_draw_w, GC jpeg_gc, Display *given_display, int given_scalep, FILE *outfile, int given_src_x, int given_src_y, int given_w, int given_h,  unsigned long *given_pixels)
{

  struct Compress_info_struct cinfo;
  struct Compress_methods_struct c_methods;
  struct External_methods_struct e_methods;

  j_dpy=given_display;
  j_draw_w=given_draw_w;
  j_gc=jpeg_gc;
  j_src_x=given_src_x;
  j_src_y=given_src_y;
  j_scalep=given_scalep;
  j_pixels=given_pixels;
  j_nbr_cols=nbr_cols;
  j_src_x--;
  j_src_x*=8;
  j_src_y*=10;
  ll=given_w*8;
  hh=given_h*10;


  /* Set up links to method structures. */
  cinfo.methods = &c_methods;
  cinfo.emethods = &e_methods;


  /* (Re-)initialize the system-dependent error and memory managers. */
  jselerror(cinfo.emethods);	/* error/trace message routines */
  jselmemmgr(cinfo.emethods);	/* memory allocation routines */

  cinfo.methods->c_ui_method_selection = c_ui_method_selection;

  j_c_defaults(&cinfo, 75, FALSE); /* default quality level = 75 */

  j_monochrome_default(&cinfo);

  if (max_mem>0) {
    cinfo.emethods->max_memory_to_use = max_mem;
    }


  if (optimize) {
#ifdef ENTROPY_OPT_SUPPORTED
    cinfo.optimize_coding = TRUE;
#else
    fprintf(stderr, "%s: sorry, entropy optimization was not compiled\n",
	    "minitel/jcmain");
#endif
    }

  if (quality>0) {
    j_set_quality(&cinfo, quality, FALSE);
    }

  if (restart >=0) {
    cinfo.restart_in_rows = (int) restart;
    }

  if (smooth>=0) {
    cinfo.smoothing_factor = smooth;
    }

  /* Scan command line: set up compression parameters, input & output files. */

  cinfo.input_file = NULL;	/* default input file */
  cinfo.output_file = outfile;	/* always the output file */

#ifdef USE_SETMODE		/* need to hack file mode? */
  setmode(fileno(stdin), O_BINARY);
  setmode(fileno(stdout), O_BINARY);
#endif


    if (j_draw_w == None) {
       j_draw_w=DefaultRootWindow(j_dpy);
       }

    XSetFillStyle(j_dpy, j_gc, FillSolid);
    if (j_ximg==NULL) {
	if ((j_ximg=XGetImage(j_dpy, j_draw_w, 0,0, ll*j_scalep, hh*j_scalep,
				     AllPlanes, ZPixmap)) ==NULL) {
	    fprintf(stderr,"Can't allocate image get JPEG bricks\n");
	    exit (1);
	    }
	}


  jselrppm(&cinfo);

  /* Do it to it! */

  if (!setjmp(setjmp_buffer)) {
    jpeg_compress(&cinfo);
    }
  else { 
    (*cinfo.emethods->free_all)(); /* clean up memory allocation & tmp files */
    }

  XDestroyImage(j_ximg);
  j_ximg=NULL;

  /* All done. */
  return 0;
}

METHODDEF void
get_scaled_gray_row (compress_info_ptr cinfo, JSAMPARRAY pixel_row)
{
  register JSAMPROW ptr0;
  register long col;

  
  ptr0 = pixel_row[0];
  for (col = 0; col < cinfo->image_width; col++) {
    *ptr0++ = rescale[XGetPixel(j_ximg, col*j_scalep, posy)];
    }
  posy+=j_scalep;
}

/*
 * Read the file header; return image size and component count.
 */

METHODDEF void
input_init (compress_info_ptr cinfo)
{
  unsigned int w, h, maxval;


  w = ll;
  h = hh;
  maxval = j_nbr_cols;
  posy=0;

  cinfo->input_components = 1;
  cinfo->in_color_space = CS_GRAYSCALE;

  /* Compute the rescaling array if necessary */
  {
    INT32 val, half_maxval;

    /* On 16-bit-int machines we have to be careful of maxval = 65535 */
    rescale = (JSAMPLE *) (*cinfo->emethods->alloc_small)
			((size_t) (((long) 256 + 1L) * SIZEOF(JSAMPLE)));
    half_maxval = maxval / 2;
    for (val = 0; val <= (INT32) maxval; val++) {
      /* The multiplication here must be done in 32 bits to avoid overflow */
      rescale[j_pixels[val]] = (JSAMPLE) ((val * MAXJSAMPLE + half_maxval) / maxval);
    }
  }

  cinfo->image_width = w;
  cinfo->image_height = h;
  cinfo->data_precision = BITS_IN_JSAMPLE;
}


/*
 * Finish up at the end of the file.
 */

METHODDEF void
input_term (compress_info_ptr cinfo)
{
  /* no work (we let free_all release the workspace) */
}


/*
 * The method selection routine for PPM format input.
 * Note that this must be called by the user interface before calling
 * jpeg_compress.  If multiple input formats are supported, the
 * user interface is responsible for discovering the file format and
 * calling the appropriate method selection routine.
 */

GLOBAL void
jselrppm (compress_info_ptr cinfo)
{
  cinfo->methods->input_init = input_init;
  cinfo->methods->get_input_row = get_scaled_gray_row;
  cinfo->methods->input_term = input_term;
}

