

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


/*
#define X25_DEBUG
*/

#include "proto.h"

#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/errno.h>
#include <ctype.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <sys/param.h>
#include <sys/socket.h>
#include <sys/protosw.h>
#include <sys/socketvar.h>
#include <net/if.h>
#include <sundev/syncstat.h>
#ifdef SVR4
#ifndef MLEN
#define MLEN (128-12-4)
#endif
#else
#include <sys/mbuf.h>
#endif
#ifndef _IOR
#include <sys/ioccom.h>
#endif
#include <netx25/x25_pk.h>
#include <netx25/x25_ctl.h>
#include <netx25/x25_ioctl.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>

#include "define.h"
#include "key.h"
#include "mregexp.h"
#include "net.h"
#include "signaux.h"
#include "mfcntl.h"
#include "msocket.h"
#include "modem.h"
#include "x25.h"
#include "x29.h"
#include "v23.h"
#include "miniteld.h"

/*static struct sgttyb   x29tty;*/
extern int	errno;

extern debug_level;
extern	int	sock;

static CONN_DB	 remote;

static void	x25_will_end M_DEC_PROTO((void));
static char	hex M_DEC_PROTO((char d));
static int	char2bcd M_DEC_PROTO((char *s, char *d));
static char	*x25_format_nbr M_DEC_PROTO((char *nbr));
int		x25_main_loop M_DEC_PROTO((int dummy_sock, char *buf_Tx, int max_Tx));
int		x25_send_data M_DEC_PROTO((unsigned char *buf, int len, int m_pck));
int		x25_send_qual M_DEC_PROTO((char *buf, int len, int m_pck));
int		x25_echo M_DEC_PROTO((char *buf, int len));

int		x25_connecte_cl M_DEC_PROTO((int slot));
int		x25_ask_svc M_DEC_PROTO((int slot, int choix));
void		x25_update_files M_DEC_PROTO((void));
int		x25_close M_DEC_PROTO((int slot, int flag));
int		x25_open M_DEC_PROTO((int slot));
int		x25_check_auth M_DEC_PROTO((int slot, struct in_addr *remhost, char *name, char *nbr_base));
t_in_out	*x25_init M_DEC_PROTO((void));
t_service	*x25_lst_svc M_DEC_PROTO((void));

t_in_out	x25_in_out = {
	X25_COM,
	x25_update_files,
	x25_check_auth,
	x25_open,
	x25_connecte_cl,
	x25_close,
	x25_lst_svc,
	x25_ask_svc,
	0,
	"",
	};

static char	buf_Rx[MAXX29BUF+1];	/* 1=lead_bitmap byte (Q/M... bits) */

static t_service	service_root;
static t_x25_svc_lst	*service_lst=NULL;
static int		nbr_service=0;

static int		time_to_leave;


static int	cl_sock, remote_sock;

#define perrord(level, info)	if (errno<sys_nerr) \
				    errord(level, "%s : %s\n", \
					    info, sys_errlist[errno]);
/******************************************************************************/

#ifdef M_USE_PROTOS
t_in_out *x25_init  (void)
#else
t_in_out	*x25_init()
#endif
{

service_root.first=NULL;
service_root.info[1]=0;
service_lst=NULL;
nbr_service=0;

(void)x25_update_files();

return(&x25_in_out);
}

