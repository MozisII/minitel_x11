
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
#include <sys/param.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <signal.h>
#include <errno.h>
#include <sys/wait.h>
#include <pwd.h>
#include <ctype.h>

#ifdef _ANSI_C_
#include <stdarg.h>
#else
#include <varargs.h>
#endif

#include "define.h"
#include "key.h"
#include "modem.h"
#ifdef WithVXX
#   include "v23.h"
#endif
#ifdef WithX29
#   include "x29.h"
#endif
#ifdef WithX25
#   include "x25.h"
#endif
#include "version.h"
#include "net.h"
#include "signaux.h"
#include "mfcntl.h"
#include "msocket.h"
#include "miniteld.h"

t_client	fils[QUEUE_SIZE];

#if NBR_NAME<1
t_service	*service_root[1];
#else
t_service	*service_root[NBR_NAME];
#endif

int	sock;
int	modem;
FILE	*log_file;
char	*log_name;

int	last_mask_pos;	/* pos in tbl */
sigset_t	last_mask[20];	/*	20 level of mask/release */
sigset_t	tmp_msk;

int	debug_level;
char	*device_file_name;
char	*auth_file_name;

int	fils_to_write;
int	cl_sock;

char	lock_file[256];
char	local_host[MAXHOSTNAMELEN+1];
struct in_addr	local_host_addr;

extern	long	lrand48 M_DEC_PROTO((void));
extern	void	srand48 M_DEC_PROTO((long int));

extern	int	sys_nerr;
extern	int	errno;
extern	char	*optarg;
extern	int	optind;

unsigned long	connect_time;

#if NBR_NAME<1
t_in_out	*in_out_tbl[1];
#else
t_in_out	*in_out_tbl[NBR_NAME];
#endif

static int		in_flag;

void	client_leave M_DEC_PROTO((int slot));
RETSIGTYPE	sig_hdl M_DEC_PROTO((void));
RETSIGTYPE	finish M_DEC_PROTO((void));
void	usage M_DEC_PROTO((char *message));
RETSIGTYPE	sig_pipe M_DEC_PROTO((void));
void	connecte_cl M_DEC_PROTO((int slot));
void	dial_cl M_DEC_PROTO((int slot, char *buf, int in_out_type));
void	svc_cl M_DEC_PROTO((int slot, char *buf));
void	close_cl M_DEC_PROTO((int slot, int why));
void	accept_client M_DEC_PROTO((struct sockaddr_in *from, int i));


/******************************************************************************/

#ifdef M_USE_PROTOS
void client_leave  (int slot)
#else
void	client_leave(slot)
int	slot;
#endif
{
int	i;
unsigned char	msg[6];
long	pos;
int	queue;
long	h;

SIG_BLCK(SIGCHLD);
msg[0]=M_POS;
if (fils[slot].status==S_DIAL) {
    fils[slot].status=S_FREE;
    fils[slot].choix= NULL;
    h=time(NULL);
    LOGINFO((log_file, "%24.24s %8.8s@%s leave without connection\n",
		       ctime(&h), fils[slot].name, fils[slot].host));
    queue=fils[slot].posit;
    fils[slot].posit=0;
    for (i=0; i<QUEUE_SIZE; i++)
	if (fils[i].status==S_DIAL && fils[i].posit>=queue) {
	    pos=(--fils[i].posit);
	    (void)long2char(pos-1, &msg[1]);
	    tell_cl(i, msg, 5);
	    }
    }
fils[slot].status=S_FREE;
fils[slot].choix= NULL;
fils[slot].posit=0;
fils[slot].pid=0;
close(fils[slot].fd);
errord(2,"Client %d deconnecte\n",slot);
SIG_BACK;
}


#ifdef M_USE_PROTOS
int tell_fd  (int fd, char *buf, int len)
#else
int	tell_fd(fd, buf, len)
int	fd;
char	*buf;
int	len;
#endif
{
int	sent;
if ((sent=send(fd, buf, 1, MSG_OOB))!=1) {
	errord(1,"Error on cmd send fd %d\n", fd);
	return sent;
	}
if (len>1) {
    if ((sent+=write(fd, &buf[sent], len-sent))!=len) {
	errord(1,"Error on cmd write fd %d\n", fd);
	}
    }
return sent;
}


#ifdef M_USE_PROTOS
int tell_cl  (int slot, char *buf, int len)
#else
int	tell_cl(slot, buf, len)
int	slot;
char	*buf;
int	len;
#endif
{
fils_to_write=slot;
if (send(fils[slot].fd, buf, 1, MSG_OOB)!=1) {
    errord(1,"Error on cmd send client %d\n", slot);
    client_leave(slot);
    return -1;
    }
if (len>1) {
    if (write(fils[slot].fd, &buf[1], len-1)!=(len-1)) {
	errord(1,"Error on cmd write client %d\n", slot);
	client_leave(slot);
	return -1;
	}
    }
return 0;
}

