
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
#include "config.h"

#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <ctype.h>
#include <errno.h>
#include <pwd.h>
#include <sys/socket.h>
#ifdef HAVE_SYS_SOCKIO_H
#include <sys/sockio.h>
#endif
#include <netinet/in.h>
#include <arpa/inet.h>
#include <signal.h>
#include <malloc.h>
#include <netdb.h>

#ifdef _ANSI_C_
#include <stdarg.h>
#else
#include <varargs.h>
#endif

#include "minitel.h"
#include "msocket.h"
#include "mfcntl.h"
#include "signaux.h"

#include "version.h"
#include "key.h"
#include "modem.h"
#include "net.h"

int	status;

int	loop[2];
int	ctrl_sock;
int	data_sock;

unsigned long	last_alea;
int	flag_alea;

void	(*fct_to_dist)();
void	(*was_fct_to_dist)();
typedef union	u_any_arg {
	char		arg_char;
	int		arg_int;
	long		arg_long;
	float		arg_float;
	double		arg_double;
	char *		arg_ptr;
	} t_any_arg;
t_any_arg	any_arg;
char	arg_list[2];
void	do_because_ready();
void	try_next_host();

#ifdef	WithVXX
char	number_to_dist[NUMBER_LEN];
#endif
#ifdef ClientX25
char	x25_info[X25_MSG_LEN];
#endif

extern int	sys_nerr;
extern char	*sys_errlist[];

extern t_service	service_root[NBRMAXSVC];
extern int		nbr_service;

t_service		svc_asked;

typedef struct s_host_list {
	char	host[65];
	struct in_addr	host_addr;
	int	bad;
	struct s_host_list *next;
	} t_host_list;

t_host_list	*servers[NBRSVRTYP]= {NULL, NULL, NULL};
t_host_list	*servers_p=NULL;
int		servers_index=ISVRNO;
char		add_been_refused;
struct in_addr	server_host_addr;

#ifdef	ClientX25
void	formated_dial_x25 M_DEC_PROTO((char *tmp_nbr));
#endif
t_host_list *	bad_svr_lst M_DEC_PROTO((t_host_list *ref, char *lst));
t_host_list *	del_svr_lst M_DEC_PROTO((t_host_list *ref, char *lst, t_host_list **ofs));
t_host_list *	free_svr_lst M_DEC_PROTO((t_host_list *ptr));
t_host_list *	add_svr_lst M_DEC_PROTO((t_host_list *ref, char *lst));
void		del_svc_host M_DEC_PROTO((struct in_addr *host));



#ifdef M_USE_PROTOS
void free_service  (int i, int update)
#else
void	free_service(i, update)
int	i, update;
#endif
{
t_service_elm	*ptr;

if (i>=nbr_service) return;

w_del_service(i);
nbr_service--;
for (ptr=service_root[i].first; ptr; ptr=ptr->next)
    free((char *)ptr);
if (i!=nbr_service)		/* deleted service is not the last of list */
    bcopy((char *)&service_root[i+1], (char *)&service_root[i],
	  sizeof(*service_root)*(nbr_service-i));
*service_root[nbr_service].host='\0';
service_root[nbr_service].info[1]=0;
service_root[nbr_service].first=NULL;
}

#ifdef M_USE_PROTOS
void free_services  (void)
#else
void	free_services()
#endif
{
t_service_elm	*ptr;
int	i;

for (i=0; i<nbr_service; i++) {
    for (ptr=service_root[i].first; ptr; ptr=ptr->next)
	free(ptr);
    service_root[i].info[1]=0;
    service_root[i].first=NULL;
    *service_root[i].host='\0';
    }
w_del_service((-1));
nbr_service=(-1);
svc_asked.first=NULL;
*svc_asked.host='\0';
svc_asked.info[1]=0;
}

#ifdef M_USE_PROTOS
void del_svc_host  (struct in_addr *host)
#else
void	del_svc_host(host)
struct in_addr	*host;
#endif
{
int	i;

for (i=0; i<nbr_service; i++) {
    if (!bcmp((char *)&service_root[i].host_addr, (char *)host,
	      sizeof(*host))) {
	free_service(i, 0);
	i--;	/* because service has been overwrite by next */
	}
    }
}

#ifdef M_USE_PROTOS
void close_modem  (void)
#else
void close_modem()
#endif
{
error("close modem\n");
if (ctrl_sock>=0)
    close(ctrl_sock);
if (data_sock>=0)
    close(data_sock);
ctrl_sock=data_sock=(-1);

if (in_fd!=data_sock && in_fd>=0)
    close(in_fd);
in_fd= (-1);

out_fd=loop[1];
prot_out_fd=null_fd;
status=ST_LOCAL;
connect_on=NO_COM;
w_status_line(NULL, "");
kill (getpid(), SIGUSR1);
(void)connection(ISVRNO);
}

#ifdef M_USE_PROTOS
void quitte_modem  (void)
#else
void quitte_modem()
#endif
{
if (ctrl_sock>=0) {
    char buf;

    buf=M_QUIT;
    (void)write(ctrl_sock, &buf, 1);
    }
close_modem();
}


#ifdef M_USE_PROTOS
void init_modem  (int *argc, char **argv)
#else
void	init_modem(argc,argv)
int	*argc;
char	**argv;
#endif
{

server_has_change=0;
fct_to_dist=was_fct_to_dist=NULL;
free_servers(SVRALL);
#ifdef	WithVXX
*number_to_dist='\0';
#endif

if (pipe(loop)) {
    perror("Error on pipe");
    w_quitte(-1);
    }
fcntl(loop[0], F_SETFL, O_NDELAY);
/*fcntl(loop[1], F_SETFL, O_NDELAY);*/
always_fd=loop[0];
to_fd=loop[1];
(void)w_set_input(always_fd, NULL);

null_fd=open("/dev/null",O_WRONLY);

if (*argc>=2) {
    if (!!strcmp(argv[1],"-stdin")) {
	fcntl(0, F_SETFL, O_NDELAY);
	in_fd=0;
	error("Debug inline\n");
#ifdef TO_COMPILE_CLEAN
	*argc++;
#endif
	argv++;
	}
    }
else {
    in_fd= (-1);
    }
out_fd=loop[1];
status=ST_LOCAL;
data_sock=ctrl_sock=(-1);
prot_out_fd=null_fd;
connect_on=NO_COM;
}