#ifdef M_USE_PROTOS
int x25_check_auth  (int slot, struct in_addr *remhost, char *name, char *nbr_base)
#else
int	x25_check_auth(slot, remhost, name, nbr_base)
int	slot;			/* client slot */
struct	in_addr *remhost;		/* remote client host */
char	*name;
char	*nbr_base;
#endif
{
FILE	*auth_file;
long	h;
char	*pc;
char	flag;
char	group[64];
char	host[MAXHOSTNAMELEN+1];
struct in_addr	host_addr;
char	pattern[90];
char	pattern2[92];
char	line[256];
int	duree;
int	fin;
int	line_no;
int	found;
char	*nbr, *p;
int	i;

/* verify and make clean string addr from asked number */
if (!(nbr=x25_format_nbr(nbr_base))) return(-3);

/* initialise x25 structure */
strncpy(fils[slot].info.x25_info.number, nbr, X121_LEN);
strncpy(fils[slot].info.x25_info.info_compl, p=nbr_base+1+strlen(nbr_base), 13);
strncpy(fils[slot].info.x25_info.passwd, p+=1+strlen(p), 13);
p+=1+strlen(p);
fils[slot].info.x25_info.fast_select= *(p+3);
fils[slot].pid=0;
fils[slot].info.x25_info.x25_fd=(-1);

/* init pavi */
init_pavi(&fils[slot].info.x25_info.pavi, p, *nbr);

/* only to format and initialise */
if (!remhost || !name) return(0);

if (isalpha(*nbr)) {			/* no named service for moment */
	return(-1);
	}
/* open configuration/autorization file */
if (!(auth_file=fopen(auth_file_name, "r"))) {
    fprintf(stderr,"can't open authority file %s\n",auth_file_name);
    exit(-1);
    }

h=time(NULL);
LOGINFO((log_file,"%24.24s %8.8s@%s ask %20s ",ctime(&h), name,
			   addrtostr(remhost),
			   fils[slot].info.x25_info.number));

/* search begin of X25 autorization section */
for (line_no=0, found=0; fgets(line, 256, auth_file)!=NULL; line_no++)
    if (!strcmp(line, "X25_START_OF_AUTH\n")) {
	found=1;
	break;
	}

if (!found) {
    fprintf(stderr, "Can't find start of X25 Authorization in %s\n", auth_file_name);
    LOGINFO((log_file,"Can't find start of X25 Authorization in %s\n", auth_file_name));
    LOGFLUSH;
    fclose(auth_file);
    return(-2);
    }

/* read X25 autorization section */
fin=0;
for (line_no=0; fgets(line, 256, auth_file)!=NULL && !fin; line_no++) {
    if (*line=='#' || *line=='\n' || *line=='\t' || *line==' ') continue;
    line[strlen(line)-1]='\0';	/* remove queuing \n */
    if (!strcmp(line,"X25_END_OF_AUTH")) break;

/* lien format: +/!host name pattern time */
    if ((i=sscanf(line, "%c%s %s %s %d\n",	/* could have 4 or 5 args */
		     &flag, host, group, pattern, &duree))<4) {
	fprintf(stderr,
		"Uncomplete line '%s' at line no %d, only %d parm readed\n",
		line, line_no, i);
	continue;
	}
    else if (i==4)	/* if no 'duree' arg then no time limit */
	duree=0;
/* is host matching ? */
    if (*host=='@') {	/* netgroup @net_group */
#ifdef HAVE_INNETGR
	if (!innetgr(&(host[1]), addrtostr(remhost), NULL, NULL))
	    continue;
#endif
	}
    else {	/* hostname */
	if(strncmp("default", host, MAXHOSTNAMELEN)) {	/* default */
        /* get host by IP number. */
	    if (strtoaddr(host, &host_addr)) {
	    	perror("miniteld: nametoaddr(hostlist)");
		continue;
		}
	    if (bcmp((char *)remhost,
		     (char *)&host_addr,
		     sizeof(remhost))) /* effectif hostname */
		continue;
	    }
	}
/* is name matching ? */
    if (*group=='@') {	/* netgroup @net_group */
#ifdef HAVE_INNETGR
	if (!innetgr(&(group[1]), addrtostr(remhost), name, NULL))
	    continue;
#endif
	}
    else {	/* username */
	if (strncmp(name, group, 8))	/* effectif username */
	    if(strncmp("default", group, 8))	/* default */
		continue;
	}
/* is number pattern matching ? */
    pattern2[0]='^';
    pattern2[1]='\0';
    strcat(pattern2, pattern);
    strcat(pattern2,"$");
    if ((pc=(char *)mreg_comp(pattern2))) {
	fprintf(stderr, "Error on pattern \"%s\" line %d : %s\n",
			pattern2, line_no, pc);
	continue;
	}

    if (mreg_exp(fils[slot].info.x25_info.number)) {
	switch (flag) {
	case '+':	fin=1;break;
	case '!':	fin=1; duree= (-1); break;
	default:
	    fprintf(stderr, "Error on sign \"%c\" line %d : %s\n",
			    flag, line_no,  pc);
	    continue;
	    }
	}
    else continue;
    }
 
if (!fin)
    duree=(-1);
fclose(auth_file);
LOGINFO((log_file,"%s\n", (duree>=0)?"Succeed":"Reject"));
LOGFLUSH;

return(duree);

}