#ifdef M_USE_PROTOS
int data_cl  (int slot, char *buf, int len)
#else
int	data_cl(slot, buf, len)
int	slot;
char	*buf;
int	len;
#endif
{
fils_to_write=slot;
if (write(fils[slot].fd, buf, len)!=len) {
	errord(1,"Error on data write client %d\n", slot);
	client_leave(slot);
	return -1;
	}
return 0;
}


#ifdef M_USE_PROTOS
RETSIGTYPE sig_pipe  (void)
#else
RETSIGTYPE	sig_pipe()
#endif
{
if (fils_to_write>=0) {
    errord(1,"Sig pipe client %d\n", fils_to_write);
    client_leave(fils_to_write);
    }
}


#ifdef M_USE_PROTOS
void usage  (char *message)
#else
void	usage(message)
char	*message;
#endif
{
fprintf(stderr, "%s\n\
Usage: miniteld -v|-h|{[-d debug_level] [-l log_file_name] [-a auth_file_name]\n\
                [-c device_file_name]}\n\
 ", message);
}


#ifdef M_USE_PROTOS
RETSIGTYPE update_services  (void)
#else
RETSIGTYPE	update_services()
#endif
{
int	i;

for (i=0; i<NBR_NAME; i++) {
    service_root[i]=NULL;
    (in_out_tbl[i]->update_files)();
    if (!in_out_tbl[i]->available)	continue;
    service_root[i]=(in_out_tbl[i]->lst_svc)();
    if (!service_root[i]) continue;
    strcpy(service_root[i]->host, local_host);
    service_root[i]->info[0]=i;
    bcopy((char *)get_unique_id(),
	  (char *)service_root[i]->unique_id,
	  sizeof(service_root[i]->unique_id));
    }

}

#ifdef M_USE_PROTOS
int main  (int argc, char **argv)
#else
int main (argc,argv)
int	argc;
char	*argv[];
#endif
{
fd_set	readfds;
int	len;
int	i;
struct sockaddr_in	from, entr;
int	c;
char	*log_file_name;
int	flag;
int	res;
struct timeval	timeout;


SIG_RST;
(void)siginstall(SIGHUP, update_services);
(void)siginstall(SIGTERM, finish);
(void)siginstall(SIGINT, finish);

debug_level=0;
log_file_name=LOG_FILE_NAME;
device_file_name=DEVICE_FILE_NAME;
auth_file_name=AUTH_FILE_NAME;
flag=0;
for (i=0; i<NBR_NAME; i++)
    service_root[i]=NULL;

in_flag=0;
  {	/* test in dameon was laucht by inetd (argv[0] begin by "in.") */
  char	*slash;
  if ((slash=strrchr(argv[0], '/'))) slash++;
  else slash=argv[0];

  if (!strncmp(slash, "in.", 3))
      in_flag=1;
  }

if (in_flag) {
    int er;
    close (2);
    if ((er=open("/dev/console",O_WRONLY))!=2) dup2(er,2);
    }

while ((c=getopt(argc, argv, "l:d:a:t:c:s:hv"))!=(-1)) {
    switch(c) {
    case 'd':
	debug_level=atoi(optarg);
	errord(debug_level,"Debug level :%d\n", debug_level);
	break;
    case 'l':
	log_file_name=optarg;

	break;
    case 'a':
	auth_file_name=optarg;
	break;
    case 'c':
	device_file_name=optarg;
	break;
    case 'v':
	fprintf(stderr, "Miniteld V %d.%d.%d\n",
			MINITEL_VERSION,
			MINITEL_RELEASE,
			MINITEL_SUBRELEASE);
	exit(0);
	break;
    case 'h':
	usage("help :");
	fprintf(stderr,"\
server daemon for minitel service\n\
-v:			Version of miniteld\n\
-h:			Help; this page\n\
-c device_file_name: 	filename for device definition\n\
			(default %s)\n\
-l log_file_name: 	filename for log of communications\n\
			(default %s)\n\
-a auth_file_name:	filename of authority file\n\
			(default %s)\n\
-d debug_level:		level of debuging, range 0-9 increasing number of\n\
			messages (default 0)\n\
", DEVICE_FILE_NAME, LOG_FILE_NAME, AUTH_FILE_NAME );
	exit(0);
	break;
    default:
	flag++;
	}
    }
if (flag) {
    usage("Error :");
    exit(-1);
    }

LOGOPEN(log_file_name);
if (gethostname(local_host, MAXHOSTNAMELEN)) {
    perror("gethostname");
    exit(5);
    }
if (nametoaddr(local_host, &local_host_addr)) {
    perror("miniteld: nametoaddr(local_host)");
    exit(5);
    }

if (!in_flag) {
    int	h;

    h=time(NULL);
    LOGINFO((log_file,"miniteld pid %d start at %24.24s on %s \n",
			       getpid(), ctime(&h), local_host));
    LOGFLUSH;
    }


bzero((char *)&entr, sizeof entr);
  {
      struct servent	*sp;

      sp= getservbyname(MasterServiceName, MasterServiceProt);
      if (sp)
	  entr.sin_port=sp->s_port;
      else
	  entr.sin_port=htons(MasterPort);
  }

entr.sin_addr.s_addr = INADDR_ANY;
entr.sin_family = AF_INET;

if ((sock=socket(AF_INET, SOCK_STREAM, 0))<0) {
    perror("Can't create socket");
    exit(1);
    }

  {
  int	on=1;

  if (setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, (char *)&on, sizeof on)<0) {
	  perror("setsockopt SO_REUSEADDR");
	  exit(2);
	  }
  }


