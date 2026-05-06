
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

#include "define.h"

#include "unique_id.h"


#define MAX_SYS_LEN	16
#define MAX_ID_LEN	(UNIQUE_ID_LEN-MAX_SYS_LEN)

#include <sys/utsname.h>

#if defined sun || defined __sun || defined __sun__
# if defined SVR4

#include	<sys/systeminfo.h>


char    *get_unique_id M_DEC_PROTO((void))
{
static	char	unique_id[UNIQUE_ID_LEN];

bzero(unique_id, sizeof(unique_id));

if (sysinfo(SI_SYSNAME, unique_id, MAX_SYS_LEN)) {
  perror( "miniteld: sysinfo(SI_SYSNAME, buf, n) ");
  }

if (sysinfo(SI_HW_SERIAL, &unique_id[MAX_SYS_LEN], MAX_ID_LEN)) {
  perror( "miniteld: sysinfo(SI_HW_SERIAL, buf, n) ");
  }

/*fprintf(stderr, "SI_HW_SERIAL=%s\n", &unique_id[MAX_SYS_LEN]);*/

return unique_id;
}

# else 	/* defined SVR4 */


#include	<sys/utsname.h>

char    *get_unique_id M_DEC_PROTO((void))
{
static	char	unique_id[UNIQUE_ID_LEN];
struct utsname	name;

bzero(unique_id, sizeof(unique_id));


if (uname(&name)) {
    perror("get_unique_id(): uname() ");
    sprintf(name, "SunOS");
    }
else {
    strncpy(unique_id, name.sysname, MAX_SYS_LEN);
    }

sprintf(&unique_id[MAX_SYS_LEN], "%x", gethostid());

/*fprintf(stderr, "SI_HW_SERIAL=%s\n", &unique_id[MAX_SYS_LEN]);*/

return unique_id;
}
# endif	/* SVR4 */

#else 	/* defined sun || defgined __sun || defined __sun__ */

# if defined hpux || defined __hpux__ || defined __hpux || defined HPUX

#include	<sys/utsname.h>


char    *get_unique_id M_DEC_PROTO((void))
{
static	char	unique_id[UNIQUE_ID_LEN];
struct utsname	name;

bzero(unique_id, sizeof(unique_id));


if (uname(&name)) {
    perror("get_unique_id(): uname() ");
    sprintf(name, "HP-UX 1234567890");
    }
else {
    strncpy(unique_id, name.sysname, MAX_SYS_LEN);
    strncpy(&unique_id[MAX_SYS_LEN], name.idnumber, MAX_ID_LEN);
    }


/*fprintf(stderr, "SI_HW_SERIAL=%s\n", &unique_id[MAX_SYS_LEN]);*/

return unique_id;
}


# else	/* defined hpux || defined __hpux__ || defined __hpux || defined HPUX */

#  if defined linux || defined __linux__ || defined __linux || defined LINUX


/* CAUTION CAUTION CAUTION CAUTION CAUTION CAUTION CAUTION CAUTION CAUTION 
 * this part of source is not tested (nor been compiled).
 */

#include	<sys/utsname.h>
#include	"net.h"


char    *get_unique_id M_DEC_PROTO((void))
{
static	char	unique_id[UNIQUE_ID_LEN];
struct utsname	name;
char	hname[256];
char	*hid;

bzero(unique_id, sizeof(unique_id));


if (uname(&name)) {
    perror("get_unique_id(): uname() ");
    sprintf(name, "LINUX");
    }
else {
    strncpy(unique_id, name.sysname, MAX_SYS_LEN);
    }

if (gethostname(hname, 255)) {
    perror("miniteld: get_unique_id() : gethostname() ");
    fprintf(stderr, "assume tempory state\n");
    strncpy(&unique_id[MAX_SYS_LEN], "123456790", MAX_ID_LEN);
    }
else {
    if ((hid=nametonbr(hname))) {
	strncpy(&unique_id[MAX_SYS_LEN], hid, MAX_ID_LEN);
	}
    else {
	perror("miniteld: get_unique_id() : nametonbr()");
	fprintf(stderr,
		"Your IP adresse is probably not defined for your host\n");
	fprintf(stderr, "assume tempory state\n");
	strncpy(&unique_id[MAX_SYS_LEN], "1234567902", MAX_ID_LEN);
	}
    }

return unique_id;
}


#  else /*defined linux || defined __linux__ || defined __linux || defined LINUX*/



 You must defined for your system a methode to retriew a unique id in the world
 of your system has for previous systems

#  endif /*defined linux || defined __linux__ || defined __linux || defined LINUX*/
# endif /* defined hpux || defined __hpux__ || defined __hpux || defined HPUX */

#endif 	/* sun */
