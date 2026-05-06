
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


/* This next part use config.h that is generate by configure that's come is *
 * build by autoconf (GNU). It's include always some files.                 *
 */

#include "config.h"

#if defined STDC_HEADERS || defined HAVE_STRING_H
#include <string.h>
# if ! defined STDC_HEADERS && defined HAVE_MEMORY_H
# include <memory.h>
# endif /* !STDC_HEADERS && HAVE_MEMORY_H */

# ifdef HAVE_RINDEX
extern	char	*index M_DEC_PROTO((char *, char *));
extern	char	*rindex M_DEC_PROTO((char *, char *));
# else
#define index strchr
#define rindex strrchr
# endif /* HAVE_RINDEX */

# ifdef HAVE_BCOPY
  extern void	bzero M_DEC_PROTO((char *s, int n));
  extern int	bcmp M_DEC_PROTO((char *s1, char *s2,int n));
  extern void	bcopy M_DEC_PROTO((char *s1, char *s2, int n));
# else
#  ifdef HAVE_MEMMOVE
#  define bcopy(s,d,n) memmove((d), (s), (n))
#  else
#  define bcopy(s,d,n) memcpy((d), (s), (n))
#  endif /* HAVE_MEMMOVE */
# define bcmp(s,d,n) memcmp((d), (s), (n))
# define bzero(s,n) memset((s), 0, (n))
# endif /* HAVE_BCOPY */

#else
#include <string.h>
#endif

#if HAVE_UNISTD_H
#include <sys/types.h>
#include <unistd.h>
#endif

#ifdef TIMES_WITH_SYS_TIME
#include <sys/time.h>
#include <time.h>
#else
#ifdef HAVE_SYS_TIME_H
#include <sys/time.h>
#else
#include <time.h>
#endif
#endif

/* end auto configuration */

#include "mstdio.h"

#define NUMBER_LEN	(29+1)
#define X121_LEN	(1+15+1+1)
#define DATA_LEN	(1+13+1)
#define PASSWD_LEN	(1+13+1)
#define X25_MSG_LEN		(X121_LEN+DATA_LEN+PASSWD_LEN+1+1+1+1+1)

#define M_BSIZE		256

/*	List of unique id for types of commmunication	*/

#define	NO_COM		(-1)
#define	ANY_COM		0
#define	VXX_COM		1
#define	X25_COM		2



#if defined sun || defined __sun__
extern	int	getopt M_DEC_PROTO((int, char *const *, const char *));
extern	int	innetgr M_DEC_PROTO((char *, char *, char *, char *));
extern	int	tolower M_DEC_PROTO((int));
extern	int	toupper M_DEC_PROTO((int));
extern	void	perror M_DEC_PROTO((const char *));

extern	char 	*crypt M_DEC_PROTO((char *, char *));
extern	int	gethostname M_DEC_PROTO((char *, int));

#if (! defined SVR4)
extern	int	send M_DEC_PROTO((int, char *, int, int));
extern	int	ioctl M_DEC_PROTO((int, int, ...));
extern	int	recv M_DEC_PROTO((int, char *, int, int));
#endif
#endif

#ifndef MAXHOSTNAMELEN
#define MAXHOSTNAMELEN 65
#endif