for (i=0; i<QUEUE_SIZE; i++) {		/* no child */
	fils[i].status=S_FREE;
	fils[i].posit=0;
	fils[i].choix= NULL;
	fils[i].pid=0;
	}
#ifdef WithVXX
    in_out_tbl[VXX_NAME]=vxx_init();
#endif
#ifdef WithX25
    in_out_tbl[X25_NAME]=x25_init();
#endif

update_services();

(void)siginstall(SIGCHLD, sig_hdl);
(void)siginstall(SIGPIPE, sig_pipe);

  {
      long	seed;

      seed=time(NULL);
      srand48(seed);
  }
timeout.tv_sec=5*60;		/* 5 min before exit if no client */
timeout.tv_usec=0;

if (!in_flag) {
    if (bind(sock, (struct sockaddr *)&entr, sizeof entr)<0) {
	perror("Can't bind socket");
	exit(1);
	}
    listen(sock, 1);			/* one by one  (no traffic) */
    }

if (in_flag) {
    struct sockaddr_in	from;
    int			len;

    len=sizeof(from);
    if (getpeername(0, (struct sockaddr *)&from, &len)!=0) {
	perror("in.miniteld: Erreur dans la lecture des infos socket (peername)");
	exit(1);
	}
    if (len!=sizeof(from)) {
	fprintf(stderr, "in.miniteld: Mauvaise longueur d'infos socket : %d", len);
	exit(1);
	}
    close (1);
    accept_client(&from, 0);
    }
	

