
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

#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
/*
#include <time.h>
#include <unistd.h>
*/
#include <termios.h>
#include <signal.h>

#include "minitel.h"


static char pseu[]="/dev/ptyXX";

int	open_xterm M_DEC_PROTO((char *));

#ifdef M_USE_PROTOS
int openpseudo  (char **tty)
#else
int	openpseudo(tty)
char	**tty;
#endif
{
int	gotpty = 0;
int	i;
char 	c;
int	res;
static char	nm[4];
struct stat statbuf;
static char hexa[]="0123456789abcdef";

for (c = 'p'; !gotpty && c <= 's'; c++) {
    pseu[sizeof "/dev/pty"-1 ] = c;
    pseu[sizeof "/dev/ptyX"-1 ] = hexa[i=0];
    if (stat(pseu, &statbuf) < 0)
	break;
    for (i = 0; i < 16; i++) {
	pseu[sizeof "/dev/ptyX"-1 ] = hexa[i];
	res = open(pseu, O_RDWR);
	if (res >= 0) {
	    gotpty++;
	    nm[0]=c;
	    nm[1]=hexa[i];
	    break;
	    }
	}
    }
if (!gotpty) {
	show_info('5', "All pseudo terminal in use");
	return -1;
	}
nm[2]='\0';
*tty=nm;
return (res);
}



#ifdef M_USE_PROTOS
int open_xterm  (char *name)
#else
int	open_xterm(name)
char	*name;
#endif
{
int	fils;
char	*nm;
int	master;
char	buf[20],c;
struct termios	b;

if ((master=openpseudo(&nm))<0) {
    perror("master side");
    return (0);
    }

sprintf(buf,"/dev/tty%s",nm);
if ((slave_fd=open(buf, O_RDWR))<0) {
    perror("slave side");
    close(master);
    return (0);
    }

if ((fils=fork())<0) {
    perror("fork xterm ");
    close(master);
    close(slave_fd);
    return (0);
    }

if (fils==0) {
    close(0);
    close(always_fd);
    dup2(null_fd, 0);
    close(null_fd);
    close(to_fd);
    close(slave_fd);
    dup2(master, 1);
    if (master!=1) close(master);
    sprintf(buf,"-S%s1",nm);
    execlp("xterm", "teleinfo", "-name", name, "-geometry", "80x25",
		    buf, NULL);
    show_info('5', "Erreur de lancement du terminal\n");
    exit(-1);
    }
close(master);

if (tcgetattr(slave_fd, &b)) {
	show_error(3,"Cannot get configuration of pseudo term\n");
	}
b.c_iflag=0;
b.c_oflag=0;
b.c_cflag=B1200|CREAD|CLOCAL;
b.c_lflag=0;
b.c_cc[VMIN]=1;
b.c_cc[VTIME]=0;
if (tcsetattr(slave_fd, TCSANOW,  &b)) {
	perror("Can not configure pseudo term");
	}

do read(slave_fd, &c, 1); while (c!='\n');
	
return(fils);
}


#ifdef M_USE_PROTOS
int teleinfo  (void)
#else
int	teleinfo()
#endif
{
return(open_xterm("teleinfo"));
}
#ifdef M_USE_PROTOS
int mixte  (void)
#else
int	mixte()
#endif
{
return(open_xterm("mixte"));
/*
show_info('5', "Passage en mode Mixte non prevue");
return 0;
*/
}

