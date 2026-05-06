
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
#ifdef HAVE_SYS_TERMIOS_H
#include <sys/termios.h>
#else
#include <termios.h>
#endif
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <signal.h>
#include <errno.h>
#include <sys/wait.h>
#include <pwd.h>
#include <arpa/inet.h>

#include "define.h"
#include "key.h"
#include "mregexp.h"
#include "net.h"
#include "signaux.h"
#include "usleep.h"
#include "mfcntl.h"
#include "modem.h"
#include "v23.h"
#include "x25.h"
#include "miniteld.h"


#ifndef CIBAUD
#define CIBAUD 0
#endif

static t_service	service_root;
static t_vxx_svc_lst	*service_lst=NULL;
static int		nbr_service=0;

char	extern_number[10];
char	regional_number[10];
char	inter_region_number[10];
char	international_number[10];

static char	pause_char[] = PAUSE_CHAR;
static char	wait_ton_char[] = WAIT_TON_CHAR;
static char	long_break[] = LONG_BREAK;

static int	time_to_leave;

int	modem_in_use;
int	cl_sock;

extern char	*sys_errlist[];
extern int	sys_nerr;
extern int	errno;

#define	perrord(level, info)	if (errno<sys_nerr) \
				    errord(level, "%s : %s\n", \
						  info, sys_errlist[errno]);

static void	will_end M_DEC_PROTO((void));
static char	*convert_nbr M_DEC_PROTO((char *nbr));
static char	*format_nbr M_DEC_PROTO((char *nbr));
static char	*read_def M_DEC_PROTO((FILE *f, int *token));
static int	wait_for M_DEC_PROTO((char *ptn, int timeout, int sk, int modem, int quiet));
static int	wait_for_dup M_DEC_PROTO((char *ptn1, char *ptn2, int timeout, int sk, int modem));
static int	parse_dev M_DEC_PROTO((FILE *dev_file, int modem, int cl_sock, char *number, int wait_time, int quiet));
static int	init_modem_line M_DEC_PROTO((int fd));

int		vxx_connecte_cl M_DEC_PROTO((int slot));
int		vxx_ask_svc M_DEC_PROTO((int slot, int choix));
void		vxx_update_files M_DEC_PROTO((void));
int		vxx_close M_DEC_PROTO((int slot, int why));
int		vxx_open M_DEC_PROTO((int slot));
int		vxx_check_auth M_DEC_PROTO((int slot, struct in_addr *remhost, char *name, char *nbr_base));
t_in_out	*vxx_init M_DEC_PROTO((void));
t_service	*vxx_lst_svc M_DEC_PROTO((void));

t_in_out	vxx_in_out = {
	VXX_COM,
	vxx_update_files,
	vxx_check_auth,
	vxx_open,
	vxx_connecte_cl,
	vxx_close,
	vxx_lst_svc,
	vxx_ask_svc,
	0,
	"",
	};

extern int	sock;

typedef struct s_name_cmd_tbl {
	char	name[8];
	unsigned long	cmd;
	unsigned long	msk;
	char		minus_accept;
	} t_name_cmd_tbl;

static t_name_cmd_tbl	i_cmd[] = {
	"ignbrk",	IGNBRK,		IGNBRK,		1,
	"brkint",	BRKINT,		BRKINT,		1,
	"ignpar",	IGNPAR,		IGNPAR,		1,
	"parmrk",	PARMRK,		PARMRK,		1,
	"inpck",	INPCK,		INPCK,		1,
	"istrip",	ISTRIP,		ISTRIP,		1,
	"inlcr",	INLCR,		INLCR,		1,
	"igncr",	IGNCR,		IGNCR,		1,
	"icrnl",	ICRNL,		ICRNL,		1,
	"iuclc",	IUCLC,		IUCLC,		1,
	"ixon",		IXON,		IXON,		1,
	"ixany",	IXANY,		IXANY,		1,
	"decctlq",	IXANY,		IXANY,		1,
	"ixoff",	IXOFF,		IXOFF,		1,
	"tandem",	IXOFF,		IXOFF,		1,
#ifdef IMAXBEL
	"imaxbel",	IMAXBEL,	IMAXBEL,	1,
#endif
	};

static t_name_cmd_tbl	o_cmd[] = {
	"opost",	OPOST,		OPOST,		1,
	"olcuc",	OLCUC,		OLCUC,		1,
	"onlcr",	ONLCR,		ONLCR,		1,
	"onocr",	ONOCR,		ONOCR,		1,
	"onlret",	ONLRET,		ONLRET,		1,
	"ofill",	OFILL,		OFILL,		1,
	"ofdel",	OFDEL,		OFDEL,		1,
	"cr0",		CR0,		CRDLY,		0,
	"cr1",		CR1,		CRDLY,		0,
	"cr2",		CR2,		CRDLY,		0,
	"cr3",		CR3,		CRDLY,		0,
	"nl0",		NL0,		NLDLY,		0,
	"nl1",		NL1,		NLDLY,		0,
	"tab0",		TAB0,		TABDLY,		0,
	"tab1",		TAB1,		TABDLY,		0,
	"tab2",		TAB2,		TABDLY,		0,
#ifdef XTABS
	"tab3",		XTABS,		TABDLY,		0,
#else
#ifdef TAB3
	"tab3",		TAB3,		TABDLY,		0,
#endif
#endif
	"bs0",		BS0,		BSDLY,		0,
	"bs1",		BS1,		BSDLY,		0,
	"vt0",		VT0,		VTDLY,		0,
	"vt1",		VT1,		VTDLY,		0,
	"ff0",		FF0,		FFDLY,		0,
	"ff1",		FF1,		FFDLY,		0,
	};

static t_name_cmd_tbl	l_cmd[] = {
	"isig",		ISIG,		ISIG,		1,
	"icanon",	ICANON,		ICANON,		1,
	"cbreak",	ICANON,		ICANON,		1,
	"xcase",	XCASE,		XCASE,		1,
	"echo",		ECHO,		ECHO,		1,
	"echoe",	ECHOE,		ECHOE,		1,
	"crterase",	ECHOE,		ECHOE,		1,
	"echok",	ECHOK,		ECHOK,		1,
	"lfkc",		ECHOK,		ECHOK,		1,
	"echonl",	ECHONL,		ECHONL,		1,
	"noflsh",	NOFLSH,		NOFLSH,		1,
#ifdef ECHOCTL
	"echoctl",	ECHOCTL,	ECHOCTL,	1,
	"ctlecho",	ECHOCTL,	ECHOCTL,	1,
#endif
#ifdef ECHOPTR
	"echoprt",	ECHOPRT,	ECHOPRT,	1,
	"prterase",	ECHOPRT,	ECHOPRT,	1,
#endif
#ifdef ECHOKE
	"echoke",	ECHOKE,		ECHOKE,		1,
	"crtkill",	ECHOKE,		ECHOKE,		1,
#endif

#if defined  FLUSHO
	"flusho",	FLUSHO,		FLUSHO,		0,
#endif
	};


static t_name_cmd_tbl	c_cmd[] = {
	"parenb",	PARENB,		PARENB,		1,
	"parodd",	PARODD,		PARODD,		1,
	"hupcl",	HUPCL,		HUPCL,		1,
	"hup",		HUPCL,		HUPCL,		1,
	"cstopb",	CSTOPB,		CSTOPB,		1,
	"cread",	CREAD,		CREAD,		1,
	"clocal",	CLOCAL,		CLOCAL,		1,
#ifdef CRTSCTS
	"crtscts",	CRTSCTS,	CRTSCTS,	1,
#endif
	"cs5",		CS5,		CSIZE,		0,
	"cs6",		CS6,		CSIZE,		0,
	"cs7",		CS7,		CSIZE,		0,
	"cs8",		CS8,		CSIZE,		0,
	"75",		B75,		CBAUD|CIBAUD,	0,
	"300",		B300,		CBAUD|CIBAUD,	0,
	"1200",		B1200,		CBAUD|CIBAUD,	0,
	"2400",		B2400,		CBAUD|CIBAUD,	0,
	"4800",		B4800,		CBAUD|CIBAUD,	0,
	"9600",		B9600,		CBAUD|CIBAUD,	0,
	"19200",	B19200,		CBAUD|CIBAUD,	0,
#ifdef IBSHIFT
	"i75",		B75<<IBSHIFT,	CIBAUD,		0,
	"i1200",	B1200<<IBSHIFT,	CIBAUD,		0,
#endif
	};