#ifdef M_USE_PROTOS
int connection  (int dev)
#else
int	connection(dev)
int	dev;
#endif
{
struct sockaddr_in	entr;
/*struct hostent		*hp;*/

if (status>=ST_DIST) return(status);

if (status>ST_LOCAL) deconnexion();

if (dev>=NBRSVRTYP) return(status);

while (server_has_change) {	/* if server liste from user has cahnged */
    free_servers(SVRALL);
    server_has_change=0;
    add_servers(SVRALL, server_name);
    if (dev==ISVRNO) {		/* if while trying connections sequence ... */
      if (servers_index>ISVRNO)	/* if not a one shoot */
	dev=servers_index;	/* restart with new sequence */
      servers_p=NULL;		/* cancel current sequence */
      servers_index=ISVRNO;
      }
    }

while (1) {	/* while no succeed connection and servers to try ... */
  if (dev == ISVRNO) {			/* essai la suite de la liste */
    if (servers_index<=ISVRNO || servers_p==NULL) return(status);
    for (servers_p=servers_p->next;	/* search next abvaible server */
	 servers_p;
	 servers_p=servers_p->next)
	if (!servers_p->bad) break;		/* Stop if not bad */
    if (servers_p==NULL) {		/* end of list ? */
	if (servers_index>ISVRSVC) {	/* ...dans une recherche de conexion */
	    w_status_line(NULL,"Echec a la demande de connexion");
	    if (add_been_refused) 
		show_info('8',
		  "Numero refuse par le(s) serveur(s)");
	    else
		show_info('8',
		  "Pas de serveur ou pas de ligne disponible pour le moment");
	    }
	else if (servers_index==ISVRSVC) {	/* ... si recherche service */
	    if (nbr_service<0) nbr_service=0;
	    w_set_service((-2));
	    }
	servers_index=ISVRNO;
	return(status);
	}
    strcpy(server_host, servers_p->host);
    server_host_addr= servers_p->host_addr;
    }

  if (dev>=ISVRSVC) {		/* si debut liste  */
    add_been_refused=0;		/* clear all flags */
    servers_index=dev;		/* type of devices need */
    servers_p=servers[dev];	/* begin of this device liste */
    for (servers_p=servers[servers_index=dev];	/* search an available host */
	 servers_p;
	 servers_p=servers_p->next)
	if (!servers_p->bad) break;	/* Stop if not bad */
    if (servers_p==NULL) {		/* end of list ? */
	if (servers_index>ISVRSVC) {	/* ... and connection attempt */
	    w_status_line(NULL, "Echec a la demande de connexion");
	    show_info('8', "Pas de serveur disponible pour le moment");
	    }
	else if (servers_index>ISVRSVC) {	/* ... in service search */
	    if (nbr_service<0) nbr_service=0;
	    w_set_service((-2));
	    }
	servers_index=ISVRNO;
	return(status);
	}
    strcpy(server_host, servers_p->host);
    server_host_addr= servers_p->host_addr;
    }

  if (dev == ISVRONE) {		/* one server connection (one shoot)*/
    servers_index=ISVRNO;
    servers_p=NULL;
    }

  w_status_line(NULL, "Connexion au serveur %s", server_host);

#ifdef toto
  if ((hp=gethostbyname(server_host))==NULL) {
    del_svc_host(server_host_addr);
    bad_servers(1<<servers_index, server_host);
    /*if (dev>= ISVRNO) */ {
	w_status_error(NULL, "Can't get hostname addr of %s: forget it ",
			     server_host);
	show_error('7', "Can't get hostname addr of %s: forget it ",
		    server_host);
	}
    if (dev == ISVRONE) {
	return(status);
	}
    continue;
    }
#endif

  if ((ctrl_sock=socket(AF_INET, SOCK_STREAM, 0))<0) {
    show_error('5', "Can't create socket");
    deconnexion();
    return(status);
    }

  {	/* OOB will be put in input flow */
    int	flag=1;

    if (setsockopt(ctrl_sock, SOL_SOCKET, SO_OOBINLINE,
			      (char *)&flag, sizeof(flag))) {
	perror("Can't set SO_OOBINLINE on option on ctrl socket");
	quitte(3);
	}
  }

  bzero((char *)&entr, sizeof entr);
#ifdef toto
  bcopy(hp->h_addr, (char *)&entr.sin_addr, hp->h_length);
#endif
  bcopy((char *)&server_host_addr,
	(char *)&entr.sin_addr,
	sizeof(server_host_addr));
  {
    struct servent	*sp;

    sp= getservbyname(MasterServiceName, MasterServiceProt);
    if (sp)
	entr.sin_port=sp->s_port;
    else
	entr.sin_port=htons(MasterPort);
  }
  entr.sin_family=AF_INET;

  if (connect(ctrl_sock, (struct sockaddr *)&entr, sizeof entr)<0) {
    del_svc_host(&server_host_addr);
    bad_servers(1<<servers_index, server_host);
    if (dev== ISVRONE) {	/* If one shoot*/
	if (errno==ECONNREFUSED) 
	    show_info('7',
		      "Impossible d'atteindre le serveur %s: Connection refuse",
		      server_host);
	else if (errno==ENETUNREACH)
	    show_info('7', "%s : Reseau inaccessible", server_host);
	else 
	    show_error('7', "%s : Can't connect", server_host);
	return(status);
	}
    if (errno==ECONNREFUSED) {
	w_status_line(NULL,
		      "Impossible d'atteindre le serveur %s: Connection refuse",
		      server_host);
	log_info('7',
		  "Impossible d'atteindre le serveur %s: Connection refuse",
		  server_host);
	}
    else if (errno==ENETUNREACH) {
	w_status_line(NULL, "%s : Reseau inaccessible", server_host);
	log_info('7', "%s : Reseau inaccessible", server_host);
	}
    else  {
	w_status_error(NULL, "%s : Can't connect", server_host);
	log_error('7', "%s : Can't connect", server_host);
	}
    close(ctrl_sock);	
    ctrl_sock=(1);
    continue;
    }
  break;
  }
status=ST_IDENT;
kill (getpid(), SIGUSR1);
flag_alea=0;
return (status);
}


