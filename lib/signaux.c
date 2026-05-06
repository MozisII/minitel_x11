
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
#include "config.h"

#include <stdio.h>
#include <signal.h>
#include <errno.h>

#if _ANSI_C_ && defined ( SVR4 )
typedef struct {                /* signal set type */
        unsigned long   __sigbits[4];
} sigset_t;

#ifndef _SIGACTION_
#define _SIGACTION_
struct  sigaction  {
        int sa_flags;
        RETSIGTYPE (*sa_handler)();
        sigset_t sa_mask;
        int sa_resv[2];
};
#endif
extern int sigaction M_DEC_PROTO((int, const struct sigaction *, struct sigaction *));
extern int sigemptyset M_DEC_PROTO((sigset_t *));

#endif

#include "define.h"

#ifdef M_USE_PROTOS
void (*siginstall(int sig, RETSIGTYPE (*fct)()))()
#else
void (*siginstall(sig, fct))()
int	sig;
RETSIGTYPE	(*fct)();
#endif
{
struct sigaction act, oact;
int	res;

act.sa_handler=fct;
sigemptyset(&act.sa_mask);
/*act.sa_flags=SA_SIGINFO;*/
act.sa_flags=0;
if ((res=sigaction(sig, &act, &oact))) {
    perror("siginstall");
    return NULL;
    }
return oact.sa_handler;
}

