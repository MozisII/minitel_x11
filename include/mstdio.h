#ifndef MSTDIO_H
#define MSTDIO_H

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

#include <sys/types.h>
#include <stdio.h>

#if defined sun || defined __sun__
extern	int	_filbuf M_DEC_PROTO((FILE *));
extern	int	_flsbuf M_DEC_PROTO((unsigned int, FILE *));
extern	int	fclose M_DEC_PROTO((FILE *));
extern	int	fflush M_DEC_PROTO((FILE *));
extern	int	fgetc M_DEC_PROTO((FILE *));
extern	int	fprintf M_DEC_PROTO((FILE *, const char *, ...));
extern	int	fputs M_DEC_PROTO((const char *, FILE *));
extern	int	fscanf M_DEC_PROTO((FILE *, const char *, ...));
extern	int	fseek M_DEC_PROTO((FILE *, long int, int));
extern	int	sscanf M_DEC_PROTO((const char *, const char *, ...));
extern	int	ungetc M_DEC_PROTO((int, FILE *));
extern	int	ftruncate M_DEC_PROTO((int, off_t));

#if ( ! defined SVR4 )
# include <varargs.h>
extern	int	vfprintf M_DEC_PROTO((FILE *, const char *, va_list));
extern	int	vsprintf M_DEC_PROTO((char *, const char *, va_list));
extern	void	rewind M_DEC_PROTO((FILE *));
extern	size_t	fwrite M_DEC_PROTO((const void *, size_t, size_t, FILE *));
#endif		/* ! SVR4 */
#endif	/* sun || __sun__ */

#if defined ( _SVR4_ ) || defined ( SVR4 )
extern	char	*tmpnam M_DEC_PROTO((char *));
extern	char	*tempnam M_DEC_PROTO((const char *, const char *));
extern	FILE	*fdopen M_DEC_PROTO((int, const char *));
extern	int	fileno M_DEC_PROTO((FILE *));
#endif	/* ANSI SVR4 */

#endif