#ifdef M_USE_PROTOS
int deconnexion  (void)
#else
int	deconnexion()
#endif
{
servers_p=NULL;
servers_index=ISVRNO;

if (status==ST_LOCAL) return status;
if (ctrl_sock>=0) {
    char buf;

    buf=M_QUIT;
    (void)write(ctrl_sock, &buf, 1);
    }
close_modem();
return (status);
}

#ifdef	WithVXX
#ifdef M_USE_PROTOS
void dial_modem  (char *tmp_nbr)
#else
void	dial_modem(tmp_nbr)
char	*tmp_nbr;
#endif
{
unsigned char	nbr[NUMBER_LEN+3];
int	i,j;

if (status!=ST_DIST) {
    strncpy(number_to_dist, tmp_nbr, NUMBER_LEN);
    (void)do_when_ready(ISVRV23, dial_modem, "s", number_to_dist);
    return;
    }

j=2;
for (i=0; i<NUMBER_LEN; i++) {
    if (!tmp_nbr[i])
	break;
    nbr[j++]=tmp_nbr[i];
    }
nbr[j]='\0';
nbr[1]=j-2;
nbr[0]=M_DIAL;


if (write(ctrl_sock, nbr, j)!=j) {
    close_modem();
    return;
    }
return;
}
#endif

#ifdef M_USE_PROTOS
void when_ready_done  (void)
#else
void	when_ready_done()
#endif
{
servers_p=NULL;
servers_index=ISVRNO;
fct_to_dist=was_fct_to_dist=NULL;
}

#ifdef M_USE_PROTOS
void cancel_connex  (void)
#else
void	cancel_connex()
#endif
{
when_ready_done();
deconnexion();
}


/* With ctrl_modem normaly only Command MSG should arrived from server */

#ifdef M_USE_PROTOS
void ctrl_modem  (void)
#else
void	ctrl_modem()
#endif
{
int i;
static unsigned char	buf[256];
fd_set	rfds, efds;
struct	timeval	to;
int	oob;

/*error("ctrl_modem\n");*/
if (ctrl_sock<0) { 
	/*error("ctrl_sock <0\n");*/
	return;
	}
to.tv_sec=0;
to.tv_usec=0;
FD_ZERO(&rfds);
FD_ZERO(&efds);
FD_SET(ctrl_sock, &rfds);
FD_SET(ctrl_sock, &efds);
if ((i=select(ctrl_sock+1, &rfds, NULL, &efds, &to))<=0) {
    /*if (i<0) perror("Select ");
    error("select dit : rien\n");*/
    return;
    }
if (ioctl(ctrl_sock, SIOCATMARK, (char *)&oob))
    perror ("ioctl(ctrl_sock, SIOCATMARK, (char *)&oob)");
if (oob) error("ctrl_sock SIOCATMARK\n");
if (FD_ISSET(ctrl_sock, &rfds)) {
  error( "Data on ctrl_sock in normal band !\n");
  if ((i=read(ctrl_sock, buf, 1))<0) {
      perror("Read modem socket");
      /*close_modem();*/
      return;
      }
  }
else {
  if (FD_ISSET(ctrl_sock, &efds)) {
    error( "something arrived in Out Of Band %s!!\n", oob?"et SIOCATMARK":"sans SIOCATMARK");
    if (!oob) return;
    if ((i=recv(ctrl_sock, buf, 1, MSG_OOB))<0) {
	if (errno == EINVAL)
	
	perror("Recv modem socket OOB");
	close_modem();
	return;
	}
    }
  else {
    show_info('5', "Select out without raison !!");
    }
	
  }
if (i==0) {
    error("distant Connection closed\n");
    close_modem();
    return;
    }
int_modem(ctrl_sock, buf, i);
}

