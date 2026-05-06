#ifdef SVR4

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

#include <stdio.h>
#include <string.h>
#include <memory.h>


#ifdef M_USE_PROTOS
void	bzero(char *s, int n)
#else
void	bzero(s, n)
char	*s;
int	n;
#endif
{
(void)memset(s, 0, n);
}

#ifdef M_USE_PROTOS
int	bcmp(char *s1, char *s2,int n)
#else
int	bcmp(s1, s2, n)
char	*s1, *s2;
int	n;
#endif
{
return memcmp(s2, s1, n);
}


#ifdef M_USE_PROTOS
void	bcopy(char *s1, char *s2, int n)
#else
void	bcopy(s1, s2, n)
char	*s1, *s2;
int	n;
#endif
{
(void)memmove(s2, s1, n);
}

#endif
