#ifndef JDEFS_H
#define JDEFS_H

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

extern int jcmain M_DEC_PROTO((int smooth, int nbr_cols, int quality, int max_mem, int optimize, int restart, Drawable given_draw_w, GC jpeg_gc, Display *given_display, int given_scalep, FILE *outfile, int given_src_x, int given_src_y, int given_w, int given_h,  unsigned long *given_pixels));

extern int jdmain M_DEC_PROTO((int block_smoothing, int nbr_cols, int grayscale, int max_mem, int dither, int two_pass, Drawable given_draw_w, GC jpeg_gc, Display *given_display, int given_scalep, FILE *infile, int given_dest_x, int given_dest_y, unsigned long *given_pixels));

#endif