#ifdef M_USE_PROTOS
void int_modem  (int sock, unsigned char *buf, int i)
#else
void	int_modem(sock, buf, i)
int	i;
int	sock;
unsigned char	*buf;
#endif
{
long	l;
unsigned char	msg[256];

error("Traite code %c\n",*buf & 0x7f);
switch(*buf) {
case M_HEADER:
    fprintf(stderr,"Error because HEADER\n");
    break;
case M_NOP:
    break;
case M_FALSE:
case M_OK:
    error("unknow\n");
    break;
/******************************************************************************/
/* server say no more slot free in his table                                  */
/******************************************************************************/
case M_FULL:
    error("serveur full\n");
    show_info('6', "Point de connexion sature");
    close_modem();
    break;
/******************************************************************************/
/* server say client give a bad key                                           */
/******************************************************************************/
case M_BADKEY:
/*
    log_info('7', "Mauvaise identification :\n      Mauvaise version ou Mauvais serveur");
*/
    break;
/******************************************************************************/
/* server say user give bad username/password                                 */
/******************************************************************************/
case M_REJ_PASS:
    error("M_REJ_PASS\n");
    show_info('5', "Password incorrect. Connexion refusee on %s.", server_host);
    close_modem();
    break;
/******************************************************************************/
/* server ask username/password to identify user                              */
/******************************************************************************/
case M_ASK_PASS: {
    char	buf[256];
    error("M_ASK_PASS\n");
    sprintf(buf,
	    "Programme non assermente pour %s\nEntrez :Username Password",
	    server_host);
    w_ask_pass(buf);
    }
    break;
/******************************************************************************/
/* server ask identification of user to client                                */
/******************************************************************************/
case M_ID:
    { long	id;
    struct passwd *pwentry;
    int	len;

    error("M_ID\n");
    *msg= *buf;
    id=getuid();
    if ((pwentry=getpwuid(id))==NULL) {
	show_error('6', "Your are not a referenced user ");
	fprintf(stderr, "Your are not a referenced user ");
	len=7;
	bcopy("default", &msg[2], len);
	}
    else {
	len=strlen(pwentry->pw_name);
	len=(len>8)?8:len;
	bcopy(pwentry->pw_name, &msg[2], len);
	}
    msg[2+len]=' ';	/* for scanf */
    len++;
    if (gethostname(&msg[2+len], 200)) {
	perror("can't get name of your host");
	quitte(3);
	}
    len+=strlen(&msg[2+len]);
    msg[1]=(unsigned char)len;
    if (write(sock, msg, len+2)!=(len+2)) {
	close_modem();
	break;
	}
    w_status_line(NULL, "");
    status=ST_DIST;
    kill (getpid(), SIGUSR1);
    if (fct_to_dist) {
	do_because_ready();
	break;
	}
    }
    break;
/******************************************************************************/
/* server say that user give a good username/password                         */
/******************************************************************************/
case M_OK_PASS:
    error("M_OK_PASS\n");
    w_status_line(NULL, "");
    status=ST_DIST;
    kill (getpid(), SIGUSR1);
    if (fct_to_dist) {
	do_because_ready();
	break;
	}
    break;
/******************************************************************************/
/* server say that communication will be shutdown                             */
/******************************************************************************/
case M_WILL_END:
    error("M_WILL_END\n");
    if (read(sock, msg, 1)!=1) {
	perror("Read modem socket");
	close_modem();
	break;
	}
    show_info('9', "La duree maximum de communication va etre atteinte\n\
La communication va sera coupee dans %d sec.", (int)*msg);
    w_status_line(NULL, "La connexion va bientot etre coupee ...");
    break;
/******************************************************************************/
/* server say that communication media is HS                                  */
/******************************************************************************/
case M_HS: {
    int	len;
    error("M_HS\n");
    if (read(sock, msg, 1)!=1) {
	perror("Read modem socket");
	close_modem();
	break;
	}
    len= *msg;
    error("Message M_HS, len %d\n", len);
    if (read(sock, msg, len)!=len) {
	perror("Read modem socket");
	close_modem();
	break;
	}
    msg[len]='\0';
    show_info('6', msg);
    break;
    }
/******************************************************************************/
/* server say client has a out of date service table                          */
/******************************************************************************/
case M_OUT_DATE: {
    int i;
    error("M_OUT_DATE\n");
    show_info('9', "Repetez votre demande");
    if (!*svc_asked.host) break;
    for (i=0; i<nbr_service; i++)	/* erase service lst */
	if (!bcmp((char *)&service_root[i].host_addr,
		  (char *)&svc_asked.host_addr,
		  sizeof(svc_asked.host_addr))
	    && service_root[i].info[0] == svc_asked.info[0]) {
		free_service(i, 1);
		break;
		}
    }
    break;
/******************************************************************************/
/* server ask client to retry to connect                                      */
/******************************************************************************/
case M_RECONNECT:{
    int	len;
    error("M_RECONNECT\n");
    if (read(sock, msg, 1)!=1) {
	perror("Read modem socket");
	close_modem();
	break;
	}
    len= *msg;
    strcpy(msg,"Reconnect: ");
    if (read(sock, msg, len)!=len) {
	perror("Read modem socket");
	close_modem();
	break;
	}
    msg[len]='\0';
    show_info('5', msg);
    break;
    }
/******************************************************************************/
/* server say that number is bad formatingle                                  */
/******************************************************************************/
case M_BAD_NBR:
    error("M_BAD_NBR\n");
    show_info('9', "Le numero est malforme");
    break;
/******************************************************************************/
/* server say that communication had been hang                                */
/******************************************************************************/
case M_HANG:
    error("hang\n");
    when_ready_done();
    w_status_line(NULL, "");
    close_modem();
    break;
/******************************************************************************/
/* server ask client to certify it's origin                                   */
/******************************************************************************/
case M_ALEA: {
    unsigned long	alea;
    struct sockaddr_in	addr, addr_svr;
    unsigned char	pkt[12];
    u_short		port;
    int			len;
    int			a1,a2,a3,a4;

    error("M_ALEA\n");
    error("identification\n");
    if (flag_alea) {
	error("double identification\n");
	close_modem();
	}
    flag_alea=1;

    if (read(sock, msg, 4)!=4) {
	close_modem();
	return;
	}
    alea=char2long(msg);

    len=sizeof(addr);
    if (getsockname(sock, (struct sockaddr *)&addr, &len)!=0) {
	show_error('5', "Erreur dans la lecture des infos socket (sockname)");
	close_modem();
	return;
	}
    if (len!=sizeof(addr)) {
	show_info('5', "Mauvaise longueur d'infos socket : %d", len);
	close_modem();
	return;
	}

    len=sizeof(addr_svr);
    if (getpeername(sock, (struct sockaddr *)&addr_svr, &len)!=0) {
	show_error('5', "Erreur dans la lecture des infos socket (peername)");
	close_modem();
	return;
	}
    if (len!=sizeof(addr_svr)) {
	show_info('5', "Mauvaise longueur d'infos socket : %d", len);
	close_modem();
	return;
	}

    if (sscanf( inet_ntoa(addr.sin_addr), "%d.%d.%d.%d",
		&a1, &a2, &a3, &a4)!=4) {
	show_info('5', "Erreur de conversion des adresse IP");
	close_modem();
	return;
	}

    pkt[0]=a1;
    pkt[1]=a2;
    pkt[2]=a3;
    pkt[3]=a4;
    port=ntohs(addr.sin_port);
    pkt[4]=(port & 0xff);
    pkt[5]=((port>>8) & 0xff);

    if (sscanf( inet_ntoa(addr_svr.sin_addr), "%d.%d.%d.%d",
		&a1, &a2, &a3, &a4)!=4) {
	show_info('5', "Erreur de conversion des adresse IP du serveur");
	close_modem();
	return;
	}

    pkt[0+6]=a1;
    pkt[1+6]=a2;
    pkt[2+6]=a3;
    pkt[3+6]=a4;
    port=ntohs(addr_svr.sin_port);
    pkt[4+6]=(port & 0xff);
    pkt[5+6]=((port>>8) & 0xff);

    make_key(alea, pkt, &msg[1]);

    *msg=M_KEY;
    if (write(sock, msg, 13)!=13) {
	show_error('5', "Erreur d'ecriture sur sock");
	close_modem();
	break;
	}
    }
    break;
/******************************************************************************/
/* server say that client is in N position in waiting queue to media          */
/******************************************************************************/
case M_POS:
    error("M_POS\n");
    w_status_line(NULL, "");
    if (read(sock, msg, 4)!=4) {
	close_modem();
	return;
	}
    if (status!=ST_WAIT) {
	when_ready_done();
	w_status_line(NULL, "Erreur interne !!!");
	error("Position d'attente sans wait !!!\n");
	}
    l=char2long(msg);
    if (l<=0) {
	w_status_line(NULL, "...");
	when_ready_done();
	break;
	}
    if (servers_p)
	if (servers_p->next)
	    w_status_line(try_next_host,
			  "Pour essayer d'autre lignes faire Annuler");
    show_info('9', "Vous etes en position %ld d'attente", l);
    break;
/******************************************************************************/
/* server say that communication request is accepted                          */
/******************************************************************************/
case M_ACCEPTED:
    error("M_ACCEPTED\n");
    status=ST_WAIT;
    kill (getpid(), SIGUSR1);
    break;
/******************************************************************************/
/* server say communication request request is rejected                       */
/******************************************************************************/
case M_REFUSED:
    error("M_REFUSED\n");
    /*del_svc_host(&server_host_addr); porque !!!??? */
    show_info('9', "Le numero est refuse");
    add_been_refused=1;
    close_modem();
    break;
/******************************************************************************/
/* server say that it's establish communication                               */
/******************************************************************************/
case M_DIAL:
    error("M_DIAL\n");
    when_ready_done();
    w_status_line(NULL, "");
    status=ST_DIAL;
    kill (getpid(), SIGUSR1);
    break;
/******************************************************************************/
/* server say that communication establishment fail                           */
/******************************************************************************/
case M_CONNECT_FAIL:
    error("M_CONNECT_FAIL\n");
    show_info('7', "Erreur de prise de ligne ou de connexion au serveur refusee\nConnection failure\n");
    close_modem();
    modem_status&= ~(MODEM_AA|MODEM_PCE|MODEM_FLUX);
    break;
/******************************************************************************/
/* server say that it haven't any usable communication device for moment      */
/******************************************************************************/
case M_NO_USABLE:
    error("M_NO_USABLE\n");
    del_svc_host(&server_host_addr);
    show_info('7', "Aucune ligne n'est en service pour le moment\n\
Veuillez reessayer plus tard\n");
    w_status_line(NULL, "Aucune ligne n'est en service pour le moment, Veuillez reessayer plus tard");
    close_modem();
    break;
/******************************************************************************/
/* server say taht communication is establish                                 */
/******************************************************************************/
case M_CONNECT: {
    int	id;
    error("M_CONNECT\n");
    if (read(sock, msg, 1)!=1) {
	perror("Read modem socket");
	close_modem();
	break;
	}
    id= *msg;
    connect_on=id;
    when_ready_done();
    error("connexion etabie\n");
    w_status_line(NULL, "Connexion etablie");
    data_sock=ctrl_sock;
    ctrl_sock=(-1);
				/* Fait dans le serveur */
#ifdef toto
    msg[0]='\23';	/*SEP 5/3 */
    msg[1]=0x53;
    write(data_sock, msg, 2);	/* pas de verif, fait ch... */
#endif
    in_fd=data_sock;
    out_fd=data_sock;
    status=ST_CONNECT;
    kill (getpid(), SIGUSR1);
    fcntl(in_fd, F_SETFL, O_NDELAY);
    break;
    }
/******************************************************************************/
/* server give its services lists                                             */
/******************************************************************************/
/* BUG: for a server if a type of communication service disapear and client   *
* have already read list of service and several type of communication services*
* are avaible then this service will stay in local client list                */
case M_SRV_LST: {
    int i, cnt;
    t_service_elm	*ptr, *last, foo;
    t_service		svc;
    int			skip;
    char		nb;
    int			place;

    error("M_SRV_LST\n");
    if (read(sock, &nb, 1)!=1) {
	close_modem();
	return;
	}
    for (cnt=0; cnt<nb; cnt++) {
	skip=0;
	if (read(sock, &svc, sizeof(svc))!=sizeof(svc)) {
	    close_modem();
	    return;
	    }
	if (svc.info[1] == 0 ) {	/* no service from this server */
	    if (nbr_service<0) {
		nbr_service = 0;
		w_set_service((-2));
		}
	    else {
		del_svc_host(&server_host_addr);
		}
	    close_modem();
	    return;
	    }
	/* record current connection addr as the services server addr */
	bcopy((char *)&server_host_addr,
	      (char *)&svc.host_addr,
	      sizeof(svc.host_addr));

	if (nbr_service<0) nbr_service=0;

	skip=0;
	place=nbr_service;		/* place it at the end if new */
	for (i=0; i<nbr_service; i++) {	/* overwrite old one if exist and need*/
	    if (!bcmp((char *)service_root[i].unique_id,
		      (char *)svc.unique_id,
		      sizeof(svc.unique_id))
		&& service_root[i].info[0] == svc.info[0]) {
		if (bcmp(service_root[i].key, svc.key, 4))
		    place=i;	/* if already exist then override it ... */
		else
		    skip=1;
		break;
		}
	    }
	if (place==NBRMAXSVC || skip) {	/* skip if table full */
	    for (i=0; i< svc.info[1]; i++) 
		if (read(sock, &foo, sizeof(foo))!=sizeof(foo)) {
		    show_error('5', "Error while skiping services %d ", i);
		    break;
		    }
	    if (skip) continue;
	    w_status_line(NULL, "");
	    when_ready_done();		/* no more space for rest */
	    close_modem();
	    return;			/* close modem and quit */
	    }

	if (place!=nbr_service)	/* overwrite a service */
	    for (ptr=service_root[place].first; ptr; ptr=ptr->next)
		free((char *)ptr);
	bcopy((char *)&svc, (char *)&service_root[place], sizeof(svc));
	service_root[place].first=NULL;

	for (i=0; i<svc.info[1]; i++) {	/* for all elements of service list */
	    if ((ptr=(t_service_elm *)malloc(sizeof(t_service_elm)))==NULL) {
		perror("Can't malloc for service entry");
		free_service(place, 0);
		when_ready_done();		/* no more space for rest */
		close_modem();			/* abort all */
		return;
		}
	    if (read(sock, ptr, sizeof(t_service_elm))
		    != sizeof(t_service_elm)) {
		show_error('5', "Error while reading services %d (bad packet length) ", i);
		free_service(place, 0);
		close_modem();
		/* may lost already allocated memory from previous element
		   but dont want to lost time to free it for moment !!  */
		return;
		}
	    if (!service_root[place].first) {
		ptr->next=NULL;
		last=service_root[place].first=ptr;
		}
	    else {
		last->next=ptr;
		ptr->next=NULL;
		last=ptr;
		}
	    }
	w_set_service(place);
	if (place==nbr_service)		/* new entry ? */
	    nbr_service++;
	}
    close_modem();	/* try next server */
    }
    break;
/******************************************************************************/
/* server ask if client is in PADX3 mode ?                                    */
/******************************************************************************/
case M_ASK_PADX3:
    error("M_ASK_PADX3\n");
    *msg=M_PADX3;
    msg[1]=(acquittement & PADX3_MSK)?'1':'0';
    if (write(sock, msg, 2)!=2) {
	show_info('4', "Erreur dans la transmission de l'etat Pad-X3");
	close_modem();
	break;
	}
    break;
/******************************************************************************/
/* server ask version of client (for eventual backware compatibility          */
/******************************************************************************/
case M_ASK_VER:
    error("M_ASK_VER\n");
    *msg=M_VER;
    msg[1]=(MINITEL_VERSION)+'0';
    msg[2]=(MINITEL_RELEASE)+'0';
    msg[3]=(MINITEL_SUBRELEASE)+'0';
    if (write(sock, msg, 4)!=4) {
	show_info('4', "Erreur dans la transmission du numero de version");
	close_modem();
	break;
	}
    break;
/******************************************************************************/
/* server give its version                                                    */
/******************************************************************************/
case M_VER:
    error("M_VER\n");
    if (read(sock, msg, 3)!=3) {
	perror("Read modem socket");
	close_modem();
	break;
	}
    break;	
/******************************************************************************/
/* server give other avaible server for a type of communication               */
/******************************************************************************/
case M_TRY_ALSO:{
    int	len, id;
    error("M_TRY_ALSO\n");
    if (read(sock, msg, 2)!=2) {
	perror("Read modem socket");
	close_modem();
	break;
	}
    id=msg[0];
    len=msg[1];
    if (read(sock, msg, len)!=len) {
	perror("Read modem socket");
	close_modem();
	break;
	}
    msg[len]='\0';
    error("Try also %s for com. %d\n", msg, id);
    add_servers(SVRSVC | 1<<id, msg);
    break;
    }
/******************************************************************************/
/* server say that a type of communication isn't avable for its               */
/******************************************************************************/
case M_NOT_SUPPL:{
    int	id;
    error("M_NOT_SUPPL\n");
    if (read(sock, msg, 1)!=1) {
	perror("Read modem socket");
	close_modem();
	break;
	}
    id= *msg;
    error("%s don't support com. %d\n", server_host, id);
    bad_servers(1<<id, server_host);
    close_modem();
    break;
	}
default:
	error("M_...UNKNOWN\n");
    }		/* end of case */
}

