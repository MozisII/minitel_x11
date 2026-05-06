#ifndef MFCNTL_H
#define MFCNTL_H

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
#include <sys/stat.h>
#include <sys/time.h>

#if defined sun || defined __sun__
extern	int	lstat M_DEC_PROTO((const char *, struct stat *));
extern	int	select M_DEC_PROTO((int, fd_set *, fd_set *, fd_set *, struct timeval *));
#ifndef SVR4
extern	time_t	time M_DEC_PROTO((time_t *));
#endif
#endif

#endif