#ifdef M_USE_PROTOS
void x25_update_files  (void)
#else
void	x25_update_files()
#endif
{
FILE	*auth_file;
t_x25_svc_lst	*ptr, *last;
t_service_elm	*elm, *lelm;
int	line_no, found;
char	line[256];
char	str[256];

/* free previous infos */
for (ptr=service_lst; ptr; ptr=ptr->next)
    free(ptr);

for (elm=service_root.first; elm; elm=elm->next)
    free(elm);
/* init struct */
service_lst=NULL;
service_root.first=NULL;
service_root.info[1]=0;
service_root.info[0]=X25_NAME;
nbr_service=0;
strncpy(service_root.nom,"Services X25", 48);


x25_in_out.available=0;
*x25_in_out.see_also='\0';

/* open configuration/autorization/service file */
if (!(auth_file=fopen(auth_file_name, "r"))) {
    fprintf(stderr,"can't open authority file %s\n", auth_file_name);
    exit(-1);
    }

/* parse file */
for (line_no=0, found=0; fgets(line, 256, auth_file)!=NULL; line_no++) {
    if (*line=='#' || *line=='\n' || *line=='\t' || *line==' ') continue;
/* is X25 available ? */
    if (!strncmp(line, "X25_AVAILABLE", 13)) {
	found|=1;	/* X25 available flag found */
	if (sscanf(line, "X25_AVAILABLE %s", str)!=1)
	    fprintf(stderr, "Miss argument of X25 available in %s\n",
			    auth_file_name);
	else {
	    char *p=str;

	    while (*p && !x25_in_out.available) {
		struct in_addr	addr;
		char	*txt;

		if (!*(txt=next_txt(&p))) break;
		if (strtoaddr(txt, &addr)) {
		    perror("miniteld x25: strtoaddr error");
		    fprintf(stderr, "miniteld x25: can't convert %s\n", txt);
		    continue;
			}
		if (!bcmp((char *)&local_host_addr,
			  (char *)&addr,
			  sizeof(addr)))
		    x25_in_out.available=1;
		}
	    }
	continue;
	}
/* other serveurs to test */
    if (!strncmp(line, "X25_SEE_ALSO", 12)) {
    	char	hostlst[256];

	found|=2;	/* X25 see also list found */
	if (sscanf(line, "X25_SEE_ALSO %[^\n]", hostlst)>0) {
	    (void)lst_to_nbrs(hostlst, x25_in_out.see_also);
	    }
	else {
	    *x25_in_out.see_also='\0';
	     /*
	   fprintf(stderr, "Error of  X25 see also in %s\n",
			    auth_file_name);*/
	   }
	continue;
	}
    if (found==3) break;
    }
if (!(1 & found))
    fprintf(stderr, "Can't find X25 available in %s\n", auth_file_name);
if (!(2 & found))
    fprintf(stderr, "Can't find X25 also in %s\n", auth_file_name);

LOGFLUSH;

if (!x25_in_out.available) {
    fclose(auth_file);
    return;
    }

(void)rewind(auth_file);

    /* search begining of services */
for (line_no=1; fgets(line, 256, auth_file)!=NULL; line_no++)
    if (!strcmp("X25_START_OF_SERVICE\n", line)) break;

if (!strcmp("X25_START_OF_SERVICE\n", line)) {		/* begining of info */
    for (; fgets(line, 256, auth_file)!=NULL; line_no++) {
	if (*line=='#' || *line=='\n' || *line=='\t' ||*line==' ') continue;
	if (!strcmp("X25_END_OF_SERVICE\n", line)) break;

	if ((ptr=(t_x25_svc_lst *)malloc(sizeof(t_x25_svc_lst)))==NULL) {
		perror("Can't malloc for service entry");
		break;
		}
	/* limits are hard coded but must be like in modem.h */
	*(ptr->name)='\0';
	*(ptr->data)='\0';
	*(ptr->passwd)='\0';
	*(ptr->adr)='\0';
	bcopy("2T00", ptr->flags, sizeof(ptr->flags));
errord(5,"service line:%s: will be...\n", line);
	if (sscanf(line, "%16[0-9#*] %4s %ld ,%64[^,\n],%13[^,\n],%13[^\n]",
			 	ptr->adr, ptr->flags, &ptr->duree, ptr->name,
				ptr->data, ptr->passwd)<4) {
	    free(ptr);
	    errord(5,"... an ERROR\n");
	    continue;
	    }

errord(5, "Service: %s/%4.4s/%ld/%s/%s/%s\n", 
			 	ptr->adr, ptr->flags, ptr->duree, ptr->name,
				ptr->data, ptr->passwd);
	if (!service_lst) {
	    ptr->next=NULL;
	    last=service_lst=ptr;
	    }
	else {
	    last->next=ptr;
	    ptr->next=NULL;
	    last=ptr;
	    }

	if ((elm=(t_service_elm *)malloc(sizeof(t_service_elm)))==NULL) {
	    perror("Can't malloc for service entry");
	    break;
	    }
	strcpy(elm->nom, ptr->name);
	(void)long2char(ptr->duree, elm->duree);
	if (!service_root.first) {
	    elm->next=NULL;
	    lelm=service_root.first=elm;
	    }
	else {
	    lelm->next=elm;
	    elm->next=NULL;
	    lelm=elm;
	    }
	nbr_service++;
	service_root.info[1]=(char)(nbr_service % 256);
	}
    }
else {
    fprintf(stderr, "miniteld: No X25 services start point found\n");
    LOGINFO((log_file, "miniteld: No X25 services start point found\n"));
    }
(void)long2char(time(NULL), service_root.key);

LOGFLUSH;
fclose(auth_file);
}