#ifdef M_USE_PROTOS
int hang_modem  (void)
#else
int	hang_modem()
#endif
{
error("Hang modem\n");
close_modem();
return(status);
}

#ifdef M_USE_PROTOS
int status_minitel  (void)
#else
int	status_minitel()
#endif
{
return( status);
}

#ifdef M_USE_PROTOS
int open_file  (char *name, int flags, int mode)
#else
int	open_file(name, flags, mode)
char	*name;
int	flags;
int	mode;
#endif
{
int	inf;

if ((inf=open(name, flags, mode))<0) {
    show_error('4', "Erreur d'ouverture du fichier %s", name);
    return(inf);
    }
fcntl(inf, F_SETFL, O_NDELAY);
return(inf);
}


#ifdef M_USE_PROTOS
void send_passwd  (char *pass)
#else
void	send_passwd(pass)
char	*pass;
#endif
{
unsigned char	buf[32];
int	len;

buf[0]=M_PASSWD;
buf[1]=(unsigned char)(len=strlen(pass));
bcopy(pass, &buf[2], len);
if (write(ctrl_sock, buf, len+2)!=(len+2)) {
    close_modem();
    }
}

#ifdef M_USE_PROTOS
void ask_list_service  (void)
#else
void	ask_list_service()
#endif
{
unsigned char	buf[1];

if (status!=ST_DIST) {
    (void)do_when_ready(ISVRSVC, ask_list_service, "");
    return;
    }

buf[0]=M_ASK_LST;
if (write(ctrl_sock, buf, 1)!=1) {
    close_modem();
    }
}