len= sizeof from;
res=0;
while (1) {
    do {
	int	no_client;

	if (res<0) {
	    switch (errno) {
	    case EINTR:	break;
	    case EBADF: {
		char buf;
		for (i=0; i<QUEUE_SIZE; i++)
		    if (fils[i].status!=S_FREE && fils[i].status!=S_CONNECT)
			if (read(fils[i].fd, &buf, 0)<0) {
			    fils[i].status=S_FREE;
			    fils[i].choix= NULL;
			    fils[i].pid=0;
			    close(fils[i].fd);
			    }
		}
	    default:
		perror("miniteld select ");
		exit(2);
		}
	    }

	no_client=1;
	FD_ZERO(&readfds);

	if (!in_flag)
	    FD_SET(sock, &readfds);
	for (i=0;i<QUEUE_SIZE; i++) {
	    if (fils[i].status!=S_FREE && fils[i].status!=S_CONNECT)
		FD_SET(fils[i].fd,&readfds);
	    if (fils[i].status!=S_FREE)
		no_client=0;
	    }
	if (no_client && in_flag) {	/* if no more client and inetd */
	    finish();
	    if (!(res=select(32, &readfds,	/* timeout -> exit */
				 (fd_set *)0,
				 (fd_set *)0,
				 (struct timeval *)&timeout))) 
		finish();
	    }
	else {
	    res=select(32, &readfds,
			   (fd_set *)0,
			   (fd_set *)0,
			   (struct timeval *)0);
	    }
	} while (res<0);
/*****************************************************************************/
/* client request connection to sever					     */
/*****************************************************************************/
    if (FD_ISSET(sock, &readfds)) {
	int		len;

	len=sizeof(from);
	if ((i=accept(sock, (struct sockaddr *)&from, &len))<0) {
	    perror("error on accept");
	    continue;
	    }
	accept_client(&from, i);
	}
/*****************************************************************************/
/* It's packet from client						     */
/*****************************************************************************/
    for (i=0; i<QUEUE_SIZE; i++) {
	if (fils[i].status!=S_FREE && fils[i].status!=S_CONNECT)
	    if (FD_ISSET(fils[i].fd, &readfds)) {
		int	nbr;
		int	slot;
		unsigned char	buf[M_BSIZE];

		slot=i;
		if ((nbr=read(fils[slot].fd,buf,1))<=0) {
		    client_leave(slot);
		    continue;
		    }
		switch(buf[0]) {
/*****************************************************************************/
/* Receive Key answer from client                                            */
/*****************************************************************************/
		case M_KEY:
		    if (read(fils[slot].fd, &buf[1], 12)==12) {	/* verification key */
			unsigned char		msg[6];
			unsigned char		pkt[16];
			

			make_key(fils[slot].alea, fils[slot].pkt, pkt);


			if (bcmp((char *)&buf[1], (char *)pkt, 12)) {
			    fils[slot].status=S_USE;
errord(1,"client %d key refuse\n",slot);
			    msg[0]=M_BADKEY;
			    (void)tell_cl(slot, msg, 1);
			    msg[0]=M_ASK_PASS;
			    (void)tell_cl(slot, msg, 1);
			    break;
			    }
			if (fils[slot].status==S_USE) {	/* Autorise */
			    fils[slot].status=S_AUTH;
			    }
errord(2,"client key %d accepte\n",slot);
			msg[0]=M_ID;
			(void)tell_cl(slot, msg, 1);
			break;
			}
		    else {
errord(1,"Incomplet key client %d\n", slot);
			client_leave(slot);
			break;
			}
		    break;
/*****************************************************************************/
/* client identify itsself with username and password with server passwd */
/*****************************************************************************/
		case M_PASSWD:
		    if (read(fils[slot].fd, &buf[1], 1)==1) {	/* verification passwd*/
			int	n;
			unsigned char	msg[5];
			char	pass[16];
			struct passwd	*pw;
			char	pw_crypt[16];

			n=buf[1];
			if (read(fils[slot].fd, &buf[2], n)!=n) { /* suffisament d'arg */
errord(1,"Bad len of passwd client %d\n", slot);
			    client_leave(slot);
			    break;
			    }
			buf[n+2]='\0';
			if (sscanf(&buf[2], "%s %s",
					    fils[slot].name,
					    pass)<2) {
			    LOGINFO((log_file,
				    "Error while reading user-passwd: %s\n",
				    &buf[2]));
			    LOGFLUSH;
errord(1,"Error while reading user-passwd: %s client %d\n", &buf[2], slot);
			    client_leave(slot);
			    break;
			    }
			pw=getpwnam(fils[slot].name);
			strcpy((char *)pw_crypt,
			       (char *)crypt(pass, pw->pw_passwd));

			if (strncmp(pw_crypt, pw->pw_passwd, 13)) {
errord(1,"client passwd %d refuse user %s\n",slot, fils[slot].name);
			    msg[0]=M_REJ_PASS;
			    (void)tell_cl(slot, msg, 1);
			    client_leave(slot);
			    break;
			    }
			if (fils[slot].status==S_USE) {	/* Autorise */
			    fils[slot].status=S_IDENT;
			    }
errord(2,"client passwd %d accepte user %s\n",slot, fils[slot].name);
			msg[0]=M_OK_PASS;
			(void)tell_cl(slot, msg, 1);
			fils[slot].host_addr=local_host_addr;
			strcpy(fils[slot].host ,local_host);
			break;
			}
		    else {
errord(1,"No len of passwd client %d\n", slot);
			client_leave(slot);
			break;
			}
		    break;
/*****************************************************************************/
/* client identify itsself, give identity and host (last one not used) of user*/
/*****************************************************************************/
		case M_ID:
		    if (read(fils[slot].fd, &buf[1], 1)==1) {
			int	n;

			n=buf[1];
			if (read(fils[slot].fd, &buf[2], n)!=n) { /*suffisament d'arg*/
errord(1,"Bad len of id client %d\n", slot);
			    client_leave(slot);
			    break;
			    }
			if  (fils[slot].status!=S_AUTH) {
errord(1,"client %d not yet Authorized\n", slot);
			    client_leave(slot);
			    break;
			    }
			buf[n+2]='\0';
			if (sscanf(&buf[2], "%s %*s",
					    fils[slot].name
					    )<1) {
					    /*,fils[slot].host)<2) {*/
			    LOGINFO((log_file,
				    "Error while reading host-user: %s\n",
				    &buf[2]));
			    LOGFLUSH;
errord(1,"Error while reading host-user: %s client %d\n", &buf[2], slot);
			    client_leave(slot);
			    break;
			    }
			if (fils[slot].status<=S_IDENT)
			    fils[slot].status=S_IDENT;
errord(2,"client %d est %s@%s\n",slot,fils[slot].host,fils[slot].name);
			}
		    else {
errord(1,"No len of id client %d\n", slot);
			client_leave(slot);
			break;
			}
		    break;
/*****************************************************************************/
/* client give its version                                                   */
/*****************************************************************************/
		case M_VER: {
		    unsigned long	alea;
		    unsigned char	msg[7];

		    if (read(fils[slot].fd, &buf[1], 3)==3) {
			bcopy(&(buf[1]), fils[slot].ver_rel_subrel, 3);
errord(3,"client %d version %c.%c.%c\n", slot, fils[slot].ver_rel_subrel[0], fils[slot].ver_rel_subrel[1], fils[slot].ver_rel_subrel[2]);
			}
		    else {
errord(1,"Bad len of Version client %d\n", slot);
			client_leave(slot);
			break;
			}
		    fils[slot].alea=alea=lrand48();
		    msg[0]=M_ALEA;
		    (void)long2char(alea, &msg[1]);
		    (void)tell_cl(slot, msg, 5);
	    errord(2,"client %d mis a l'epreuve\n",slot);
		    }
		    break;
/*****************************************************************************/
/* client ask version of server                                              */
/*****************************************************************************/
		case M_ASK_VER: {
		    unsigned char	msg[6];

errord(3,"client %d ask version\n", slot);
		    msg[0]=M_VER;
		    msg[1]=(MINITEL_VERSION)+'0';
		    msg[2]=(MINITEL_RELEASE)+'0';
		    msg[3]=(MINITEL_SUBRELEASE)+'0';
		    (void)tell_cl(slot, msg, 4);
		    }
		    break;
		case M_PADX3:
		    if (read(fils[slot].fd, &buf[1], 1)==1) {
			fils[slot].padX3=(buf[1]=='0')?0:1;
errord(3,"client %d padX3 %s\n", slot, fils[slot].padX3?"On":"Off");
			}
		    else {
errord(1,"Bad len of PADX3 client %d\n", slot);
			client_leave(slot);
			break;
			}
		    break;
/*****************************************************************************/
/* client ask list of services (and other hosts)                             */
/*****************************************************************************/
		case M_ASK_LST: {
		    unsigned char	msg[sizeof(t_service)+256];
		    t_service_elm	*ptr;
		    unsigned char	nb=0;
		    int			i;


		    for (i=0; i<NBR_NAME; i++) {
			if (*in_out_tbl[i]->see_also) {
			    msg[0]=M_TRY_ALSO;
			    msg[1]=ANY_COM;
			    msg[2]=strlen(in_out_tbl[i]->see_also);
			    (void)strcpy((char *)&msg[3],
					 in_out_tbl[i]->see_also);
			    if(tell_cl(slot, msg, (int)(msg[2]+3))<0) break;
			    }
			if (!service_root[i]) continue;
			if (service_root[i]->first)
			    nb++;
			}
errord(3,"client %d ask list of services\n", slot);
		    msg[0]=M_SRV_LST;	/* will be wakeup by hdl */
		    msg[1]=(unsigned char)nb;
		    (void)tell_cl(slot, msg, 2);
		    for (i=0; i<NBR_NAME; i++) {
			if (!service_root[i]) continue;
			if (!service_root[i]->first) continue;
			if (data_cl(slot, (char *)service_root[i],
					  sizeof(t_service))<0)
			    break;
			for (ptr=service_root[i]->first; ptr; ptr=ptr->next)
			    if (data_cl(slot, (char *)ptr,
					      sizeof(t_service_elm))<0)
				break;
			}
		    }
		    break;
/*****************************************************************************/
/* client ask a service                                                      */
/*****************************************************************************/
		case M_ASK_SRV:
errord(3,"client %d ask a service\n", slot);
		    svc_cl(slot, buf);
		    break;
/*****************************************************************************/
/* client dial a number by phone line                                        */
/*****************************************************************************/
		case M_DIAL: {
#ifdef WithVXX
		    dial_cl(slot, buf, VXX_NAME);
#else
		    char	msg[3];

errord(4, "Say don't support com. %d\n", VXX_COM);
		    msg[0]=M_NOT_SUPPL;
		    msg[1]=VXX_COM;
		    (void)tell_cl(slot, msg, 2);
#endif
		    }
		    break;
/*****************************************************************************/
/* client dial via X25                                                       */
/*****************************************************************************/
		case M_X25:
		    {
#ifdef WithX25
		    dial_cl(slot, buf, X25_NAME);
#else
		    char	msg[3];

errord(4, "Say don't support com. %d\n", VXX_COM);
		    msg[0]=M_NOT_SUPPL;
		    msg[1]=X25_COM;
		    (void)tell_cl(slot, msg, 2);
#endif
		    }
		    break;
/*****************************************************************************/
/* client say goodbye                                                        */
/*****************************************************************************/
		case M_QUIT:
			errord(3,"Client %d say bybye\n",slot);
			client_leave(slot);
			break;
		default:
			errord(1,"unknown commande 0x%x\n", (int)buf[0]);
			client_leave(slot);
		    } /* end switch message */
		} /* end if message from client */
	} /* end for client */
    } /* end for ever */

