
/*
  Copyright 1992 Sylvain Meunier

  Permission to use, copy, modify, distribute, and sell this software and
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

#include "define.h"

unsigned char	make_key_char M_DEC_PROTO ((unsigned long lk));

/****************************************************************************/
/* you must configure the return value of function make_key, it use to      */
/* identify clients. If not all world clients could use tour server         */
/****************************************************************************/

#ifdef M_USE_PROTOS
void	make_key(unsigned long seed, unsigned char *src, unsigned char *res)
#else
void	make_key(seed, src, res)
unsigned long	seed;
unsigned char	*src, *res;
#endif
{
int	i, j;

bcopy((char *)src, (char *)res, 12);
 
/* anything to make 12 char from 12 char + 1 long */
}

/****************************************************************************/
/*************              END OF CONFIG                 *******************/
/****************************************************************************/


#ifdef M_USE_PROTOS
unsigned char	make_key_char(unsigned long lk)
#else
unsigned char	make_key_char(lk)
unsigned long	lk;
#endif
{
unsigned char	k;
k=(((lk>>8) & 0x7f)^((lk>>24) & 0x75)) & 0x7F;
return(k);
}

#ifdef M_USE_PROTOS
long    char2long(unsigned char *buf)
#else
long    char2long(buf)
unsigned char   *buf;
#endif
{
return (buf[0]| ((long)buf[1]<<8)| ((long)buf[2]<<16) |((long)buf[3]<<24));
}

#ifdef M_USE_PROTOS
char    *long2char(long l, char * msg)
#else
char    *long2char(l, msg)
long    l;
char	*msg;
#endif
{

msg[0]=(l>>0) & 0xff;
msg[1]=(l>>8) & 0xff;
msg[2]=(l>>16) & 0xff;
msg[3]=(l>>24) & 0xff;

return msg;
}