#ifdef M_USE_PROTOS
int x25_ask_svc  (int slot, int choix)
#else
int	x25_ask_svc(slot, choix )
int	slot, choix;
#endif
{
long	h;
int	i;
char	*nbr;
t_x25_svc_lst	*ptr;

fils[slot].pid=0;
fils[slot].info.x25_info.x25_fd=(-1);

for (ptr=service_lst,i=1; ptr && i<choix; ptr=ptr->next,i++);
if (!ptr) {
errord(0, "inconsistance de chainage des service X25 %d/%d elements\n",
	  i, nbr_service);
    return(-3);
    }
if (!(nbr=x25_format_nbr(ptr->adr))) return(-3);

strncpy(fils[slot].info.x25_info.number, nbr, X121_LEN);
strncpy(fils[slot].info.x25_info.info_compl, ptr->data, 13);
strncpy(fils[slot].info.x25_info.passwd, ptr->passwd, 13);
fils[slot].info.x25_info.fast_select=ptr->flags[3]-'0';

init_pavi(&fils[slot].info.x25_info.pavi, svc_pavi(ptr->flags), *nbr);

fils[slot].choix=(char *)ptr;

h=time(NULL);
LOGINFO((log_file, "%24.24s %8.8s@%s service %s\n",
		  ctime(&h), fils[slot].name, fils[slot].host,
		  ptr->name));
LOGFLUSH;

return(ptr->duree);
}

#ifdef M_USE_PROTOS
t_service *x25_lst_svc  (void)
#else
t_service	*x25_lst_svc()
#endif
{
return(&service_root);
}

#ifdef M_USE_PROTOS
int x25_open  (int slot)
#else
int	x25_open(slot)
int	slot;
#endif
{
int	need_header=1, record_size=128;
int	s;


#ifndef X25_DEBUG
if ((s=socket(AF_X25, SOCK_STREAM, 0))<0) {
    perror("socket(AF_X25, SOCK_STREAM, 0) ");
    return(OPEN_E_HS);
    }

if (ioctl(s, X25_HEADER, &need_header)<0) {
    perror(" X25_HEADER");
    return(OPEN_E_HS);
    }

if (ioctl(s, X25_RECORD_SIZE, &record_size)<0) {
    perror(" X25_RECORD_SIZE");
    return(OPEN_E_HS);
    }
#else
s=0;
#endif
/*
if (fcntl(s, O_NDELAY, 0)) {
    perror(" O_NDELAY ");
    return(OPEN_E_HS);
    }
*/
fils[slot].info.x25_info.x25_fd=s;
return(OPEN_FREE);
}

#ifdef M_USE_PROTOS
int x25_close  (int slot, int flag)
#else
int	x25_close(slot, flag)
int	slot, flag;
#endif
{
int	q_bit;
int	s;
short	cc;
char	buf[1];

if ((s=fils[slot].info.x25_info.x25_fd)>=0) {
    if (flag>0) {
	q_bit = 1 << Q_BIT;
	if (ioctl(s, X25_SEND_TYPE, &q_bit)) 
	    perror("X25_SEND_TYPE Q_BIT ");
	buf[0] = 1;
	cc = send(s, buf, 1, 0);
	}
    close(s);
    }

close(fils[slot].fd);
fils[slot].info.x25_info.x25_fd=(-1);
return(0);
}