#ifdef lint
return(0);
#endif
}

#ifdef M_USE_PROTOS
void svc_cl  (int slot, char *buf)
#else
void	svc_cl(slot, buf)
int	slot;
char	*buf;
#endif
{
unsigned char	msg[260];
int	choix, j;
t_service_ask	ask;
int	in_out_type;
unsigned char	error;

if (read(fils[slot].fd, &ask, sizeof(ask))!=sizeof(ask)) {
    errord(1,"No len of ask service  client %d\n", slot);
    client_leave(slot);
    return;
    }

choix=ask.info[1];
in_out_type=ask.info[0];

if (fils[slot].status!=S_IDENT) {
    errord(1,"client %d not yet Identified\n", slot);
    client_leave(slot);
    return;
    }

for (j=0; j<NBR_NAME; j++)	/* give all see_also for service */
    if (*in_out_tbl[j]->see_also) {
	msg[0]=M_TRY_ALSO;
	msg[1]=ANY_COM;
	msg[2]=strlen(in_out_tbl[j]->see_also);
	(void)strcpy((char *)&msg[3], in_out_tbl[j]->see_also);
	if(tell_cl(slot, msg, (int)(msg[2]+3))<0) return;
	}

error=0;
if (!in_out_tbl[in_out_type]->available || !service_root[in_out_type])
    error=M_NOT_SUPPL;
else if (bcmp(ask.key, service_root[in_out_type]->key, 4)) error=M_OUT_DATE;
else if (choix>service_root[in_out_type]->info[1]) error=M_REFUSED;

if (error==M_NOT_SUPPL) {
    errord(4, "Say don't support com. %d\n", in_out_tbl[in_out_type]->name);
    msg[0]=M_NOT_SUPPL;
    msg[1]=in_out_tbl[in_out_type]->name;
    (void)tell_cl(slot, msg, 2);
    return;
    }
if (error==M_REFUSED || error==M_OUT_DATE) {
errord(0, "client %d service %s %d\n",
	   slot, error==M_REFUSED?"refuse pour erreur":"out of date", choix);
    msg[0]=error;
    (void)tell_cl(slot, msg, 1);
    return;
    }

fils[slot].duree = in_out_tbl[in_out_type]->ask_service(slot, choix);
fils[slot].in_out=in_out_tbl[in_out_type];
connecte_cl(slot);
}

