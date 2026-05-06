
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

#include "proto.h"

#include <stdio.h>
#include <stdlib.h>
#include <X11/Xlib.h>
#include <X11/StringDefs.h>
#include <X11/Intrinsic.h>


#include <fcntl.h>
#include <sys/types.h>
#include <netinet/in.h>

#include "minitel.h"
#include "mfcntl.h"
#include "modem.h"
#include "win.h"
#include "jdefs.h"

typedef enum e_jpeg_stat {
	Jpeg_Off,
	Jpeg_First_FF,
	Jpeg_On,
	Jpeg_FF,
	Jpeg_Data,
	Jpeg_EOI,
	} t_jpeg_stat;
static t_jpeg_stat		jpeg_phase;

static FILE 	*jpeg_tmp=NULL;
static unsigned char	jpeg_hi;
static int	jpeg_len;
static int	wait_jpeg_lo;
static int	jpeg_code;
static int	jpeg_height, jpeg_width;
static Colormap	cmap;

typedef enum e_what_need {
	J_No,
	J_Hi,
	J_Lo,
	J_Skip,
	J_Prec,
	J_Height,
	J_Width,
	} t_what_need;
static t_what_need	what_need;

static int already_allocat=0;
int nbr_cols=200;

static long	get_2bytes M_DEC_PROTO((unsigned char c));
static void	add_jpeg_file M_DEC_PROTO((unsigned char c));
static void	parse_len M_DEC_PROTO((unsigned char c));

static
#ifdef M_USE_PROTOS
long	get_2bytes(unsigned char c)
#else
long	get_2bytes(c)
unsigned char	c;
#endif
{
if (wait_jpeg_lo) {
    wait_jpeg_lo=0;
    return (jpeg_hi<<8) + c;
    }
jpeg_hi=c;
wait_jpeg_lo=1;
return (-1L);
}

static
#ifdef M_USE_PROTOS
void	add_jpeg_file(unsigned char c)
#else
void	add_jpeg_file(c)
unsigned char	c;
#endif
{
if (!jpeg_tmp) return;
putc((int)c, jpeg_tmp);
}

static
#ifdef M_USE_PROTOS
void	parse_len(unsigned char c)
#else
void	parse_len(c)
unsigned char c;
#endif
{
switch (what_need) {
case J_No:
    what_need=J_Hi;
    wait_jpeg_lo=0;
    break;
case J_Hi:
    what_need=J_Lo;
   (void) get_2bytes(c);
    break;
case J_Lo:
    jpeg_len=get_2bytes(c)-2;
    if (jpeg_code==0xc0) {
	what_need=J_Prec;
	}
    else {
	what_need=J_Skip;
	}
    break;
case J_Skip:
    if ((--jpeg_len)<=0) {
	jpeg_code=0;
	what_need=J_No;
	}
    break;
case J_Prec:
    jpeg_len--;
    what_need=J_Height;
    break;
case J_Height:
    jpeg_len--;
    if ((jpeg_height=get_2bytes(c))>=0) {
	what_need=J_Width;
	}
    break;
case J_Width:
    jpeg_len--;
    if ((jpeg_width=get_2bytes(c))>=0) {
      what_need=J_Skip;
      if (jpeg_px!=None && jpeg_gc!=None) {
	int i, j, l, h;

	may_have_jpeg_flag=1;
	l=jpeg_width/8 + cur_x;
	h=jpeg_height/10 + cur_y;
	if (l==cur_x || h==cur_y) break;
	if (l>(L_VIDEOTEX+1)) l=L_VIDEOTEX+1;
	if (h>H_VIDEOTEX) h=H_VIDEOTEX;
	  
	XSetBackground(dpy, jpeg_gc, Pblack);
	XSetForeground(dpy, jpeg_gc, Pwhite);
	XSetClipMask(dpy, jpeg_gc, None);
	XSetFillStyle(dpy, jpeg_gc,FillOpaqueStippled);
	XSetStipple(dpy, jpeg_gc, void_jpeg_px);
	XFillRectangle(dpy, jpeg_px, jpeg_gc,
			    (cur_x-1)*car_larg, cur_y*car_haut,
			    (jpeg_width/8)*car_larg,
			    (jpeg_height/10)*car_haut);

	for (i=cur_x; i<l; i++) {
	    for (j=cur_y; j<h; j++) {
		plan_attrib[i][j].jeu|=JEU_JPEG;
		}
	    }
	w_update_zone(cur_x, cur_y, l-cur_x, h-cur_y);
	}
      }
    break;
	
default: /* ? ? ! ? ! ? !  */
    break;
    }
}