#ifdef M_USE_PROTOS
int x25_connecte_cl  (int slot)
#else
int	x25_connecte_cl(slot)
int	slot;
#endif
{
int	len;
int	s;
t_x25_client_info	*info;
char	*host;
unsigned long	h;
int	pid, i;
char	buf[128];

info=&fils[slot].info.x25_info;

connect_time=h=time(NULL);
LOGINFO((log_file,"%24.24s %8.8s@%s connected on  %20s\n",
			   ctime(&h),
			   fils[slot].name,
			   fils[slot].host,
			   info->number));
LOGFLUSH;

if ((fils[slot].pid=pid=fork())<0) {	/* erreur */
    perror("can't fork");
    return (-1);
    }

if (pid) {		/* father */
    errord(2,"child running\n");
    return(0);
    }

errord(2,"Yes I am\n");

s=info->x25_fd;

host=(*info->number=='*' ||*info->number=='#')?(&info->number[1]):info->number;

bzero((char *)&remote, sizeof(CONN_DB));
remote.data[0] = '\1';

if ((remote.hostlen = char2bcd(host, remote.host))<=0) 
    return(-1);

if (*info->passwd) {
    bcopy(info->passwd,
	  (char *)(&remote.data[4]),
	  len=strlen(info->passwd));
    }
else {
    bcopy(info->info_compl,
	  (char *)(&remote.data[4]),
	  len=strlen(info->info_compl));
    }
remote.datalen = 4+len;

(void)siginstall(SIGPIPE, exit);
(void)siginstall(SIGUSR1, exit);

setsid();		/* detach from father control */
#ifdef toto
i=0;
if (ioctl(s, TIOCNOTTY, &i)<0) {	/* attach to fd */
    perror("ioctl(tty, TIOCNOTTY, 0)");
    exit(1);
    }
#endif

cl_sock=fils[slot].fd;
#ifndef X25_DEBUG
if (connect(s, (struct sockaddr *)&remote, sizeof(remote))) {
    if (errno==ECONNREFUSED) {
	buf[0]=M_CONNECT_FAIL;
	errord(2,"say connect refused\n");
	if (tell_fd(cl_sock, buf, 1)!=1)
	    exit (0);
	errord(5,"Exiting\n");
	exit(1);
	}
    perror("refused");
    buf[0]=M_CONNECT_FAIL;
    errord(2,"say connect refused\n");
    if (tell_fd(cl_sock, buf, 1)!=1)
	exit (0);
    exit(1);
    }

#endif
LOGCLOSE;

(void)siginstall(SIGHUP, exit);
(void)siginstall(SIGTERM, exit);

close(sock);
remote_sock=s;

for (i=0; i<QUEUE_SIZE; i++)
    if (fils[i].status!=S_FREE && i!=slot)
	close(fils[i].fd);

buf[0]=M_CONNECT;
buf[1]=X25_COM;
errord(2,"say connected on x25 com\n");
if (tell_fd(cl_sock, buf, 2)!=2)
    exit (0);

errord(2,"got data line\n");

time_to_leave=0;
if (fils[slot].duree>0) {
    if (fils[slot].duree>TIME_TO_LEAVE) {
	(void)siginstall(SIGALRM, x25_will_end);
	alarm(fils[slot].duree-TIME_TO_LEAVE);
	time_to_leave=1;
	}
    else {
	if (fils[slot].duree>(TIME_TO_LEAVE/4)) {
	    (void)siginstall(SIGALRM, x25_will_end);
	    alarm(fils[slot].duree-(TIME_TO_LEAVE/4));
	    time_to_leave=2;
	    }
	else {
	    (void)siginstall(SIGALRM, exit);
	    alarm(fils[slot].duree);
	    }
	}
    }


exit(pavi(&fils[slot].info.x25_info.pavi, cl_sock, x25_main_loop,
	  x25_send_data, x25_send_qual, x25_echo, fils[slot].padX3));
return 0;		/* for clean compilation */
}