#ifdef M_USE_PROTOS
void dial_cl  (int slot, char *buf, int in_out_type)
#else
void	dial_cl(slot, buf, in_out_type)
int	slot;
char	*buf;
int	in_out_type;
#endif
{
int	n;
unsigned char	msg[260];

if (read(fils[slot].fd, &buf[1], 1)!=1) {
    client_leave(slot);
    errord(1,"No len of DIal client %d\n", slot);
    return;
    }

n=buf[1];
errord(5, "numero de %d octet\n", n);
if (read(fils[slot].fd, &buf[2], n)!=n) { /* suffisament d'arg */
    errord(1,"Bad len of dial client %d\n", slot);
    client_leave(slot);
    return;
    }
buf[n+2]='\0';
errord(4, "adresse >%s<\n", &buf[2]);

/* test if client is identified */
if (fils[slot].status!=S_IDENT) {
    errord(1,"client %d not yet Identified\n", slot);
    client_leave(slot);
    return;
    }

/* Before refused or this type of communication give list of server that may */
/* supply it */
if (*in_out_tbl[in_out_type]->see_also) {
    msg[0]=M_TRY_ALSO;
    msg[1]=in_out_tbl[in_out_type]->name;
    msg[2]=strlen(in_out_tbl[in_out_type]->see_also);
    (void)strcpy((char *)&msg[3], in_out_tbl[in_out_type]->see_also);
    if(tell_cl(slot, msg, (int)(msg[2]+3))<0) return;
    }

/* does this server supply this type of communication */
if (!in_out_tbl[in_out_type]->available) {
    errord(4, "Say don't support com. %d\n", in_out_tbl[in_out_type]->name);
    msg[0]=M_NOT_SUPPL;
    msg[1]=in_out_tbl[in_out_type]->name;
    (void)tell_cl(slot, msg, 2);
    return;
    }

/* Is the client authorize to dial the number and what is the limit of the */
/* communication */
fils[slot].duree =
	in_out_tbl[in_out_type]->check_auth(slot,
					&fils[slot].host_addr,
					fils[slot].name,
					&buf[2]);
/* function to handle communciation */
fils[slot].in_out=in_out_tbl[in_out_type];

/* Connect client */
connecte_cl(slot);
}