/******************************************************************************/

#ifdef M_USE_PROTOS
t_in_out *vxx_init  (void)
#else
t_in_out	*vxx_init()
#endif
{
strcpy(extern_number, EXTERN_NUMBER);
strcpy(regional_number, REGIONAL_NUMBER);
strcpy(inter_region_number, INTER_REGION_NUMBER);
strcpy(international_number, INTERNATIONAL_NUMBER);

service_root.first=NULL;
service_root.info[1]=0;
service_lst=NULL;
nbr_service=0;
modem_in_use=0;

(void)vxx_update_files();

return(&vxx_in_out);
}

#ifdef M_USE_PROTOS
int vxx_check_auth  (int slot, struct in_addr *remhost, char *name, char *nbr_base)
#else
int	vxx_check_auth(slot, remhost, name, nbr_base)
int	slot;
struct in_addr	*remhost;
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
char	pattern[90];
char	pattern2[92];
char	line[256];
int	duree, i;
int	fin;
int	line_no;
int	found;
char	*nbr;
struct in_addr	addr;

if (!(nbr=format_nbr(nbr_base))) return(-3);

strncpy(fils[slot].info.vxx_info.number, nbr, NUMBER_LEN);
fils[slot].info.vxx_info.modem_fd=(-1);
fils[slot].info.vxx_info.dev_file=NULL;
fils[slot].choix=NULL;
fils[slot].pid=0;

if (!remhost || !name) return(0);

if (!(auth_file=fopen(auth_file_name, "r"))) {
    fprintf(stderr,"can't open authority file %s\n",auth_file_name);
    exit(-1);
    }

h=time(NULL);
LOGINFO((log_file,"%24.24s %8.8s@%s ask %20s ",ctime(&h), name,
			   addrtostr(remhost), nbr));

for (line_no=0, found=0; fgets(line, 256, auth_file)!=NULL; line_no++)
    if (!strcmp(line, "VXX_START_OF_AUTH\n")) {
	found=1;
	break;
	}

if (!found) {
    fprintf(stderr, "Can't find start of VXX Authorization in %s\n", auth_file_name);
    LOGINFO((log_file,"Can't find start of VXX Authorization in %s\n", auth_file_name));
    LOGFLUSH;
    fclose(auth_file);
    return(-2);
    }

