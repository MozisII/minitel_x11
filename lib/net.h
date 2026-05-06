#ifndef NET_H
#define NET_H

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

extern int	nametoaddr M_DEC_PROTO((char *name, struct in_addr *addr));
extern char	*addrtoname M_DEC_PROTO((struct in_addr *addr));
extern char	*addrtonbr M_DEC_PROTO((struct in_addr *addr));
extern char	*nametonbr M_DEC_PROTO((char *name));
extern int	nbrtoaddr M_DEC_PROTO((char *nbr, struct in_addr *addr));
extern char	*nbrtoname M_DEC_PROTO((char *nbr));
extern char	*strtonbr M_DEC_PROTO((char *name));
extern char 	*lst_to_nbrs M_DEC_PROTO((char *lst, char *res));
extern char	*addrtostr M_DEC_PROTO((struct in_addr *addr));
extern int	strtoaddr M_DEC_PROTO((char *str, struct in_addr *addr));

#endif
