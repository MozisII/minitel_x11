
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
#include <ctype.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <malloc.h>
#include <errno.h>

#include "define.h"

#ifdef M_USE_PROTOS
int	nametoaddr(char *name, struct in_addr *addr)
#else
int	nametoaddr(name, addr)
char	*name;
struct in_addr	*addr;
#endif
{
struct hostent	*hp;

if ((hp=gethostbyname(name))==NULL)
    return(-1);
bcopy((char *)hp->h_addr_list[0], (char *)addr, hp->h_length);
return 0;
}

#ifdef M_USE_PROTOS
char	*addrtoname(struct in_addr *addr)
#else
char	*addrtoname(addr)
struct in_addr	*addr;
#endif
{
static struct hostent	*hp;

if ((hp=gethostbyaddr((char *)addr, sizeof(*addr), AF_INET))==NULL)
    return NULL;
return hp->h_name;
}

#ifdef M_USE_PROTOS
char	*addrtonbr(struct in_addr *addr)
#else
char	*addrtonbr(addr)
struct in_addr	*addr;
#endif
{
return(inet_ntoa(*addr));
}

#ifdef M_USE_PROTOS
char	*nametonbr(char *name)
#else
char	*nametonbr(name)
char	*name;
#endif
{
struct in_addr	addr;
if (nametoaddr(name, &addr))
    return NULL;
return (addrtonbr(&addr));
}

#ifdef M_USE_PROTOS
int	nbrtoaddr(char *nbr, struct in_addr *addr)
#else
int	nbrtoaddr(nbr, addr)
char	*nbr;
struct in_addr	*addr;
#endif
{
unsigned long *tmp=(unsigned long *)addr;
long *tmp2=(long *)addr;

if (!isdigit(*nbr)) return (-1);
*tmp=inet_addr(nbr);
if (*tmp2== -1L) return (-1);
return (0);
}

#ifdef M_USE_PROTOS
char	*nbrtoname(char *nbr)
#else
char	*nbrtoname(nbr)
char	*nbr;
#endif
{
struct in_addr	addr;

if (nbrtoaddr(nbr, &addr)) return NULL;
return addrtoname(&addr);
}

#ifdef M_USE_PROTOS
char	*strtonbr(char *name)
#else
char	*strtonbr(name)
char	*name;
#endif
{
if (isdigit(*name)) {
    struct in_addr	addr;

    if (nbrtoaddr(name, &addr))
	return(NULL);
    return(addrtonbr(&addr));
    }
return(nametonbr(name));
}

#ifdef M_USE_PROTOS
char 	*lst_to_nbrs(char *lst, char *res)
#else
char 	*lst_to_nbrs(lst, res)
char	*lst, *res;
#endif
{
char 	*s, *d, *n;
int	flag;
char	*buf;

flag=0;
*res='\0';
if (!*lst) return res;

if (!(buf=malloc(strlen(lst)))) {
    perror("minitel lib: lst_to_nbrs malloc()");
    return res;
    }
for (s=lst; *s; s++) {
    if (isspace(*s)) continue;	/* remove leading tags and spaces */
    for (n=s; *n && !isspace(*n); n++);	/* find end of name */
    if (!*n) flag=1;			/* if end  of string then flag it */
    else *n='\0';			/* else mark en of word */
    if ((d=strtonbr(s))) {		/* take nbr */
    	strcat(res, d);
	if (flag) break;		/* no more hosts */
	strcat(res, " ");
	}
    else {	
    	perror("minitel lib: lst_to_nbrs strtonbr()");	/* say unknown host */
	if (flag) break;		/* of host not identifiable */
    	}
    s=n;				/* s is incr. by in for(;;) */
    }
return res;
}

#ifdef M_USE_PROTOS
char	*addrtostr(struct in_addr *addr)
#else
char	*addrtostr(addr)
struct in_addr	*addr;
#endif
{
char	*p;
if ((p=addrtoname(addr)))
    return p;
if ((p=addrtonbr(addr)))
    return p;
return NULL;

}


#ifdef M_USE_PROTOS
int	strtoaddr(char *str, struct in_addr *addr)
#else
int	strtoaddr(str, addr)
char		*str;
struct in_addr	*addr;
#endif
{
char	*p;
if (!(p=strtonbr(str))) return (-1);
return nbrtoaddr(p, addr);
}