#ifdef M_USE_PROTOS
void select_service  (t_service *svc)
#else
void	select_service(svc)
t_service	*svc;
#endif
{
unsigned char	buf[1+sizeof(t_service_ask)];
static	t_service	local_svc;
t_service_ask	ask;

if (status<=ST_DIST && status>ST_LOCAL)	/* si deja connecte */
    /*if (strcmp(server_host, svc->host))	*/ /* sur un host different */
    if (bcmp((char *)&server_host_addr,
	     (char *)&svc->host_addr,
	     sizeof(svc->host_addr)))	/* sur un host different */
	cancel_connex();		/* coupe la connexion */

if (status!=ST_DIST) {			/* si pas connecte au host */
    bcopy((char *)svc, (char *)&local_svc, sizeof(local_svc));
    strcpy(server_host, svc->host);
    server_host_addr = svc->host_addr;
    (void)do_when_ready(ISVRONE, select_service, "s", (char *)&local_svc);
    return;
    }

bcopy((char *)svc, (char *)&svc_asked, sizeof(svc_asked));
bcopy((char *)svc->info, (char *)ask.info, 4);
bcopy((char *)svc->key, (char *)ask.key, 4);
buf[0]=M_ASK_SRV;
bcopy((char *)&ask, (char *)&buf[1], sizeof(ask));
if (write(ctrl_sock, buf, sizeof(ask)+1)!=(sizeof(ask)+1)) {
    close_modem();
    }
}