#ifdef M_USE_PROTOS
int x25_main_loop  (int dummy_sock, char *buf_Tx, int max_Tx)
#else
int	x25_main_loop(dummy_sock, buf_Tx, max_Tx)
int	dummy_sock;	/* normaly is cl_sock */
char	*buf_Tx;
int	max_Tx;		/* assert that max_Tx>MAXX29BUF */
#endif
{
fd_set	rfds, efds;
struct timeval	tv;
int	width;

tv.tv_sec=60*5;
tv.tv_usec=0;

if (cl_sock>remote_sock) width=cl_sock+1;
else width=remote_sock+1;

while (1) {
    FD_ZERO(&rfds);
    FD_ZERO(&efds);

    FD_SET(remote_sock, &efds);
    FD_SET(remote_sock, &rfds);
    FD_SET(cl_sock, &rfds);
    FD_SET(cl_sock, &efds);
    errord(5,"Wait for infos\n");

    while (select(width, &rfds, NULL, &efds, &tv)<=0) {
	if (errno==EINTR) {
	    FD_ZERO(&rfds);
	    FD_ZERO(&efds);

	    FD_SET(remote_sock, &efds);
	    FD_SET(remote_sock, &rfds);
	    FD_SET(cl_sock, &rfds);
	    FD_SET(cl_sock, &efds);
	    continue;
	    }
	perror("error on select");
	FD_ZERO(&rfds);
	FD_SET(remote_sock, &rfds);
	if (select(width, &rfds, NULL, NULL, NULL)<=0)
	    perror("error on select for s ");
	exit(1);
	}
    if (FD_ISSET(remote_sock, &rfds)) {
	register int  cc;
	int	m_bit, q_bit, flag, i;
	X25_CAUSE_DIAG  diag;
	char	*p;


	m_bit = 0;
	cc = read(remote_sock, buf_Rx, MAXX29BUF+1);

	errord(5,"*** recv len=%x data", cc);
	if (cc <= 0) {
	/*
	    char    buf[256];

	    buf[1]=M_WILL_END;

	    errord(3, "recv");
	    */
	    perror("recv");
	    if (ioctl(remote_sock, X25_RD_CAUSE_DIAG, &diag))
		perror("X25_RD_CAUSE_DIAG");
	    fprintf(stderr,"Cause-diagnostic: flags=0x%x datalen=%d data=",
		diag.flags, diag.datalen);
	    for (i=0; i<diag.datalen; i++)
		fprintf(stderr, " %d", diag.data[i]);
	    fprintf(stderr, "\n");
	    /*
	    write(cl_sock, buf, 1);
		exit(1);
		*/
	    exit(1);
	    }
	if (debug_level>4)
	    for (p=buf_Rx, i=0; i<cc; i++, p++)
		fprintf(stderr, " %2x", (int)(0xFF & *p));
	errord(5, "\n");
	p=buf_Rx;
	buf_Rx[cc--] = '\0';
	m_bit= ((flag= *p) & (1<<M_BIT));
	q_bit= (flag & (1<<Q_BIT));
	p++;
	if (q_bit) {
	    int res;
	    if ((res=parse_qual( p, cc))<=0) {
		exit(1);
		}
	    continue;
	    }
	if (write(cl_sock, p, cc)!=cc)
	    break;

	}

    if (FD_ISSET(cl_sock, &rfds)) {
	int	len;

	len=read(cl_sock, buf_Tx, max_Tx);
	errord(4,"minitel: %d car.\n",len);
	if (len<=0) break;
	return(len);
	}

    if (FD_ISSET(remote_sock, &efds)) {
	errord(1,"Execption on Execption\n");
	break;
	}
    if (FD_ISSET(cl_sock, &efds)) {
	errord(1,"Execption on _sock\n");
	break;
	}
    }
exit(1);
return 1;	/* for clean compilation */
}

#ifdef M_USE_PROTOS
char hex  (char d)
#else
static char 	hex(d)
char	d;
#endif
{
if (d >= 'a' && d <= 'f')
    d -= 0x57;
else if (d >= 'A' && d <= 'F')
    d -= 0x37;
else if (d <= '9' && d >= '0')
    d -= 0x30;
else
    return(-1);
return (d);
}


#ifdef M_USE_PROTOS
int char2bcd  (char *s, char *d)
#else
static int	char2bcd(s, d)
char  *s, *d;
#endif
{
int    i;

i = 0;
if (s) {
    errord(3, "Connect to %s that is ", s);
    while (*s) {
	if (i & 1) {
	    *d++ |= (hex(*s)) & 0xf;
	    errord(3, "%02X", (int)(0xff & d[-1]));
	    }
	else
	    *d = (hex(*s)) << 4;
	s++;
	i++;
	}
    if (i&1)
	errord(3, "%1X\n", (int)(0xf & (*d)>>4) );
    else
	errord(3, "\n" );
    }
return (i);
}