#ifdef M_USE_PROTOS
int	ext_jpeg  (unsigned char c)
#else
int	ext_jpeg(c)
unsigned  char c;
#endif
{

if (what_need!=J_No) {
    parse_len(c);
    add_jpeg_file(c);
    return 1;
    }

if (c==0xff) {
    if (jpeg_phase==Jpeg_Off) {
      jpeg_phase=Jpeg_First_FF;
      }
    else {
      add_jpeg_file(c);
      if (jpeg_phase==Jpeg_Data || jpeg_phase==Jpeg_EOI) {
	jpeg_phase=Jpeg_EOI;
	}
      else {
	jpeg_phase=Jpeg_FF;
	}
      }
    return 1;
    }

if (jpeg_phase==Jpeg_Off)
	return 0;

if (jpeg_phase==Jpeg_First_FF) {
  if (c==0xd8) {
    reset_jpeg();
    if (!(jpeg_tmp=tmpfile())) {
      show_info(4, "Can't create tmp file for Jpeg decoding, will skip it");
      }
    add_jpeg_file(0xFF);
    add_jpeg_file(c);
    jpeg_phase=Jpeg_On;
    jpeg_code=0;
    (void)alloc_jpeg_ctx();
    return 1;
    }
  jpeg_phase=Jpeg_Off;
  return 0;
  }

add_jpeg_file(c);

if (jpeg_phase==Jpeg_FF) {
  switch(c) {
  case 0xc0:	/* SOFx */
  case 0xc1:
      /*size*/
      jpeg_code=0xc0;
      parse_len(c);
      break;
  case 0xc2:
  case 0xc3:

  case 0xc5:	/* SOFx */
  case 0xc6:
  case 0xc7:

  case 0xc9:	/* SOFx */
  case 0xca:
  case 0xcb:

  case 0xcd:	/* SOFx */
  case 0xce:
  case 0xcf:
      show_info('4', "Reception d'une image d'un format nom supporte (0x%x)",
		     (int)c);
      parse_len(c);
      break;
      

  case 0xc8:	/* JPG */
      parse_len(c);
      break;

  case 0xc4:	/* DHT */
      parse_len(c);
      break;

  case 0xcc:	/* DAC */
      parse_len(c);
      break;

  case 0xd0:
  case 0xd1:	/* RST? */
  case 0xd2:
  case 0xd3:
  case 0xd4:
  case 0xd5:
  case 0xd6:
  case 0xd7:
  case 0x01:	/* TEM */
      break;

  case 0xd8:	/* SOI */
      show_info('9', "Read two time Jpeg SOI");
      break;
  case 0xd9:	/* EOI */
      jpeg_phase=Jpeg_Off;
      (void)rewind(jpeg_tmp);
      fprintf(stderr, "Mustn't pass by here !!\n");
      if (jpeg_px!=None && jpeg_gc!=None) {
	(void)jdmain(0, nbr_cols, 1, 0, (nbr_cols<24), 1,
			jpeg_px, jpeg_gc, dpy, car_larg/8,
			jpeg_tmp, cur_x, cur_y, jpeg_pixels);
	}
      reset_jpeg();
      break;
  case 0xda:	/* SOS */
      jpeg_phase=Jpeg_Data;
      parse_len(c);
      break;
  case 0xdb:	/* DQT */
      parse_len(c);
      break;
  case 0xdc:	/* DNL */
  case 0xdd:	/* DRI */
  case 0xde:	/* DHP */
  case 0xdf:	/* EXP */
  case 0xe0:	/* APP0 */
  case 0xef:	/* APP15 */
      parse_len(c);
      break;
  case 0xf0:	/* JPG0 */
  case 0xfd:	/* JPG13 */
  case 0xfe:	/* COM */
      parse_len(c);
      break;
  default:
      parse_len(c);
      break;
      }
  }
else {
  if (jpeg_phase==Jpeg_EOI) {
      if (c==0xd9) {
	(void)rewind(jpeg_tmp);
	if (jpeg_px!=None && jpeg_gc!=None) {
	  (void)jdmain(0, nbr_cols, 1, 0, (nbr_cols<24), 1,
			  jpeg_px, jpeg_gc, dpy, car_larg/8,
			  jpeg_tmp, cur_x, cur_y, jpeg_pixels);
	  }
	reset_jpeg();
	}
      else {
	    jpeg_phase=Jpeg_Data;
	  }
      return 1;
      }
  }
jpeg_phase==Jpeg_On;
return 1;
}

