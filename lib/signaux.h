#ifndef SIGNAUX_H
#define SIGNAUX_H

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


extern void  (*siginstall M_DEC_PROTO((int sig, RETSIGTYPE (*fct)())))();

#if defined ( _ANSI_C_ )  && defined ( SVR4 )
typedef struct {                /* signal set type */
	unsigned long   __sigbits[4];
	} sigset_t;

extern int kill M_DEC_PROTO((pid_t, int));
extern int sigaddset M_DEC_PROTO((sigset_t *, int));
extern int sigemptyset M_DEC_PROTO((sigset_t *));
extern int sigprocmask M_DEC_PROTO((int, const sigset_t *, sigset_t *));
#endif

#endif
