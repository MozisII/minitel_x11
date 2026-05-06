#ifndef MSOCKET_H
#define MSOCKET_H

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

#if defined sun || __sun__
extern	int	accept M_DEC_PROTO((int, struct sockaddr *, int *));
extern	int	bind M_DEC_PROTO((int, struct sockaddr *, int));
extern	int	connect M_DEC_PROTO((int, struct sockaddr *, int));
extern	int	getpeername M_DEC_PROTO((int, struct sockaddr *, int *));
extern	int	getsockname M_DEC_PROTO((int, struct sockaddr *, int *));
extern	int	listen M_DEC_PROTO((int, int));
extern	int	socket M_DEC_PROTO((int, int, int));
#ifndef SVR4
extern	int	setsockopt M_DEC_PROTO((int, int, int, const char *, int));
#endif
#endif

#endif