#ifdef _ANSI_C_
int	do_when_ready(int index, ...)
#else
int	do_when_ready(va_alist)
va_dcl
#endif
{
va_list	args;
void	(*fct)();
char	*fmt;
#ifdef _ANSI_C_
va_start(args, index);
#else
int	index;

va_start(args);
index=va_arg(args, int);
#endif

if (status>=ST_WAIT) {
    va_end(args);
    return(status);
    }
if (status<ST_IDENT)
    if (connection(index)<ST_IDENT) {
	va_end(args);
	fct_to_dist=NULL;
	return(status);
	}


was_fct_to_dist=fct=(void (*)())va_arg(args, void *);

fmt=va_arg(args, char *);
switch(*fmt) {
case	'\0': break;
case 	'p':
case	's': any_arg.arg_ptr=va_arg(args, char *); break;
case	'c': any_arg.arg_char=va_arg(args, char); break;
case	'i': any_arg.arg_int=va_arg(args, int); break;
case	'l': any_arg.arg_long=va_arg(args, long); break;
case	'f': any_arg.arg_float=va_arg(args, float); break;
case	'd': any_arg.arg_double=va_arg(args, double); break;
default	:
	error("Unknow type '%c'; ignore do_when_ready()\n", *fmt);
	va_end(args);
	fct_to_dist=NULL;
	return(status);
    }
va_end(args);

*arg_list= *fmt;

fct_to_dist=fct;
if (status==ST_DIST) {
    (*fct)(args);
    return(status);
    }


return(status);
}

#ifdef M_USE_PROTOS
void do_because_ready  (void)
#else
void	do_because_ready()
#endif
{
error("do_because_ready() %p\n", fct_to_dist);
if (!fct_to_dist) return;
switch(*arg_list) {
case	'\0': (fct_to_dist)(); break;
case 	'p':
case	's': (fct_to_dist)(any_arg.arg_ptr); break;
case	'c': (fct_to_dist)(any_arg.arg_char); break;
case	'i': (fct_to_dist)(any_arg.arg_int); break;
case	'l': (fct_to_dist)(any_arg.arg_long); break;
case	'f': (fct_to_dist)(any_arg.arg_float); break;
case	'd': (fct_to_dist)(any_arg.arg_double); break;
default	:
    error("Unknow type '%c' in do_because_ready; Ignore ot\n", *arg_list);
    break;
    }
/*fct_to_dist=NULL;*/
}

#ifdef	ClientX25
#ifdef M_USE_PROTOS
void formated_dial_x25  (char *tmp_nbr)
#else
void	formated_dial_x25(tmp_nbr)
char	*tmp_nbr;
#endif
{
if (status!=ST_DIST) {
    bcopy(tmp_nbr, x25_info, (int)(tmp_nbr[1]+2));
    (void)do_when_ready(ISVRX25, formated_dial_x25, "s", x25_info);
    return;
    }

if (write(ctrl_sock, tmp_nbr, (int)(tmp_nbr[1]+2))!=(tmp_nbr[1]+2)) {
    close_modem();
    return;
    }
return;
}

#ifdef M_USE_PROTOS
void dial_x25  (char *nbrd, char *data, char *passwd, int prof, int transc, int poss, int fast)
#else
void	dial_x25(nbrd, data, passwd, prof, transc, poss, fast)
char	*nbrd, *data, *passwd;
int	prof, transc, poss, fast;
#endif
{
char	nbr[X25_MSG_LEN+2];
char	*p, *p2;

p=nbr+2;
p2=nbrd; do { *p++ = *p2; } while(*p2++);
p2=data; do { *p++ = *p2; } while(*p2++);
p2=passwd; do { *p++ = *p2; } while(*p2++);
*p++ =(unsigned char)prof;
*p++ =(unsigned char)transc;
*p++ =(unsigned char)poss;
*p++ =(unsigned char)fast;

nbr[1]=(unsigned char)(p-(&nbr[2]));
nbr[0]=M_X25;

formated_dial_x25(nbr);
return;
}
#endif

#ifdef M_USE_PROTOS
t_host_list *add_svr_lst  (t_host_list *ref, char *lst)
#else
t_host_list	*add_svr_lst(ref, lst)
t_host_list	*ref;
char	*lst;
#endif
{
char		*p, *l;
char		*tmp;
t_host_list	*i, *last, loc, *ptr;
int		flag;
struct in_addr	addr;
char		*name_str;

if (!lst ) return(NULL);
if (!*lst) return(ref);
if (!(tmp=(char *)malloc(strlen(lst)))) {
    perror("Can't malloc() to parse servers list");
    return(ref);
    }
flag=0;
for (p=tmp, l=lst;*l;l++) {
    if (isspace(*l)) {
	if (!flag) *p++ =' ';
	flag=1;
	}
    else {
	*p++ =tolower(*l);
	flag=0;
	}
    }

if (flag) p[-1]='\0';	/* remove leading space if there is */
else *p='\0';

error("Add servers >%s<\n", tmp);

*loc.host='\0';
loc.next=NULL;
if (!ref) ptr= &loc;
else ptr=ref;

for (l=p=tmp; l; p=l+1) {	/* pour tous les mots de la chaine ... */
    l=strchr(p, ' ');		/* recherche un separateur */
    if (l) *l='\0';		/* si sep. trouve alors fin de mots */
    if (strtoaddr(p, &addr)) {	/* convertie and adresse IP */
	w_status_error(NULL, "Can't get hostname addr of %s: forget it ", p);
	show_error('7', "Can't get hostname addr of %s: forget it ", p);
	continue;
	}
    if (!(name_str=addrtostr(&addr))) {	/* CAUTION do not use adresse convertion
					  function before use name_str */
	w_status_error(NULL, "Can't get hostname of %s: forget it ", p);
	show_error('7', "Can't get hostname of %s: forget it ", p);
	continue;
	}
    for (last=i=ptr; i; i=i->next)	/* pour toute la liste ... */
	if (!bcmp((char *)&i->host_addr, (char *)&addr, sizeof(addr))) break;
	else last=i;
    if (i) continue;

    if (!(last->next=(t_host_list *)malloc(sizeof(t_host_list)))) {
	perror("Can't malloc to insert host in host list");
	free(tmp);
	return(ref);
	break;
	}
    strncpy(last->next->host, name_str, 64);
    last->next->host_addr=addr;
    last->next->bad=0;
    last->next->next=NULL;
    }

free(tmp);
return((ref?ref:loc.next));
}