#ifdef M_USE_PROTOS
char *x25_format_nbr  (char *nbr)
#else
static char	*x25_format_nbr(nbr)
char	*nbr;
#endif
{
static char	retour[80];
int	i, j;

if (isalpha(*nbr) && strlen(nbr)<80)	/* service name */
    return(strcpy(retour, nbr));

for (i=0; ' '==nbr[i]; i++);		/* skip leading space */

j=0;
if (nbr[i]=='#' || nbr[i]=='*') retour[j++]=nbr[i++]; /*Ok for leading * or # */

for (;nbr[i] && j<17;i++) {
    if (' '==nbr[i]) continue;		/* skip space */
    if (!isdigit(nbr[i]))		/* only digit accepted */
	return(NULL);
    retour[j++]=nbr[i];
    }
retour[j]='\0';
if (j==17) return(NULL);		/* address X121 too loong */

return(retour);
}


#ifdef M_USE_PROTOS
void x25_will_end  (void)
#else
static void     x25_will_end()
#endif
{
unsigned char    buf[3];
buf[0]=M_WILL_END;

if (time_to_leave==1) {
    time_to_leave=2;
    alarm((TIME_TO_LEAVE*3)/4);
    (void)siginstall(SIGALRM, x25_will_end);
    buf[1]=TIME_TO_LEAVE;
    }
else {
    time_to_leave=3;
    alarm(TIME_TO_LEAVE/4);
    (void)siginstall(SIGALRM, exit);
    buf[1]=TIME_TO_LEAVE/4;
    }

errord(2, "say will end\n");
if (tell_fd(cl_sock, (char *)buf, 2)!=2)
    exit(1);
}

#ifdef M_USE_PROTOS
int x25_echo  (char *buf, int len)
#else
int	x25_echo(buf, len)
char	*buf;
int	len;
#endif
{
int	res;
int i;
if ((res= write(cl_sock, buf, len))!=len) {
    exit(1);
    }
errord(4,"send echo\n");
for (i=0; i<len; i++)
    errord(7, " %2x", (int)(0xff & buf[i]));
errord(7,"\n");
return(res);
}

#ifdef M_USE_PROTOS
int x25_send_data  (unsigned char *buf, int len, int m_pck)
#else
int	x25_send_data(buf, len, m_pck)
unsigned char	*buf;
int	len, m_pck;
#endif
{
int i;
#ifndef X25_DEBUG 
int	m_bit;
if (m_pck) {
    m_bit=1<<M_BIT;

    if (ioctl(remote_sock, X25_SEND_TYPE, &m_bit))
	errord(4,"X25_SEND_TYPE M_BIT errno=%d\n", errno);
    }

if (write(remote_sock, buf, len)!=len)
    exit(0);

if (m_pck) {
    m_bit=0;
    if (ioctl(remote_sock, X25_SEND_TYPE, &m_bit))
	errord(4,"X25_SEND_TYPE NO M_BIT errno=%d\n", errno);
    }

#endif
errord(4,"send data, m_bit=%d\n",m_pck);
for (i=0; i<len; i++)
    errord(7, " %2x", (int)(0xff & buf[i]));
errord(7,"\n");
return(len);
}

#ifdef M_USE_PROTOS
int x25_send_qual  (char *buf, int len, int m_pck)
#else
int	x25_send_qual(buf, len, m_pck)
char	*buf;
int	len, m_pck;
#endif
{
int i;
#ifndef X25_DEBUG 
int	x_bit;
x_bit = 1 << Q_BIT;

if (m_pck) {
    x_bit|=1<<M_BIT;
    }
if (ioctl(remote_sock, X25_SEND_TYPE, &x_bit))
    errord(4,"X25_SEND_TYPE X_BIT errno=%d\n", errno);

if (write(remote_sock, buf, len)!=len)
    exit(0);

if (m_pck) {
    x_bit=0;
    if (ioctl(remote_sock, X25_SEND_TYPE, &x_bit))
	errord(4,"X25_SEND_TYPE NO M_BIT errno=%d\n", errno);
    }
#endif
errord(4,"send q_bit, m_bit=%d\n",m_pck);
for (i=0; i<len; i++)
    errord(6, " %2x", (int)(0xff & buf[i]));
errord(6,"\n");

return(len);
}