void	reset_jpeg M_DEC_PROTO((void))
{
jpeg_phase=Jpeg_Off;
if (jpeg_tmp) fclose(jpeg_tmp);
jpeg_tmp=NULL;
jpeg_hi=0;
jpeg_len=0;
wait_jpeg_lo=0;
what_need=J_No;
jpeg_code=0;
jpeg_height=jpeg_width=0;
}

void	quitte_jpeg M_DEC_PROTO((void))
{
if (already_allocat && nbr_cols>2) {
    XFreeColors(dpy, cmap, jpeg_pixels, nbr_cols, 0L);
    already_allocat=0;
    }
}


int	alloc_jpeg_ctx M_DEC_PROTO((void))
{

if (jpeg_gc==None) {
  if ((jpeg_gc=XCreateGC(dpy, ecran_w, 0L, NULL))==None) {
    show_info('4', "Can't allocate Graphic Context for jpeg\n\
ignoring image");
    return (-1);
    }
  }

if (jpeg_px==None) {
  jpeg_px=XCreatePixmap(dpy, ecran_w, ew_width, ew_height, depth);
  if (jpeg_px==None) {
    show_info('4', "Can't allocate pixmap for jpeg\n");
    XFreeGC(dpy, jpeg_gc);
    jpeg_gc=None;
    return (-1);
    }
  else {
    XSetForeground(dpy, jpeg_gc, Pblack);
    XFillRectangle(dpy, jpeg_px, jpeg_gc, 0, 0, ew_width, ew_height);
    }
  }

if (!already_allocat) {
  XColor	colors[256];
  XWindowAttributes	win_atr;
  int			nbr_cells;
  int			i;
  unsigned long		pmr[1];
  int			res;

  already_allocat=1;
  XGetWindowAttributes(dpy, ecran_w, &win_atr);
  nbr_cells=XCellsOfScreen(win_atr.screen);
  cmap=win_atr.colormap;
  if (nbr_cells<nbr_cols) nbr_cells=2;
  else nbr_cells=nbr_cols;
  if (nbr_cells>2) {
    do {
      res=XAllocColorCells(dpy, cmap, False, pmr, 0,
				jpeg_pixels, nbr_cells);
      if (!res)
	nbr_cells/=1.3;
    } while (nbr_cells>2 && !res);
    }
  if (nbr_cells>2) {		/* use Black and White */
    nbr_cols=nbr_cells;

    for (i=0; i<nbr_cells; i++) {
	colors[i].pixel=jpeg_pixels[i];
	colors[i].flags=DoRed|DoBlue|DoGreen;
	colors[i].red=colors[i].blue=colors[i].green
		  = ((unsigned short)((255*i)/(nbr_cells-1)))*0x100;
	}
    XStoreColors(dpy, cmap, colors, nbr_cells);
    }
  else {
    nbr_cols=nbr_cells=2;
    jpeg_pixels[0]=Pblack;
    jpeg_pixels[1]=Pwhite;
    }
  }
return 0;
}