#ifdef M_USE_PROTOS
t_host_list *free_svr_lst  (t_host_list *ptr)
#else
t_host_list *	free_svr_lst(ptr)
t_host_list	*ptr;
#endif
{
t_host_list	*next;

while (ptr) {
    next=ptr->next;
    free(ptr);
    ptr=next;
    }
return (NULL);
}

#ifdef M_USE_PROTOS
t_host_list *del_svr_lst  (t_host_list *ref, char *lst, t_host_list **ofs)
#else
t_host_list *	del_svr_lst(ref, lst, ofs)
char	*lst;
t_host_list	*ref;
t_host_list	**ofs;
#endif
{
char		*p, *l;
char		*tmp;
t_host_list	*i, *last, *ptr;
int		flag;
struct in_addr	addr;

if (!ref) return(ref);
if (!lst ) return(NULL);
if (!*lst) return(ref);
if (!(tmp=(char *)malloc(strlen(lst)))) {
    perror("Can't malloc() to parse servers list");
    return(ref);
    }
flag=0;
for (p=tmp, l=lst;*l;l++) {
    if (isspace(*l)) {
	if (!flag) *p++ =' ';
	flag=1;
	}
    else {
	*p++ =tolower(*l);
	flag=0;
	}
    }

if (flag) p[-1]='\0';	/* remove leading space if there is */
else *p='\0';
error("Del servers >%s<\n", tmp);

ptr=ref;

for (l=p=tmp;l;p=l+1) {
    l=strchr(p, ' ');
    if (l) *l='\0';
    if (strtoaddr(p, &addr)) {	/* convertie and adresse IP */
	w_status_error(NULL, "Can't get hostname addr of %s: forget it ", p);
	show_error('7', "Can't get hostname addr of %s: forget it ", p);
	continue;
	}
    for (last=i=ptr; i; i=i->next)	/* pour toute la liste ... */
	if (!bcmp((char *)&i->host_addr, (char *)&addr, sizeof(addr))) break;
	else last=i;
    if (!i) continue;
    if (i==ref) ref=i->next;
    else last->next=i->next;
    if ((i=(*ofs))) *ofs=i->next;
    free(i);
    }

free(tmp);
return(ref);
}


#ifdef M_USE_PROTOS
t_host_list *bad_svr_lst  (t_host_list *ref, char *lst)
#else
t_host_list *	bad_svr_lst(ref, lst)
t_host_list	*ref;
char	*lst;
#endif
{
char		*p, *l;
char		*tmp;
t_host_list	*i, *last, *ptr;
int		flag;
struct in_addr	addr;

if (!ref) return(ref);
if (!lst ) return(NULL);
if (!*lst) return(ref);
if (!(tmp=(char *)malloc(strlen(lst)))) {
    perror("Can't malloc() to parse servers list");
    return(ref);
    }
flag=0;
for (p=tmp, l=lst;*l;l++) {
    if (isspace(*l)) {
	if (!flag) *p++ =' ';
	flag=1;
	}
    else {
	*p++ =tolower(*l);
	flag=0;
	}
    }

if (flag) p[-1]='\0';	/* remove leading space if there is */
else *p='\0';
error("Bad servers >%s<\n", tmp);

ptr=ref;

for (l=p=tmp;l;p=l+1) {
    l=strchr(p, ' ');
    if (l) *l='\0';
    if (strtoaddr(p, &addr)) {	/* convertie and adresse IP */
	w_status_error(NULL, "Can't get hostname addr of %s: forget it ", p);
	show_error('7', "Can't get hostname addr of %s: forget it ", p);
	continue;
	}
    for (last=i=ptr; i; i=i->next)	/* pour toute la liste ... */
	if (!bcmp((char *)&i->host_addr, (char *)&addr, sizeof(addr))) break;
	else last=i;
    if (i) i->bad=1;
    }

free(tmp);
return(ref);
}




#ifdef M_USE_PROTOS
void add_servers  (long unsigned int msk, char *str)
#else
void	add_servers(msk, str)
unsigned long	msk;
char	*str;
#endif
{
int	i;
unsigned long	index;

for (index=1,i=0; i<NBRSVRTYP; index<<=1,i++) {
    if (index & msk)
	servers[i]=add_svr_lst(servers[i], str);
    }
}

#ifdef M_USE_PROTOS
void del_servers  (long unsigned int msk, char *str)
#else
void	del_servers(msk, str)
unsigned long	msk;
char	*str;
#endif
{
int	i;
unsigned long	index;

for (index=1,i=0; i<NBRSVRTYP; index<<=1,i++) {
    if (index & msk)
	servers[i]=del_svr_lst(servers[i], str, &servers_p);
    }
}

#ifdef M_USE_PROTOS
void bad_servers  (long unsigned int msk, char *str)
#else
void	bad_servers(msk, str)
unsigned long	msk;
char	*str;
#endif
{
int	i;
unsigned long	index;

for (index=1,i=0; i<NBRSVRTYP; index<<=1,i++) {
    if (index & msk)
	servers[i]=bad_svr_lst(servers[i], str);
    }
}

#ifdef M_USE_PROTOS
void free_servers  (long unsigned int msk)
#else
void	free_servers(msk)
unsigned long	msk;
#endif
{
int	i;
unsigned long	index;

for (index=1,i=0; i<NBRSVRTYP; index<<=1,i++) {
    if (index & msk)
	servers[i]=free_svr_lst(servers[i]);
    }
servers_p=NULL;
}

#ifdef M_USE_PROTOS
void try_next_host  (void)
#else
void	try_next_host()
#endif
{

w_status_line(NULL, "Lignes suivantes ...");
close_modem();
}