#ifdef M_USE_PROTOS
void connecte_cl  (int slot)
#else
void	connecte_cl(slot)
int	slot;
#endif
{
int	j;
unsigned char	msg[260];
int	queue;
int	res;
int	msg_len;
t_in_out	*in_out;

in_out=fils[slot].in_out;
if ((res = fils[slot].duree)<0) {		/*refus */
    msg_len=0;
    if (res==(-3)) { msg[0]=M_BAD_NBR; msg_len=1; }
    else if (res==(-2)) {
	static char	info[]="Bad system file config. call administrator";
	msg[0]=M_HS;
	msg[1]=strlen(info);
	strncpy(&msg[2], info, (int)msg[1]);
	msg_len=msg[1]+2;
	}
    else if (res==(-1)) {
	msg[0]=M_REFUSED;
	msg_len=1;
	}

    errord(1,"client %d numero refuse \n",slot);
    (void)tell_cl(slot, msg, msg_len);
    return;
    }

errord(2,"client %d numero accepte \n",slot);
msg[0]=M_ACCEPTED;
if (tell_cl(slot, msg, 1))
    return;

queue=0;
SIG_BLCK(SIGCHLD);
if ((res=in_out->open(slot))==OPEN_E_CONF) {
    static char info[]="xxError in server; retry and call your administrator\n\
if bug again";

    info[0]=M_HS;
    info[1]=strlen(&info[2]);
    (void)(tell_cl(slot, info, (int)(info[1]+2)));
    client_leave(slot);
    SIG_BACK;
    return;
    }

if (res==OPEN_E_HS) {	/* Can't open line but should be free */
    static unsigned char info[]="xxError in server; retry and call your administrator\nif bug again";

    info[0]=M_HS;
    info[1]=(unsigned char)strlen(&info[2]);
    (void)(tell_cl(slot, info, (int)(info[1]+2)));
    client_leave(slot);
    SIG_BACK;
    return;
    }

if (res==OPEN_INUSE) {	/* no line free but will be later */
    msg[0]=M_NO_USABLE;
    (void)tell_cl(slot, msg, 1);
    SIG_BACK;
    return;
    }

if (res==OPEN_FREE) {	/* if there is free line */
    fils[slot].status=S_CONNECT;
    SIG_BACK;

    msg[0]=M_DIAL;
    if (tell_cl(slot, msg, 1)) {
	close_cl(slot, -1);
	return;
	}
    if ((res=in_out->connecte(slot))<0) {
	close_cl(slot, slot);
	return;
	}
    return;
    }

/* no free line, queue it */
for (j=0;j<QUEUE_SIZE;j++)	/* find dial slot on same in_out*/
    if (fils[j].status>=S_DIAL && fils[j].in_out==fils[slot].in_out)
	queue++;

if (queue==0) {
    fprintf(stderr,"miniteld: Say no free line but no child used it\n");
    client_leave(slot);
    SIG_BACK;
    return;
    }

fils[slot].status=S_DIAL;
fils[slot].posit=queue+1;

msg[0]=M_POS;	/* will be wakeup by hdl */
(void)long2char(queue, &msg[1]);
tell_cl(slot, msg, 5);
SIG_BACK;

return;
}

#ifdef M_USE_PROTOS
RETSIGTYPE sig_hdl  (void)
#else
RETSIGTYPE	sig_hdl()
#endif
{
int	why, pid, slot;

pid=wait(&why);

errord(2,"Child dead\n");
for (slot=0; slot<QUEUE_SIZE; slot++)
    if (fils[slot].pid==pid) 
	break;
if (slot==QUEUE_SIZE)
    return;

fils[slot].pid=0;
close_cl(slot, why);
}

#ifdef M_USE_PROTOS
void close_cl  (int slot, int why)
#else
void	close_cl(slot, why)
int	slot, why;
#endif
{
int	i, next;
int	pos ;
char	msg[6];
long	h;

if (fils[slot].pid>0) {
    kill(fils[slot].pid, SIGTERM);
    return;
    }
fils[slot].in_out->close(slot, why);
fils[slot].status=S_FREE;
fils[slot].posit=0;
fils[slot].choix=NULL;

errord(2,"Liberation du modem\n");
h=time(NULL);
LOGINFO((log_file,"%24.24s %8.8s@%s disconnect #0x%08lx\n",
			   ctime(&h),
			   fils[slot].name,
			   fils[slot].host,
			   h-connect_time));
LOGFLUSH;

errord(2,"look for other client\n");
next=(-1);
msg[0]=M_POS;
for (i=0; i<QUEUE_SIZE; i++)
    if (fils[i].status==S_DIAL && fils[i].in_out==fils[slot].in_out) {
	pos=(--fils[i].posit);
	if (pos<=1) {
	    next=i;
	    }
	else {
	    (void)long2char(pos-1, &msg[1]);
	    tell_cl(i, msg, 5);
	    }
	}
if (next>=0) {
    errord(2,"got client %d\n",next);
    connecte_cl(next);
    }
	
}