fin=0;
for (line_no=0; fgets(line, 256, auth_file)!=NULL && !fin; line_no++) {
    if (*line=='#' || *line=='\n' || *line=='\t' || *line==' ') continue;
    line[strlen(line)-1]='\0';	/* remove queuing \n */
    if (!strcmp(line,"VXX_END_OF_AUTH")) break;

    if ((i=sscanf(line, "%c%s %s %s %d\n",	/* could have 4 or 5 args */
		     &flag, host, group, pattern, &duree))<4) {
	fprintf(stderr,
		"Uncomplete line '%s' at line no %d, only %d parm readed\n",
		line, line_no, i);
	continue;
	}
    else if (i==4)	/* if no 'duree' arg then no time limit */
	duree=0;

    if (*host=='@') {	/* netgroup @net_group */
#ifdef HAVE_INNETGR
	if (!innetgr(&(host[1]), addrtostr(remhost), NULL, NULL))
	    continue;
#endif
	}
    else {	/* hostname */
	if(strncmp("default", host, MAXHOSTNAMELEN)) {	/* default */
	    if (strtoaddr(host, &addr)) {
		perror("miniteld: strtoaddr(hostlist)");
		continue;
		}
	    if (bcmp((char *)remhost,
		     (char *)&addr,
		     sizeof(addr))) /* effectif hostname */
		continue;
	    }

	}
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
    pattern2[0]='^';
    pattern2[1]='\0';
    strcat(pattern2, pattern);
    strcat(pattern2,"$");
    if ((pc=(char *)mreg_comp(pattern2))) {
	fprintf(stderr, "Error on pattern \"%s\" line %d : %s\n",
			pattern2, line_no, pc);
	continue;
	}

    if (mreg_exp(nbr)) {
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
int vxx_open  (int slot)
#else
int	vxx_open(slot)
int	slot;
#endif
{
FILE	*dev_file;
char	line[512];
char	device[80];
int	modem;
int	line_no;
int	found;
char	lock_file[256];
int	res;

if ((dev_file=fopen(device_file_name, "r"))==NULL) {
    fprintf(stderr,"Error while opening device file %s\n", device_file_name);
    return(OPEN_E_CONF);
    }

/* search for begining of vxx infos */
for (found=0, line_no=1; fgets(line, 512, dev_file)!=NULL; line_no++)
    if (!strcmp("VXX_START\n", line)) {
	found=1;
	break;
	}

if (!found) {
    fprintf(stderr,"Can't find in device file %s begining of vxx config\n",
		device_file_name);
    fclose(dev_file);
    return(OPEN_E_CONF);
    }

/* shearch for free line with any possibilities */
for (found=0; fgets(line, 512, dev_file); line_no++) {
					/* while something to read */
    char	*p;
    int		check_lock;

    /* comment  or multiline command ? */
    if (*line=='#' || *line=='\n' || *line=='\t' || *line==' ') continue;

    /* End ? */
    if (!strcmp("VXX_END\n", line)) break;

    if (sscanf(line, "%s	", device)!=1) continue;

    /* search begining of name of device for lock filename */
    if (!(p=strrchr(device, '/'))) p=device; else p++;

    sprintf(lock_file,"%s%s",LOCK_NAME, p);
    errord(2,"client %d test lock >%s<\n", slot, lock_file);
    check_lock=0;
    do {	/* test if old lock file  (lock file contain uid of process) */
	if ((res=open(lock_file, O_RDWR|O_CREAT|O_EXCL, 0644))<0) {
	    FILE	*d_lf;
	    int		uid;

		/*test if lock file*/
	    if (errno!=EEXIST) {	/* other error than already exist */
		perror("test lock ");
		continue;
		}
	    if (!(d_lf=fopen(lock_file, "r"))) {	/* open it ?? */
		perror("verify lock ");
		continue;
		}
	    if (fscanf(d_lf, "%d", &uid)==1) {		/* read uid ? */
		if (kill(uid, 0)<0)		/* check process */
		    if (errno==ESRCH)			/* exist ? */
			check_lock=1;			/*doesn't exist */
		}
	    else check_lock=1;	/* corrupted lock file, no uid readable */
	    fclose(d_lf);
	    if (!check_lock) continue;

	    errord(2,"client %d rm corrupted lock >%s<\n", slot, lock_file);
	    if (unlink(lock_file)<0) {
		perror("remove corrupted lock file");
		check_lock=0;
		}
	    }
	else check_lock=(-1);	/*succeed */
	} while (check_lock>0);
    if (check_lock>=0) continue;	/* fail to get lock and ... */

    {	/* tmp write pid of father, later taht wil be override by child id */
	char	pid_s[10];
	sprintf(pid_s,"%.6d",getpid());
	write(res, pid_s, strlen(pid_s));
    }
    close(res);
    found=1;			/* got lock */
    errord(2,"client %d test ligne >%s<\n",slot,device);
    if ((modem=open(device, O_RDWR))<0) {	/* test if openable */
	perror("open device :");
	unlink(lock_file);	/* Remove lock because can't open device*/
	continue;
	}
    fseek(dev_file, (long)-strlen(line), 1);	/* go back begining of line */
    found=2;			/* ... and got device */
    break;
    }


switch (found) {
case 0:
	fclose(dev_file);
	if (modem_in_use) return (OPEN_WAIT);	/* local use, wait for free */
	else return(OPEN_INUSE);		/* use outside, can't wait */
	break;
case 1: {
	static char msg[]="xxmodem line";

	fclose(dev_file);
	msg[0]=M_HS;
	msg[1]=strlen(&msg[2]);
	(void)tell_cl(slot, msg, (int)(msg[1]+2));
	return(OPEN_E_HS);
	}
	break;
case 2:
	if (!(fils[slot].info.vxx_info.lock_file
	      =(char *)malloc(strlen(lock_file)+1))) {
	    perror("malloc for lock_file_name");
	    fclose(dev_file);
	    close(modem);
	    return(OPEN_E_HS);
	    }
	fils[slot].info.vxx_info.dev_file=dev_file;
	fils[slot].info.vxx_info.modem_fd=modem;
	modem_in_use++;
	strcpy(fils[slot].info.vxx_info.lock_file, lock_file);
	break;
	}
return(OPEN_FREE);	
}


#ifdef M_USE_PROTOS
int init_modem_line  (int fd)
#else
static int	init_modem_line(fd)
int	fd;

#endif
{
struct termios	b;
int	line_status;

if (tcgetattr(fd, &b)) {
	errord(3,"Cannot get configuration of modem line\n");
	return (-1);
	}
b.c_iflag=ISTRIP;
b.c_oflag=0;
b.c_cflag=B1200|CS7|CREAD|PARENB|HUPCL;
b.c_lflag=0;
b.c_cc[VMIN]=1;
b.c_cc[VTIME]=0;

if (tcsetattr(fd, TCSANOW,  &b)) {
	perror("Can not configure modem line");
	return (-1);
	}

#ifdef TIOCSSOFTCAR
line_status=0;			/* say harware line control */
if (ioctl(fd, TIOCSSOFTCAR, &line_status)) {
	perror("Can not clear ttysoftcar");
	return (-1);
	}
#endif

return 0;
}

#ifdef M_USE_PROTOS
int vxx_close  (int slot, int why)
#else
int	vxx_close(slot, why)
int	slot, why;
#endif
{
int	modem;
FILE	*dev_file;
char	line[512];
int	c;

dev_file=fils[slot].info.vxx_info.dev_file;
modem=fils[slot].info.vxx_info.modem_fd;
if (dev_file && (modem>=0)) {
    fgets(line, 512, dev_file);		/*skeep line of init because in father*/
					/*we separate before read it */
    c=fgetc(dev_file);
    if (c!=EOF && (c==' ' || c=='\t')) { /* only if begin with space or tab */
	parse_dev(dev_file, modem, (-1), NULL, 10, 1);
	}

    }
if (dev_file)
    fclose(dev_file);

modem_in_use--;

cl_sock=fils[slot].fd;
if (modem_in_use<0) {
	fprintf(stderr,"more closed modem line than open !?!?\n");
	modem_in_use=0;
	}

if (modem>=0)
    close(modem);

if (fils[slot].info.vxx_info.lock_file) {
    unlink(fils[slot].info.vxx_info.lock_file);
    free(fils[slot].info.vxx_info.lock_file);
    }

close(fils[slot].fd);
fils[slot].info.vxx_info.lock_file=NULL;
fils[slot].info.vxx_info.modem_fd=(-1);
fils[slot].info.vxx_info.dev_file=NULL;
return(0);
}

#ifdef M_USE_PROTOS
void vxx_update_files  (void)
#else
void	vxx_update_files()
#endif
{
FILE	*auth_file;
t_vxx_svc_lst	*ptr, *last;
t_service_elm	*elm, *lelm;
int	line_no, found;
char	line[256];
char	str[256];

for (ptr=service_lst; ptr; ptr=ptr->next)
    free(ptr);
service_lst=NULL;
for (elm=service_root.first; elm; elm=elm->next)
    free(elm);
service_root.first=NULL;
service_root.info[1]=0;
service_root.info[0]=VXX_NAME;
nbr_service=0;
strncpy(service_root.nom,"Service V23", 48);

vxx_in_out.available=0;
*vxx_in_out.see_also='\0';

if (!(auth_file=fopen(auth_file_name, "r"))) {
    fprintf(stderr,"can't open authority file %s\n", auth_file_name);
    exit(-1);
    }

for (line_no=0, found=0; fgets(line, 256, auth_file)!=NULL; line_no++) {
    if (*line=='#' || *line=='\n' || *line=='\t' || *line==' ') continue;
    if (!strncmp(line, "VXX_AVAILABLE", 13)) {
	found|=1;
	if (sscanf(line, "VXX_AVAILABLE %[^\n]", str)!=1)
	    fprintf(stderr, "Miss argument of VXX available in %s\n",
			    auth_file_name);
	else {
	    char *p=str;

	    while (*p && !vxx_in_out.available) {
		struct in_addr	addr;
		char	*txt;

		if (!*(txt=next_txt(&p))) break;
		if (strtoaddr(txt, &addr)) {
		    perror("miniteld v23: strtoaddr error");
		    fprintf(stderr, "miniteld v23: can't convert %s\n", txt);
		    continue;
		    }
		if (!bcmp((char *)&local_host_addr, (char *)&addr,sizeof(addr)))
		    vxx_in_out.available=1;
		}
	    }
	continue;
	}
    if (!strncmp(line, "VXX_SEE_ALSO", 12)) {
	char	hostlst[256];

	found|=2;
	if (sscanf(line, "VXX_SEE_ALSO %256[^\n]", hostlst)>0) {
	    (void)lst_to_nbrs(hostlst, vxx_in_out.see_also);
	    }
	else {
	    *vxx_in_out.see_also='\0';
	    /*
	    fprintf(stderr, "Error of  VXX see also in %s\n",
			    auth_file_name);
	    */
	    }
	continue;
	}
    if (found==3) break;
    }
if (!(1 & found))
    fprintf(stderr, "Can't find VXX available in %s\n", auth_file_name);
if (!(2 & found))
    fprintf(stderr, "Can't find VXX also in %s\n", auth_file_name);

LOGFLUSH;

if (!vxx_in_out.available) {
    fclose(auth_file);
    return;
    }

(void)rewind(auth_file);

    /* search begining of services */
for (line_no=1; fgets(line, 256, auth_file)!=NULL; line_no++)
    if (!strcmp("VXX_START_OF_SERVICE\n", line)) break;

if (!strcmp("VXX_START_OF_SERVICE\n", line)) {		/* begining of info */
    for (; fgets(line, 256, auth_file)!=NULL; line_no++) {
	if (*line=='#' || *line=='\n' || *line=='\t' ||*line==' ') continue;
	if (!strcmp("VXX_END_OF_SERVICE\n", line)) break;

	if ((ptr=(t_vxx_svc_lst *)malloc(sizeof(t_vxx_svc_lst)))==NULL) {
		perror("Can't malloc for service entry");
		break;
		}
	/* limits are hard coded but must be like in modem.h */
	*(ptr->code)='\0';
	*(ptr->du_mp)='\0';
	if (sscanf(line, "%22s %ld %31[^,\n],%13[^\n]", ptr->number,
			 &ptr->duree, ptr->code, ptr->du_mp)<2) {
	    free(ptr);
	    continue;
	    }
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
	sprintf(elm->nom, "%13s %s", ptr->number, ptr->code);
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
    fprintf(stderr, "miniteld: No V23 services start point found\n");
    LOGINFO((log_file, "miniteld: No VXX services start point found\n"));
    }
(void)long2char(time(NULL), service_root.key);

LOGFLUSH;
fclose(auth_file);
}

#ifdef M_USE_PROTOS
t_service *vxx_lst_svc  (void)
#else
t_service	*vxx_lst_svc()
#endif
{
return(&service_root);
}

#ifdef M_USE_PROTOS
int vxx_ask_svc  (int slot, int choix)
#else
int	vxx_ask_svc(slot, choix )
int	slot, choix;
#endif
{
long	h;
int	i;
char	*nbr;
t_vxx_svc_lst	*ptr;

fils[slot].info.vxx_info.modem_fd=(-1);
fils[slot].info.vxx_info.dev_file=NULL;
fils[slot].pid=0;

for (ptr=service_lst,i=1; ptr && i<choix; ptr=ptr->next,i++);
if (!ptr) {
errord(0, "inconsistance de chainage des service VXX %d/%d elements\n",
	  i, nbr_service);
    return(-3);
    }

if (!(nbr=format_nbr(ptr->number))) return(-3);

strncpy(fils[slot].info.vxx_info.number, nbr, NUMBER_LEN);
fils[slot].choix=(char *)ptr;

h=time(NULL);
LOGINFO((log_file, "%24.24s %8.8s@%s service %s code %s\n",
		  ctime(&h), fils[slot].name, fils[slot].host,
		  fils[slot].info.vxx_info.number, ptr->code));
LOGFLUSH;

return(ptr->duree);
}


#ifdef M_USE_PROTOS
int vxx_connecte_cl  (int slot)
#else
int	vxx_connecte_cl(slot)
int	slot;
#endif
{
char	buf[NUMBER_LEN+6];
int	pid, lock_fd;
long	h;
FILE	*dev_file;
char	line[512];
char	pid_s[6+1];
t_vxx_client_info	*info;
int	modem;
int	i;

info=&fils[slot].info.vxx_info;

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

(void)siginstall(SIGPIPE, exit);

/* write child pid in lock file */
if ((lock_fd=open(info->lock_file, O_WRONLY))<0) {
	perror("Can't open lock_file to write pid");
	exit(1);
	}
sprintf(pid_s,"%.6d",getpid());
write(lock_fd, pid_s, strlen(pid_s));
close(lock_fd);		/* close lock */

modem=info->modem_fd;

setsid();		/* detach from father control */

#ifdef TIOCSCTTY
i=0;
if (ioctl(modem, TIOCSCTTY, &i)<0) {	/* attach to fd */
    perror("ioctl(tty, TIOCNOTTY, 0)");
    exit(1);
    }
#else
  {
      char	dev[128];
      int	control;

      if (fscanf(info->dev_file, "%s ", dev)!=1) {
	  fprintf(stderr, "miniteld v23: Can't reread device name\n");
	  exit(1);
	  }
      if ((control=open(dev, O_RDWR))<0) {
	  perror("miniteld v23: Can't open controling terminal");
	  exit(1);
	  }
      if (close(control))
	  perror("miniteld v23: Close when got controling terminal");
  }
#endif

LOGFLUSH;
LOGCLOSE;
 {
fd_set	rfds, efds;
struct timeval	tv;
int	j;
int	width;
char	*ptn1;
char	*number;
char	translate[80], c;

(void)siginstall(SIGHUP, exit);
(void)siginstall(SIGTERM, exit);
(void)siginstall(SIGINT, exit);

for (i=0; i<QUEUE_SIZE; i++)
    if (fils[i].status!=S_FREE && i!=slot)
	close(fils[i].fd);
close(sock);

cl_sock=fils[slot].fd;

if (init_modem_line(modem)) {
    exit(1);
    }

dev_file=info->dev_file;
#ifdef TIOCSCTTY
if ((h=fscanf(dev_file, "%*s	%s ", translate))!=1)
#else
/* if TIOCSCTTY not defined device name already open to get controling term */
if ((h=fscanf(dev_file, "%s ", translate))!=1)
#endif
    {
    fprintf(stderr, "Missing translate string in device_file %ld\n",h);
    exit(4);
    }
errord(4, "Translate >%s<\n", translate);
for (ptn1=translate; *ptn1; ptn1++) {
    switch(c= *ptn1++) {
    case '"': break;
    case '=':
	if (*ptn1!='-' && *ptn1!='!') *wait_ton_char= *ptn1;
	else *wait_ton_char='\0';
	errord(4, "WaiT IAN is >%c<\n", *wait_ton_char);
	break;
    case '-':
	if (*ptn1!='=' && *ptn1!='!') *pause_char= *ptn1;
	else *pause_char='\0';
	errord(4, "Pause is >%c<\n", *pause_char);
	break;
    case '!':
	if (*ptn1!='=' && *ptn1!='-') *long_break= *ptn1;
	else *long_break='\0';
	errord(4, "Long break is >%c<\n", *long_break);
	break;
    default:
	fprintf(stderr, "Unknow char '%c' to translate to '%c'\n", c, *ptn1);
	}
    }

h=ftell(dev_file);
do {
static char	*field[]= {
    extern_number, regional_number, inter_region_number, international_number};
char	*p;

fgets(line, 512, dev_file);	/* read end of dev/init line */
fgets(line, 512, dev_file);	/* read close line */
if (*line!=' ' && *line!='\t') break;	/* no more define line for this dev */
fgets(line, 512, dev_file);	/* read info line */
if (*line!=' ' && *line!='\t') break;	/* no more define line for this dev */

for (ptn1=line; *ptn1==' '||*ptn1=='\t'; ptn1++); /*skip leading tab or space*/
for (i=0; i<4; i++)				/* for each field */
    for (p=field[i]; (*p= *ptn1); ptn1++,p++)	/*  copy value */
	if (*p==';' || *p=='\n') {
	    *p='\0';
#ifdef CLEAN_COMPILE
	    *ptn1++;
#endif
	    break;
	    }
} while (0);
/*
fprintf(stderr,"/%s/%s/%s/%s/\n", extern_number, regional_number, inter_region_number, international_number);
*/
fseek(dev_file, h, 0);	/* set to be used by close_ */

number=convert_nbr(info->number);

if (parse_dev(dev_file, modem, cl_sock, number, 90, 0)) {
    buf[0]=M_CONNECT_FAIL;
    (void)tell_fd(cl_sock, buf, 1);
    exit(1);
    }

/*m_usleep(80000L);*/ 	/* delay 80 ms avant SEP 0x53 (specif STUPAV )	*/
			/* but my modem has a long self delay 		*/

if (fils[slot].padX3) {		/* Code en mode PAD X3 */
    if (write(modem, "\023#5\r", 4)!= 4) {	/* OK connected */
	perror("Can't write OK");
	exit(1);
	}
    errord(3, "Cnx PAD_X3 sent\n");
    }
else {
    if (write(modem, "\023S", 2)!= 2) {		/* OK connected */
	perror("Can't write OK");
	exit(1);
	}
    errord(3, "Cnx Videotex sent\n");
    }

errord(2,"Modem initialisation done\n");
fclose(dev_file);

/*m_usleep(60000L);*/	/* delay 60 ms */

buf[0]=M_CONNECT;
buf[1]=VXX_COM;
errord(2,"say connected on vxx com\n");
if (tell_fd(cl_sock, buf, 2)!=2)
    exit (0);

errord(2,"got data line\n");
    
tv.tv_sec=60*5;
tv.tv_usec=0;



time_to_leave=0;
if (fils[slot].duree>0) {
    if (fils[slot].duree>TIME_TO_LEAVE) {
	(void)siginstall(SIGALRM, will_end);
	alarm(fils[slot].duree-TIME_TO_LEAVE);
	time_to_leave=1;
	}
    else {
	if (fils[slot].duree>(TIME_TO_LEAVE/4)) {
	    (void)siginstall(SIGALRM, will_end);
	    alarm(fils[slot].duree-(TIME_TO_LEAVE/4));
	    time_to_leave=2;
	    }
	else {
	    (void)siginstall(SIGALRM, exit);
	    alarm(fils[slot].duree);
	    }
	}
    }


if (fils[slot].choix) {
t_vxx_svc_lst	*choix;
int retry;
static char info[]="\037@A \022h\r-> Connexion automatique en cours\n";
static char n_t[]="\037@A \022h\r-> Nouvelle tentative\n";

choix=(t_vxx_svc_lst *)fils[slot].choix;

for (retry=0; retry<2; retry++, write(modem, "\023E", 2)) {	/* send CANCEL*/
    int		ian, res;
    /* \001 run has wild card */
    /* number begin by,  IAN,            OK,                     Error,     */
    static	char	*IAN_from_pad[] = {	/* 13*4 strings == 13 entry */
	"3612",		"\033  0",	"\033!\001\0010",	"\033\"0",
	"3613",		"\033 !0",	"\033!\001\0010",	"\033\"0",
	"3614",		"\033 \"0",	"\033!\001\0010",	"\033\"0",
	"3615",		"\033 #0",	"\033!\001\0010",	"\033\"0",
	"3616",		"\033 $0",	"\033!\001\0010",	"\033\"0",
	"3617",		"\033 %0",	"\033!\001\0010",	"\033\"0",
	"3618",		"\033 &0",	"\033!\001\0010",	"\033\"0",
	"3619",		"\033 '0",	"\033!\001\0010",	"\033\"0",
	"3621",		"service:\021",	"tablie",		"LIB",
	"36",		"\033 ",	"\033!\001\0010",	"\033\"0",
	"11",		"",		"",			"",
	"4",		"",		"",			"",
	"",		"",		"",			"",
	};

    write(cl_sock, info, strlen(info));

    for (ian=0; ian<(4*13); ian+=4)
	if (!strncmp(IAN_from_pad[ian], choix->number,
					strlen(IAN_from_pad[ian])))
	    break;
    if (ian>=(4*13)) ian=4*12;

    errord(2,"slot automatique %d : %s\n", ian/4, IAN_from_pad[ian]);

    if (!*(IAN_from_pad[ian+1])) {	/* no service IAN, just a number */
	fils[slot].choix=NULL;		/* then we make with no detect of end */
	choix=NULL;			/* has a manual connection */
	break;
	}

    if (wait_for_dup(ptn1=IAN_from_pad[ian+1], "", 60, cl_sock, modem)<0) {
	perror("Error while waiting IAN");
	(void)write(cl_sock, "Pas de IAN\n\r", 12);
	exit(1);
	}

    if (!(*choix->code)) break; /* no service code */

    if (write(modem, choix->code, strlen(choix->code))!= strlen(choix->code))
	exit(1);

    if (*choix->du_mp) {
	if (*choix->du_mp!='*')
	    if (write(modem, "\023H", 2)!= 2) {	/* SUITE */
		perror("Can't write SUITE");
		exit(1);
		}
	if (write(modem, choix->du_mp, strlen(choix->du_mp))
		 != strlen(choix->du_mp)) {
	    perror("can't write password");
	    exit(1);
	    }
	}
    if (write(modem, "\023A", 2)!= 2) {	/* ENVOI */
	perror("can't write ENVOI ");
	exit(1);
	}

    write(cl_sock, info, strlen(info));

    if ((res=wait_for_dup(IAN_from_pad[ian+2], IAN_from_pad[ian+3],
					       30,
					       cl_sock, modem))<0) {
	perror("Error while waiting confirmation");
	(void)write(cl_sock, "Pas de resultat\n\r", 12);
	exit(1);
	}
    if (res==1) break;	/* got it */
    if (retry>=1) {	/* impossible */
	static char info[]="\037@A \022h\r-> L'acces automatique a echoue\n";
	(void)write(cl_sock, info, strlen(info));
	errord(2,"L'acces automatique a echoue\n");
	exit(1);
	}
    (void)write(cl_sock, n_t, strlen(n_t));
    sleep(2);
    }
    }

if (cl_sock>modem) width=cl_sock+1;
else width=modem+1;

if (!fils[slot].choix) {
    errord(4, "Appel manuel\n");
    while (1) {
	FD_ZERO(&rfds);
	FD_ZERO(&efds);

	FD_SET(modem, &efds);
	FD_SET(modem, &rfds);
	FD_SET(cl_sock, &rfds);
	FD_SET(cl_sock, &efds);

	while (select(width, &rfds, NULL, &efds, &tv)<=0) {
	    if (errno==EINTR) {
		FD_ZERO(&rfds);
		FD_ZERO(&efds);

		FD_SET(modem, &efds);
		FD_SET(modem, &rfds);
		FD_SET(cl_sock, &rfds);
		FD_SET(cl_sock, &efds);
		continue;
		}
	    perror("error on select");
	    FD_ZERO(&rfds);
	    FD_SET(modem, &rfds);
	    if (select(width, &rfds, NULL, NULL, NULL)<=0)
		perror("error on select for modem ");
	    exit(1);
	    }
	if (FD_ISSET(modem, &rfds)) {
	    if (read(modem, buf, 1)<=0) break;
	    if (write(cl_sock, buf, 1)<=0)
		break; else errord(8,"<%02X",*buf);
	    }
	if (FD_ISSET(cl_sock, &rfds))
	    if (write(modem, buf, read(cl_sock, buf, 1))<=0)
		break; else errord(8,">%02X",*buf);
	if (FD_ISSET(modem, &efds)) {
	    errord(1,"Exception on modem\n");
	    break;
	    }
	if (FD_ISSET(cl_sock, &efds)) {
	    errord(1,"Exception on cl_sock\n");
	    break;
	    }
	}
    }
else {				/* follow comm. to detect IAN */
    int	i1;
    char	c;

    i1=0;
    errord(4, "Appel du service %d\n", fils[slot].choix);
    while (1) {
      FD_ZERO(&rfds);
      FD_ZERO(&efds);

      FD_SET(modem, &efds);
      FD_SET(modem, &rfds);
      FD_SET(cl_sock, &rfds);

      while (select(width, &rfds, NULL, &efds, &tv)<=0) {
	  if (errno==EINTR) {
	      FD_ZERO(&rfds);
	      FD_ZERO(&efds);

	      FD_SET(modem, &efds);
	      FD_SET(modem, &rfds);
	      continue;
	      }
	  perror("error on select");
	  FD_ZERO(&rfds);
	  FD_SET(modem, &rfds);
	  if (select(width, &rfds, NULL, NULL, NULL)<=0)
	      perror("error on select for modem ");
	  exit(1);
	  }
      if (FD_ISSET(modem, &rfds)) {
	  if (FD_ISSET(modem, &rfds)) {
	      if ((j=read(modem, buf, 1))<=0) break;
	      if (write(cl_sock, buf, 1)<=0)
		  break; else errord(8,"<%02X",*buf);
	      }
	  for(i=0; i<j; i++) {
	      c=buf[i];
	      if (c==ptn1[i1] || ptn1[i1]=='\01') {
		  if (!ptn1[++i1]) {
		      errord(4,"got end\n");
		      exit (0);
		      }
		  }
	      else
		  i1=0;
	      }
	  }
      if (FD_ISSET(cl_sock, &rfds))
	  if (write(modem, buf, read(cl_sock, buf, NUMBER_LEN))<=0)
	      break;
      if (FD_ISSET(modem, &efds)) {
	  errord(1,"Execption on modem\n");
	  break;
	  }
      }
  }
errord(3,"Normal end of child\n");
exit (0);
 }
return(0);
}


#ifdef M_USE_PROTOS
int wait_for_dup  (char *ptn1, char *ptn2, int timeout, int sk, int modem)
#else
static int	wait_for_dup(ptn1, ptn2, timeout, sk, modem)
char	*ptn1, *ptn2;
int	timeout;
int	sk, modem;
#endif
{
char	c;
int	i1,i2, f1, f2;
struct timeval	tv;
fd_set	rfds;
int	width;
int	res;
char	buf[16];

errord(4,"wait for >%s<", ptn1);
errord(4," or wait for >%s<", ptn2);
errord(4," while %d max\n", timeout);
if (!*ptn1) return(1);

tv.tv_sec=timeout;
tv.tv_usec=0;
i1=i2=0;
f1=strlen(ptn1);
f2=strlen(ptn2);
width=modem;
if (sk>=0) {
    if (sk>width)
	width=sk;
    }
width++;
while (1) {
    FD_ZERO(&rfds);
    if (sk>=0)
	FD_SET(sk, &rfds);
    FD_SET(modem, &rfds);
    while ((res=select(width, &rfds, NULL, NULL, &tv))<0) {
	if (errno==EINTR) {
	    FD_ZERO(&rfds);
	    FD_SET(modem, &rfds);
	    if (sk>=0)
		FD_SET(sk, &rfds);
	    continue;
	    }
	perror("error on select");
	errord(2,"no got it\n");
	return (-1);
	}
    if (!res) {
	errord(2,"not got it, timeout\n");
	return(-1);
	}
    if (FD_ISSET(sk, &rfds)) {
	if (read(sk, buf, 16)<=0) {
	    errord(2,"client exit in select\n");
	    return(-1);
	    }
	continue;
	}
    if (read(modem, &c, 1)!=1)
	return (-1);
    errord(5,"%c",c);
    write(sk, &c, 1);
    if (c==ptn1[i1] || ptn1[i1]=='\01') {
	if ((++i1)==f1) {
	    errord(4,"got 1\n");
	    return (1);
	    }
	}
    else
	i1=0;
    if (*ptn2) {
	if (c==ptn2[i2] || ptn2[i2]=='\01') {
	    if ((++i2)==f2) {
		errord(4,"got 2\n");
		return (2);
		}
	    }
	else
	    i2=0;
	}
    }
}

#ifdef M_USE_PROTOS
int wait_for  (char *ptn, int timeout, int sk, int modem, int quiet)
#else
static int	wait_for(ptn, timeout, sk, modem, quiet)
char	*ptn;
int	timeout;
int	sk, modem;
int	quiet;
#endif
{
char	c;
int	i,f;
struct timeval	tv;
fd_set	rfds;
int	width;
int	res;

errord(4,"wait for >%s<\n", ptn);
if (!*ptn) return(0);

tv.tv_sec=timeout;
tv.tv_usec=0;
i=0;
f=strlen(ptn);
width=modem+1;
if (sk>=0) {
    if (sk>width)
	width=sk+1;
    }
width++;

while (1) {
    FD_ZERO(&rfds);
    if (sk>=0)
	FD_SET(sk, &rfds);
    FD_SET(modem, &rfds);
    while ((res=select(width, &rfds, NULL, NULL, &tv))<0) {
	if (errno==EINTR) {
	    FD_ZERO(&rfds);
	    FD_SET(modem, &rfds);
	    if (sk>=0)
		FD_SET(sk, &rfds);
	    continue;
	    }
	if (!quiet)
		perror("error on select");
	errord(2,"no got it\n");
	return (-1);
	}
    if (!res) {
	errord(2,"not got it, timeout\n");
	return(-1);
	}
    if (FD_ISSET(sk, &rfds)) {
	errord(2,"client exit in wait_for\n");
	return(-1);
	}
    if (read(modem, &c, 1)!=1) {
	errord(2,"Modem close in wait_for\n");
	return (-1);
	}
    errord(5,"%c",c);
    if (c==ptn[i]) {
	if ((++i)==f) {
	    errord(4,"got it\n");
	    return (0);
	    }
	}
    else
	i=0;
    }
}

#ifdef M_USE_PROTOS
char *read_def  (FILE *f, int *token)
#else
static char	*read_def(f, token)
FILE	*f;
int	*token;
#endif
{
static unsigned char	buf[256];
int	i;
int	c, c2;
int	cr;

cr=1;
i=0;
*buf='\0';
*token=0;
while ((c=getc(f))!=EOF) { 
    if (c==(int)'\t') continue;
    if (c==(int)'\\') {				/* special cmd */
	if ((c2=getc(f))==EOF) break;
	switch((char)c2) { 
	case 'p': *token=PAUSE_M; break;
	case 'd': *token=DELAY_M; break;
	case 'c': cr=0;; break;
	case 'T': *token=PHONE_LOCAL; break;
	case 'D': *token=PHONE_DIRECT; break;
	case 'K': *token=BREAK_ON_LINE; break;
	case 'E': *token=WAIT_ECHO; break;
	case 'e': *token=NO_WAIT_ECHO; break;
	case 'n': buf[i++]=(unsigned char)'\n'; break;
	case 'r': buf[i++]=(unsigned char)'\r'; break;
	case '0':
	case '1':
	case '2':
	case '3':
	case '4':
	case '5':
	case '6':
	case '7':
	case '8':
	case '9': {
		int v;
		v=(c2-'0')*64+(getc(f)-'0')*8+(getc(f)-'0');
		buf[i++]=(unsigned char)v;
		}
		break;
	default: buf[i++]=(unsigned char)c2; break;
	    }
	if (*token) break;
	}
    else if (c==(int)'~') {		/* a line status off test/clear */
	if ((c2=getc(f))==EOF) break;
	switch((char)c2) { 
	case '8': *token=CLEAR_DTR; break;
	case '5': *token=CLEAR_RTS; break;
	case '7': *token=WAIT_DSR_0; break;
	case '6': *token=WAIT_CTS_0; break;
	default: buf[i++]=(unsigned char)c2; break;
	    }
	if (*token) break;
	}
    else if (c==(int)'^') {		/* a line status on test/set */
	if ((c2=getc(f))==EOF) break;
	switch((char)c2) { 
	case '8': *token=SET_DTR; break;
	case '5': *token=SET_RTS; break;
	case '7': *token=WAIT_DSR_1; break;
	case '6': *token=WAIT_CTS_1; break;
	default: buf[i++]=(unsigned char)c2; break;
	    }
	if (*token) break;
	}
    else if (c=='"') {			/* a quoted string */
	while ((c2=fgetc(f))!=EOF)
	    if (c2!=(int)'"')
		buf[i++]=(unsigned char)c2;
	    else break;
	}
    else if (c=='\n') {			/* end of line */
	if (cr) buf[i++]='\r';
	*token=END_LINE;
	break;
	}
    else if (c==' ') {			/* separator */
	while ((c2=fgetc(f))!=EOF)
	    if (c2!=(int)' ') {
		ungetc(c2, f);
		break;
		}
	if (cr) buf[i++]='\r';
	*token=SEPAR;
	break;
	}
    else buf[i++]=(unsigned char)c;
    }
if (feof(f)) return (NULL);
buf[i++]='\0';
return((char *)buf);
}

#ifdef M_USE_PROTOS
char *format_nbr  (char *nbr)
#else
static char	*format_nbr(nbr)
char	*nbr;
#endif
{
int	flag_p, have_flag_p;
int	flag_ext;
int	flag_internat, have_flag_internat;
int	i, pi, pb;
static char	buf[NUMBER_LEN];

have_flag_p=flag_p=have_flag_internat=flag_internat=0;
flag_ext=1;
pi=pb=0;

for (i=0; nbr[i]; i++)
    switch (nbr[i]) {
    case '(':
	if (have_flag_p) return(NULL);
	have_flag_p=flag_p=1;
	buf[pb++]=nbr[i];
	break;
    case ')':
	if (!flag_p) return(NULL);
	flag_p=0;
	if (pb==1) buf[pb++]='-';	/* if () then add dash to have (-) */
	buf[pb++]=nbr[i];
	break;
    case '-':
	if (flag_p) {
	    if (pi) return(NULL);
	    pi++;
	    buf[pb++]=nbr[i];
	    }
	else if (i==0) 
	    buf[pb++]=nbr[i];
	else {
	    buf[pb++]=nbr[i];
	    }
	break;
    case '+':
	if (have_flag_internat) return(NULL);
	have_flag_internat=flag_internat=1;
	pb=0;
	buf[pb++]=nbr[i];
	break;
    case ',':
	buf[pb++]=nbr[i];
	break;
    case '!':
	buf[pb++]=nbr[i];
	break;
    case 'C':
    case 'A':
    case 'F':
    case 'V':
    case 'X':
	break;
    case '*':
    case '#':
    case '0':
    case '1':
    case '2':
    case '3':
    case '4':
    case '5':
    case '6':
    case '7':
    case '8':
    case '9':
	if (flag_p) pi++;
	buf[pb++]=nbr[i];
	break;
    default:
	break;
    }
buf[pb]='\0';

if (flag_p) return(NULL);

return (buf);
}

#ifdef M_USE_PROTOS
char *convert_nbr  (char *nbr)
#else
static char	*convert_nbr(nbr)
char	*nbr;
#endif
{
int	flag_p;
int	flag_ext;
int	flag_internat;
int	i, j, pi, pb;
static char	inter[10];
static char	retour[NUMBER_LEN], buf[NUMBER_LEN];

flag_p=flag_internat=0;
flag_ext=1;
pi=pb=0;
for (i=0; nbr[i]; i++)
    switch (nbr[i]) {
    case '(':
	flag_p=1;
	break;
    case ')':
	flag_p=0;
	break;
    case '-':
	if (flag_p) {
	    inter[pi++]=nbr[i];
	    }
	else if (i==0) 
	    flag_ext=0;
	else {
	    buf[pb++]= *pause_char;
	    }
	break;
    case ',':
	buf[pb++]= *wait_ton_char;
	break;
    case '!':
	buf[pb++]= *long_break;
	break;
    case '+':
	flag_internat=1;
	pb=0;
	break;
    case 'C':
    case 'A':
    case 'F':
    case 'V':
    case 'X':
	break;
    case '*':
    case '#':
    case '0':
    case '1':
    case '2':
    case '3':
    case '4':
    case '5':
    case '6':
    case '7':
    case '8':
    case '9':
	if (flag_p) {
	    inter[pi++]=nbr[i];
	    }
	else
	    buf[pb++]=nbr[i];
	break;
    default:
	break;
    }
buf[pb]='\0';
inter[pi]='\0';

j=0;
if (flag_ext) {	/* the external number */
    char c;
    errord(4, "extern number >%s<\n", extern_number);
    for(i=0; (c=extern_number[i]); i++)
	retour[j++]=c;
    }

if (flag_internat) {	/* the international number */
    char c;
    errord(4, "internationalnumber >%s<\n", international_number);
    for(i=0; (c=international_number[i]); i++)
	retour[j++]=c;
    }
else if (pi) {		/* the province number */
    if (strcmp(regional_number, inter)) {	/* not same region */
	char c;
	for(i=0; (c=inter_region_number[i]); i++)	/* inter-region */
	    retour[j++]=c;
	for(i=0; (c=inter[i]) && (inter[i]!='-'); i++)	/* plus prefix */
	    retour[j++]=c;
	}
    }

/* the main part of number */

for (i=0; buf[i]; i++)
	retour[j++]=buf[i];
retour[j]='\0';
errord(4, "Number >%s< became >%s<\n",nbr ,retour);
return (retour);
}


#ifdef M_USE_PROTOS
void will_end  (void)
#else
static void	will_end()
#endif
{
unsigned char    buf[3];
buf[0]=M_WILL_END;

if (time_to_leave==1) {
    time_to_leave=2;
    alarm((TIME_TO_LEAVE*3)/4);
    (void)siginstall(SIGALRM, will_end);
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

#ifdef TIOCMGET
#define WAIT_SET if (wait_for(str, wait_time, cl_sock, modem, quiet)) { \
		return(-1); \
		} \
	    errord(4, "WAIT_%s_SET\n",(token==WAIT_DSR_1)?"DSR":"CTS"); \
	    if (ioctl(modem, TIOCMGET, &line_status)) { \
		if (!quiet) \
			perror("Can not get line status"); \
		return(-1); \
		} \
	    while(!(line_status & line_msk)) { \
		m_usleep(100000); \
		if (++count>(10*wait_time)) {	/* wait_time sec */ \
		    fprintf(stderr, "Can't wait %s set for ever\n", \
				    (token==WAIT_DSR_1)?"DSR":"CTS"); \
		    return(-1); \
		    } \
		if (ioctl(modem, TIOCMGET, &line_status)) { \
		    if (!quiet) \
			perror("Can not get line status"); \
		    return(-1); \
		    } \
		} 

#define	WAIT_CLEAR \
	    if (wait_for(str, wait_time, cl_sock, modem, quiet)) { \
		return(-1); \
		} \
	    errord(4, "WAIT_%s_CLEAR\n",(token==WAIT_DSR_0)?"DSR":"CTS"); \
	    if (ioctl(modem, TIOCMGET, &line_status)) { \
		if (!quiet) \
			perror("Can not get line status"); \
		return(-1); \
		} \
	    while(line_status & line_msk) {	/* wait_time sec */ \
		m_usleep(100000); \
		if (++count>(10*wait_time)) { \
		    fprintf(stderr, "Can't wait %s clear for ever\n", \
				    (token==WAIT_DSR_0)?"DSR":"CTS"); \
		    return(-1); \
		    } \
		if (ioctl(modem, TIOCMGET, &line_status)) { \
		    if (!quiet) \
			perror("Can not get line status"); \
		    return(-1); \
		    } \
		} 
#else
#define WAIT_SET \
	    if (wait_for(str, wait_time, cl_sock, modem, quiet)) { \
		return(-1); \
		} \
	    errord(4, "WAIT_%s_SET\n",(token==WAIT_DSR_1)?"DSR":"CTS"); \
	    errord(0,"kernel doesn't support to get serial control lines status");

#define WAIT_CLEAR \
	    if (wait_for(str, wait_time, cl_sock, modem, quiet)) { \
		return(-1); \
		} \
	    errord(4, "WAIT_%s_CLEAR\n",(token==WAIT_DSR_0)?"DSR":"CTS"); \
	    errord(0,"kernel doesn't support to get serial control lines status");
#endif

#ifdef M_USE_PROTOS
int parse_dev  (FILE *dev_file, int modem, int cl_sock, char *number, int wait_time, int quiet)
#else
static int	parse_dev(dev_file, modem, cl_sock, number, wait_time, quiet)
FILE	*dev_file;
int	cl_sock, modem;
char	*number;
int	wait_time;
int	quiet;
#endif
{
int	flag, token;
char	*str;
int	wait_echo=0;
flag=0;
while (flag<2) {
    int	line_status, line_msk, count;

    flag=0;
    while ((flag<1) && (str=read_def(dev_file, &token))!=NULL) { /* listen */
	line_msk=0; count=0;
	switch(token) {
#ifdef TIOCM_DSR
	case WAIT_DSR_1: line_msk=TIOCM_DSR; WAIT_SET break;
	case WAIT_DSR_0: line_msk=TIOCM_DSR; WAIT_CLEAR break;
#else
	case WAIT_DSR_0:
	case WAIT_DSR_1:
	    errord(0,"kernel doesn't known DSR lines");
	    break;
#endif
#ifdef TIOCM_CTS
	case WAIT_CTS_1: line_msk=TIOCM_CTS; WAIT_SET break;
	case WAIT_CTS_0: line_msk=TIOCM_CTS; WAIT_CLEAR break;
#else
	case WAIT_CTS_0:
	case WAIT_CTS_1:
	    errord(0,"kernel doesn't known CTS lines");
	    break;
#endif
	case END_LINE:
	    flag=1;
	case SEPAR:
	    flag++;
	case SET_DTR:	/* no action */
	case CLEAR_DTR:
	case SET_RTS:
	case CLEAR_RTS:
	case WAIT_ECHO:
	case NO_WAIT_ECHO:
	case BREAK_ON_LINE:
	case PHONE_LOCAL:
	case PHONE_DIRECT:
	case DELAY_M:
	case PAUSE_M:
	    if (wait_for(str, wait_time, cl_sock, modem, quiet)) {
		return(-1);
		}
	    break;
	    }
	}
    if (flag>=2 || !str) break;
    flag=0;
    errord(4,"Send : >");
    while ((flag<1) && (str=read_def(dev_file, &token))!=NULL) { /* action */
	switch(token) {
	case END_LINE:
	    flag=1;
	case SEPAR:
	    flag++;
	case WAIT_ECHO:
	case NO_WAIT_ECHO:
	case SET_DTR:
	case CLEAR_DTR:
	case SET_RTS:
	case CLEAR_RTS:
	case WAIT_DSR_1:
	case WAIT_DSR_0:
	case WAIT_CTS_1:
	case WAIT_CTS_0:
	case BREAK_ON_LINE:
	case DELAY_M:
	case PAUSE_M:
	case PHONE_LOCAL:	/* same for moment */
	case PHONE_DIRECT:	/* same for moment */
	    errord(4, str);
	    if (!bcmp("STTY=", str, 5)) {	/* stty commands */
		int	s_tbl_e=sizeof(t_name_cmd_tbl);
		int	minus;
		struct termios etat;
		char	*p, *next_p;
		int	i;
		int	flag;

		errord(4,"STTY cmds %s\n", &str[5]);
		if (tcgetattr(modem, &etat)) {
		    if (!quiet)
			perrord(1,"Can't get modem stat for STTY cmd");
		    return(-1);
		    }
		for (p=&str[5], flag=minus=0; *p; p=next_p, flag=minus=0) {
		    if (*p=='-') {	/* test if unset cmd */
			errord(4,"Minus...");
			minus=1;
			if (!*++p) {
			    fprintf(stderr,
				    "Error in dev_file: '-' ending string %s\n",
				    str);
			    return(-1);
			    }
			}
		    if ((next_p=strchr(p,',')))	/* search end of word */
			*next_p++='\0';
		    else			/* force end of str */
			next_p="";
		    errord(4,"Parse %s\n", p);
		    for (i=0; i<(sizeof(i_cmd)/s_tbl_e); i++)
			if (!strcmp(i_cmd[i].name, p)) {
			    if (minus && !i_cmd[i].minus_accept) {
				fprintf(stderr,
					"%s has no meaning with '-'\n", p);
				return(-1);
				}
			    errord(4, "Cmd %c%s\n", (minus?'-':' '), p);
			    etat.c_iflag &= ~i_cmd[i].msk;
			    if (!minus)  etat.c_iflag |= i_cmd[i].cmd;
			    flag=1; break;
			    }
		    if (flag) continue;
		    for (i=0; i<(sizeof(o_cmd)/s_tbl_e); i++)
			if (!strcmp(o_cmd[i].name, p)) {
			    if (minus && !o_cmd[i].minus_accept) {
				fprintf(stderr,
					"%s has no meaning with '-'\n", p);
				return(-1);
				}
			    errord(4, "Cmd %c%s\n", (minus?'-':' '), p);
			    etat.c_oflag &= ~o_cmd[i].msk;
			    if (!minus) etat.c_oflag |= o_cmd[i].cmd;
			    flag=1;break;
			    }
		    if (flag) continue;
		    for (i=0; i<(sizeof(l_cmd)/s_tbl_e); i++)
			if (!strcmp(l_cmd[i].name, p)) {
			    if (minus && !l_cmd[i].minus_accept) {
				fprintf(stderr,
					"%s has no meaning with '-'\n", p);
				return(-1);
				}
			    errord(4, "Cmd %c%s\n", (minus?'-':' '), p);
			    etat.c_lflag &= ~l_cmd[i].msk;
			    if (!minus) etat.c_lflag |= l_cmd[i].cmd;
			    flag=1;break;
			    }
		    if (flag) continue;
		    for (i=0; i<(sizeof(c_cmd)/s_tbl_e); i++)
			if (!strcmp(c_cmd[i].name, p)) {
			    if (minus && !c_cmd[i].minus_accept) {
				fprintf(stderr,
					"%s has no meaning with '-'\n", p);
				return(-1);
				}
			    errord(4, "Cmd %c%s\n", (minus?'-':' '), p);
			    etat.c_cflag &= ~c_cmd[i].msk;
			    if (!minus) etat.c_cflag |= c_cmd[i].cmd;
			    flag=1;break;
			    }
		    if (flag) continue;
		    fprintf(stderr, "Unknow STTY cmd %s\n", p);
		    return(-1);
		    }
		errord(4,"End of STTY cmd\n");
		if (tcsetattr(modem, TCSADRAIN, &etat)) {
		    if (!quiet)
			perrord(1,"Can't set modem stat for STTY cmd");
		    return(-1);
		    }
		}
	    else {
		if (wait_echo) {
		    char	*c;
		    static char	e[2]="\0";

		    for (c=str; *c; c++) {	/* for all char in string */
			if (write(modem, c, 1)!=1) {	/* send it */
			    if (!quiet)
				perrord(1, "Error while initialise modem");
			    return(-1);
			}
			*e=(*c);		/* echo to wait */
			if (wait_for(e, wait_time, cl_sock,
						modem, quiet)) { /* wait it */
			    return(-1);
			    }
			}
		    }
		else {
		    if (write(modem, str, strlen(str))!=strlen(str)) {
			if (!quiet)
				perrord(1, "Error while initialise modem");
			return(-1);
			}
		    }
		}
	    break;
	    }
	switch(token) {
	case SET_DTR:
#ifdef TIOCM_DTR
	    line_status=TIOCM_DTR;
	    errord(4,"'SET_DTR'");
	    if (ioctl(modem, TIOCMBIS, &line_status)) {	/* set it */
		if (!quiet)
			perrord(1, "Can not set line status");
		return(-1);
		}
#else
	    errord(0,"kernel doesn't support to set DTR line control");
#endif
	    break;
	case SET_RTS:
#ifdef TIOCM_RTS
	    line_status=TIOCM_RTS;
	    errord(4,"'SET_RTS'");
	    if (ioctl(modem, TIOCMBIS, &line_status)) {	/* set it */
		if (!quiet)
			perrord(1, "Can not set line status");
		return(-1);
		}
#else
	    errord(0,"kernel doesn't support to set RTS line control");
#endif
	    break;
	case CLEAR_DTR:
#ifdef TIOCM_DTR
	    line_status=TIOCM_DTR;
	    errord(4,"'CLEAR_DTR'");
	    if (ioctl(modem, TIOCMBIC, &line_status)) {	/* remove it */
		if (!quiet)
			perrord(1, "Can not clear line status");
		return(-1);
		}
#else
	    errord(0,"kernel doesn't support to clear DTR line control");
#endif
	    break;
	case CLEAR_RTS:
#ifdef TIOCM_RTS
	    line_status=TIOCM_RTS;
	    errord(4,"'CLEAR_RTS'");
	    if (ioctl(modem, TIOCMBIC, &line_status)) {	/* remove it */
		if (!quiet)
			perrord(1, "Can not clear line status");
		return(-1);
		}
#else
	    errord(0,"kernel doesn't support to clear RTS line control");
#endif
	    break;
	case BREAK_ON_LINE:
	    if (tcsendbreak(modem, 0)) {
		if (!quiet)
			perrord(1,"Can't send break");
		return(-1);
		}
	    break;
	case WAIT_ECHO:	wait_echo=1; break;
	case NO_WAIT_ECHO:	wait_echo=0; break;
	case DELAY_M: sleep(2); break;
	case PAUSE_M: m_usleep(300000); break;
	case PHONE_LOCAL:	/* same for moment */
	case PHONE_DIRECT:	/* same for moment */
	    if (!number) break;	/* if no number */
	    errord(4, number);
	    if (write(modem, number, strlen(number))!= strlen(number)) {
		if (!quiet)
			perrord(1, "Error while numbering");
		return(-1);
		}
	    break;
	    }
	}
    errord(4,"\n");
    if (!str) break;
    }

return(0);
}
