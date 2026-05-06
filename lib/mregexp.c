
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
#include <malloc.h>

#include "define.h"

#if ! ( defined HAVE_REGEX_H || defined HAVE_REGEXP_H || defined HAVE_RE_COMP )
"Missing regular expression includes"
#else

#ifdef HAVE_REGEXP_H

#define ESIZE	256
static int	exp_len=ESIZE;
static char	*error_msg=NULL;
static char	exp_comp[ESIZE];

static void	decode_error();

#define INIT register char *sp = instring;
#define GETC() (*sp++)
#define PEEKC() (*sp)
#define UNGETC(c) (--sp)
#define RETURN(c) return NULL;
#define ERROR(c) {decode_error(c); return error_msg;}

#include <regexp.h>

#else
# if defined HAVE_REGEX_H
/* HAVE_REGEXP_H */

# include <regex.h>

# endif
#endif

#ifdef HAVE_REGEXP_H
static
#ifdef M_USE_PROTOS
void	decode_error(int c)
#else
void	decode_error(c)
int	c;
#endif
{
switch (c) {
case 11: error_msg="Range endpoint too large"; break;
case 16: error_msg="bad number"; break;
case 25: error_msg="``\\ digit'' out of range"; break;
case 36: error_msg="Illegal or missing delimiter"; break;
case 41: error_msg="No remembered search string"; break;
case 42: error_msg="\\( \\) imbalance"; break;
case 43: error_msg="Too many \\("; break;
case 44: error_msg="More than 2 numbers given in \\{ \\}"; break;
case 45: error_msg="} expected after \\"; break;
case 46: error_msg="First number exceeds second in \\{ \\}"; break;
case 49: error_msg="[] imbalance"; break;
case 50: error_msg=""; break;
default: error_msg="Unknown error";
}
}
#endif

#ifdef M_USE_PROTOS
char	*mreg_comp(char *exp)
#else
char	*mreg_comp(exp)
char	*exp;
#endif
{
#ifdef HAVE_REGEXP_H
char	*msg;


if (!(msg=compile(exp, exp_comp, &exp_comp[exp_len], '\0')))
    return msg;
if (*msg)
    return msg;

error_msg= "mreg_comp: regular expression too long !";
return error_msg;

#else
# if defined HAVE_REGEX_H || defined HAVE_RE_COMP

return re_comp(exp);

# endif
#endif

}

#ifdef M_USE_PROTOS
int	mreg_exp(char *str)
#else
int	mreg_exp(str)
char	*str;
#endif
{
#ifdef HAVE_REGEXP_H

return(step(str, exp_comp));

#else
# if defined HAVE_REGEX_H || defined HAVE_RE_COMP

return(re_exec(str));

# endif
#endif
}


#endif  /* ! defined (HAVE_REGEX_H || HAVE_REGEXP_H || HAVE_RE_COMP ) */