#ifdef M_USE_PROTOS
RETSIGTYPE finish  (void)
#else
RETSIGTYPE	finish()
#endif
{
int	i;
int	h;

if (!in_flag) {
    h=time(NULL);
    LOGINFO((log_file,"miniteld pid %d shutdown at %24.24s on %s \n",
			       getpid(),
			       ctime(&h),
			       local_host));
    }
LOGCLOSE;
SIG_BLCK(SIGCHLD);
for (i=0; i<QUEUE_SIZE; i++)
    if (fils[i].status==S_CONNECT && fils[i].pid>0) {
	kill(fils[i].pid, SIGTERM);
	fils[i].in_out->close(i, 1);
	}
exit(0);
}

#ifdef _ANSI_C_
void errord  (int level, ...)
#else
void	errord(va_alist)
va_dcl
#endif
{
va_list		args;
char		*fmt;
#ifdef _ANSI_C_
va_start(args, level);
#else
int		level;

va_start(args);
level=va_arg(args, int);
#endif
if (level<=debug_level) {
    fmt=va_arg(args, char *);
/*    fprintf(stderr,"miniteld: ");*/
    vfprintf(stderr, fmt, args);
    fflush(stderr);
    }
va_end(args);
}

#ifdef M_USE_PROTOS
char *next_txt  (char **src)
#else
char	*next_txt(src)
char	**src;
#endif
{
static char	txt[256];
char	*p, *i;

if (!*src) return("");
if (!**src) return(*src);
for (p= *src; *p && (*p==' ' || *p=='\t'); p++); /* skeep spaces and tabs */

for (i=txt; (*i= *p) && (*p!=' ') && (*p!='\t'); p++, i++);
if (*i) *i='\0';
*src=p;
return(txt);
}


#ifdef M_USE_PROTOS
void accept_client  (struct sockaddr_in *from, int i)
#else
void	accept_client(from, i)
struct sockaddr_in *from;
int	i;			/* socket from client */
#endif
{
int	slot;
unsigned char	msg[M_BSIZE];
unsigned char	*pkt;
u_short		port;
struct sockaddr_in	addr_svr;
int		len;
int		a1,a2,a3,a4;

for (slot=0;slot<QUEUE_SIZE;slot++)	/* find a free slot */
    if (fils[slot].status==S_FREE)
	break;
if (slot>=QUEUE_SIZE) {		/* slot table full */
    msg[0]=M_FULL;
    fils_to_write=(-1);
    (void)write(i, msg, 1);
    close(i);
errord(1,"serveur full\n");
    return;
    }
fils[slot].fd=i;
fils[slot].status=S_USE;
fils[slot].posit=0;
fils[slot].padX3=0;
fils[slot].pid=0;
/* version 1.0.0 par defaut */
bcopy("100", fils[slot].ver_rel_subrel, 3);

msg[0]=M_ASK_PADX3;
(void)tell_cl(slot, msg, 1);
msg[0]=M_ASK_VER;
(void)tell_cl(slot, msg, 1);

/* create identification key */
pkt=fils[slot].pkt;

if (sscanf( inet_ntoa(from->sin_addr), "%d.%d.%d.%d",
	    &a1, &a2, &a3, &a4)!=4) {
    perror("Erreur de conversion des adresse IP");
    client_leave(slot);
    return;
    }
pkt[0]=a1;
pkt[1]=a2;
pkt[2]=a3;
pkt[3]=a4;
port=ntohs(from->sin_port);
pkt[4]=(port & 0xff);
pkt[5]=((port>>8) & 0xff);

len=sizeof(addr_svr);
if (getsockname(i, (struct sockaddr *)&addr_svr, &len)!=0) {
    perror("miniteld: Erreur dans la lecture des infos socket (sockname)");
    client_leave(slot);
    return;
    }
if (len!=sizeof(addr_svr)) {
    perror("miniteld: Mauvaise longueur d'infos socket ");
    client_leave(slot);
    return;
    }
if (sscanf( inet_ntoa(addr_svr.sin_addr), "%d.%d.%d.%d",
	    &a1, &a2, &a3, &a4)!=4) {
    perror("miniteld: Erreur de conversion des adresse IP du serveur");
    client_leave(slot);
    return;
    }
pkt[0+6]=a1;
pkt[1+6]=a2;
pkt[2+6]=a3;
pkt[3+6]=a4;
port=ntohs(addr_svr.sin_port);
pkt[4+6]=(port & 0xff);
pkt[5+6]=((port>>8) & 0xff);

fils[slot].host_addr=from->sin_addr;
    {
    char	*p;
    if (!(p=addrtostr(&from->sin_addr))) {
	perror("miniteld: addrtostr error !!");
	LOGINFO((log_file, "miniteld: addrtostr error: errno=%d\n", errno));
	client_leave(slot);
	return;
	}
    strcpy(fils[slot].host, p);
    }
}

