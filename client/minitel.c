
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

#include "define.h"

#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/types.h>
#include <signal.h>
#include <errno.h>
#include <ctype.h>
#include <sys/socket.h>
#ifdef HAVE_SYS_SOCKIO_H
#include <sys/sockio.h>
#endif

#include "minitel.h"
#include "mfcntl.h"
#include "signaux.h"

#ifdef _ANSI_C_
#include <stdarg.h>
#else
#include <varargs.h>
#endif
 

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

static unsigned char map_msk[NBR_MODULES]= {
	    ECRAN_MSK,
	    CLAVIER_MSK,
	    MODEM_MSK,
	    PRISE_MSK,
	    TELEPH_MSK};

static int	old_minitel_status;
static int	flag_modem;

#define	ETAT_NONE	(1<<6 | 1<<2)
#define ETAT_PT 	(1<<4)
#define ETAT_DP		(1<<3)
#define ETAT_VM		(1<<1)
#define ETAT_EC		(1<<0)
#define ETAT_ALL	(ETAT_NONE|ETAT_PT|ETAT_DP|ETAT_VM|ETAT_EC)
static unsigned char	terminal_status;

#define	TELEPH_NONE	(1<<6)
#define TELEPH_RPL	(1<<0)
#define TELEPH_CON	(1<<1)
#define TELEPH_MF	(1<<2)
#define TELEPH_DCL	(1<<3)
#define TELEPH_FMEM	(1<<4)
#define	TELEPH_ALL	(TELEPH_NONE|TELEPH_RPL|TELEPH_CON|TELEPH_MF|TELEPH_DCL| TELEPH_FMEM)
static unsigned char	teleph_status;

#define MODE_VIDEOTEX	0
#define MODE_MIXTE	1
#define	MODE_TELEINFO	2
static unsigned char	terminal_mode_status;

static int	esc_seq;
static unsigned char	sequence[10];
static int	to_read, readed;
static int	to_ignore;

static int	iden2;
static int	iden2_flag;

int	prot_out_fd;

static unsigned char	vitesse_status;
unsigned char	aiguillage[NBR_MODULES][2];	/* [*][0]:emis; [*][1]:recep */
unsigned char	aiguillage_L[NBR_MODULES][2]= { /* standard local */
AIGU_NONE_MSK|ECRAN_MSK,
			AIGU_NONE_MSK|MODEM_MSK|PRISE_MSK|ECRAN_MSK,
AIGU_NONE_MSK|MODEM_MSK|PRISE_MSK|CLAVIER_MSK,
			AIGU_NONE_MSK|CLAVIER_MSK,
AIGU_NONE_MSK|ECRAN_MSK|MODEM_MSK,
			AIGU_NONE_MSK|CLAVIER_MSK|MODEM_MSK,
AIGU_NONE_MSK|ECRAN_MSK|PRISE_MSK,
			AIGU_NONE_MSK|CLAVIER_MSK|PRISE_MSK,
AIGU_NONE_MSK|TELEPH_MSK,
			AIGU_NONE_MSK|TELEPH_MSK,
			};
unsigned char	aiguillage_C[NBR_MODULES][2]= { /* standard connecte */
AIGU_NONE_MSK|AIGU_NONE_MSK|ECRAN_MSK,
			AIGU_NONE_MSK|MODEM_MSK|ECRAN_MSK,
AIGU_NONE_MSK|MODEM_MSK|CLAVIER_MSK,
			AIGU_NONE_MSK|AIGU_NONE_MSK|CLAVIER_MSK,
AIGU_NONE_MSK|ECRAN_MSK|PRISE_MSK|MODEM_MSK|TELEPH_MSK,
			AIGU_NONE_MSK|CLAVIER_MSK|PRISE_MSK|MODEM_MSK,
AIGU_NONE_MSK|MODEM_MSK|PRISE_MSK,
			AIGU_NONE_MSK|MODEM_MSK|PRISE_MSK,
AIGU_NONE_MSK|TELEPH_MSK,
			AIGU_NONE_MSK|MODEM_MSK|TELEPH_MSK,
			};

unsigned char	acquittement;
unsigned char	clavier_status;
unsigned char	ecran_status;
unsigned char	modem_status;
int	duree_phonie;
char		last_numero[NUMBER_LEN];


t_numero	annuaire[TAILLE_ANNUAIRE];
static t_numero	saisie_numero;
static int		next_numero;
static int		phase_saisie;
static int		longueur_saisie;
static int		DLE, FF, US;

void		*slave_id;
static int		esc_phase;

static int		drcs_courant;
static int		telech_jeu_courant;
static unsigned char	drcs_bitmap[11];
static int		drcs_bit;
static int		to_let_pass;
char		tmp_a;

void drcs_abort M_DEC_PROTO((void));
void add_annuaire M_DEC_PROTO((t_numero numero));
void telecharge_numero M_DEC_PROTO((char c));
void vide_annuaire M_DEC_PROTO((void));
void status_teleph M_DEC_PROTO((int sts));


int		loop1200[2];

/*
 * udate internal stats of minitel folowing the status_minitel() result. If
 * minitel go from connected to unconnected or reverses, important updates
 * are mades. In any case status letters at the upper right corner of the
 * minitel screen are updates; flow controls also. If it come from unconnected
 * to connected it deiconify and raised.
 */


#ifdef M_USE_PROTOS
RETSIGTYPE stf  (void)
#else
RETSIGTYPE	stf()
#endif
{
int sts;

w_change_input();
/*error("Status modem\n");*/
flag_modem=1;
sts=status_minitel();
if (old_minitel_status!=sts) {
    if ((old_minitel_status >=ST_CONNECT) && (sts<ST_CONNECT)) {
	bcopy((char *)aiguillage_L, (char *)aiguillage,sizeof(aiguillage));
	acquittement=	NON_DIFF_MODEM_MSK|NON_DIFF_PRISE_MSK
			|ACQU_NONE_MSK|(acquittement & PADX3_MSK);
	curseur_mode(0);
	to_ignore=readed=esc_seq=0;
	terminal_status&=~(ETAT_DP|ETAT_VM|ETAT_EC);
	modem_status&=~(MODEM_FLUX|MODEM_AA);
	multi_status&=~(PCE);
	drcs_abort();
	reset_jpeg();
	telech_jeu_courant=0;
	drcs_courant=(-1);
	prot_out_fd=null_fd;
	w_update_control(UPD_CTL_ALL);
	w_status_line(NULL,"Fin de communication");
	}
    else if ((old_minitel_status <ST_CONNECT) && (sts>=ST_CONNECT)) {
	acquittement=	NON_DIFF_MODEM_MSK|NON_DIFF_PRISE_MSK
			|ACQU_NONE_MSK|(acquittement & PADX3_MSK);;
	bcopy( (char *)aiguillage_C, (char *)aiguillage,sizeof(aiguillage));
	reset_ecran();
	to_ignore=readed=esc_seq=0;
	terminal_status|=ETAT_DP;
	modem_status|=MODEM_AA;
	drcs_abort();
	reset_jpeg();
	telech_jeu_courant=0;
	drcs_courant=(-1);
	prot_out_fd=out_fd;
	w_update_control(UPD_CTL_ALL);
	w_status_line(NULL,"Communication etablie");
	w_deiconify_raised();
	}
    }

if (sts==ST_DIAL) {
    teleph_status|=TELEPH_RPL|TELEPH_DCL;
    }
else {
    teleph_status&=~(TELEPH_RPL|TELEPH_DCL);
    }

old_minitel_status=sts;
flag_modem=0;
/* error, we don't need asn cmd. We are always out of X lib */
#ifdef toto
  {
  unsigned char	ms[5];

  ms[0]=ASN_UPDATE_STATUS;
  ms[1]=(unsigned char)(sts | 0xC0);
  if (write(to_fd, ms, 2)!=2)
      fprintf(stderr,"Error on write ASN_UPDATE_STATUS");;
  }
#endif
w_minitel_status((int)(sts ));
}

#ifdef M_USE_PROTOS
int main  (int argc, char **argv)
#else
int	main(argc,argv)
int	argc;
char	**argv;
#endif
{
if ((null_fd=open("/dev/null",O_RDWR))<0) {
	perror("Can't open /dev/null");
	exit(-1);
	}

if (pipe(loop1200)<0) {
    perror("Pipe for loop1200:");
    exit(2);
    }

multi_status=0x40;	/* rien */

in_fd=(-1);
esc_seq=0;
esc_phase=0;
to_read=0;
readed=0;
flag_modem=0;
terminal_mode_status=MODE_VIDEOTEX;
teleinfo_pid=0;
slave_fd=(-1);
acquittement=NON_DIFF_MODEM_MSK|NON_DIFF_PRISE_MSK|ACQU_NONE_MSK;
*last_numero='\0';
drcs_courant=(-1);
telech_jeu_courant=0;
to_let_pass=0;
reset_jpeg();

(void)init_config();	/* To prepare for some use */
(void)load_config();	/* To have user defined config */
(void)init_ecran();
if(init_win(&argc,argv)<0) {
    fprintf(stderr, "Error while initialize display system\n");
    exit(6);
	}
(void)init_modem(&argc,argv);
(void)load_config();	/* To have user file value vs XtResouces  */

siginstall(SIGUSR1, stf); /* ASSERT  to be allways out of X(t,aw ...)  function */

reset_protocole();
(void)load_config();	/* some are override by reset_protocole */

insert_videotex(init_string);

stf();
w_update_zone(1,0,L_VIDEOTEX,H_VIDEOTEX);

dispatch_win();

return(0);
}

#ifdef M_USE_PROTOS
void reset_protocole  (void)
#else
void reset_protocole()
#endif
{
reset_jpeg();
duree_phonie=0;
to_ignore=0;
vitesse_status=0x64;	/* 1200-1200 bauds */
multi_status&=0x40|PCE;	/* rien */
old_minitel_status=(-1);
flag_modem=1;
if (status_minitel()>=ST_CONNECT) {
	bcopy( (char *)aiguillage_C, (char *)aiguillage,sizeof(aiguillage));
	terminal_status=ETAT_PT|ETAT_DP|ETAT_VM|ETAT_NONE;
	teleph_status=TELEPH_NONE;
	}
else	{
	bcopy( (char *)aiguillage_L, (char *)aiguillage,sizeof(aiguillage));
	terminal_status=ETAT_PT|ETAT_VM|ETAT_NONE;
	if (status_minitel()==ST_DIAL)
	    teleph_status=TELEPH_NONE|TELEPH_MF|TELEPH_DCL|TELEPH_RPL;
	else
	    teleph_status=TELEPH_NONE|TELEPH_MF;
	}
acquittement=NON_DIFF_MODEM_MSK|NON_DIFF_PRISE_MSK|ACQU_NONE_MSK
	     |(acquittement & PADX3_MSK);;
clavier_status=CLA_NONE;
w_update_control(UPD_CTL_ALL);
ecran_status=ECRAN_NONE|ECRAN_VEILLE;
phase_saisie=0;
longueur_saisie=0;
next_numero=0;
US=FF=DLE=0;
if (terminal_mode_status!=MODE_VIDEOTEX) {
    stop_teleinfo(teleinfo_pid);
    }
terminal_mode_status=MODE_VIDEOTEX;
teleinfo_pid=(0);
iden2=(-2);
iden2_flag=0;
modem_status=MODEM_NONE;
drcs_abort();
telech_jeu_courant=0;
drcs_courant=(-1);

insert_videotex(init_string);

}

#ifdef M_USE_PROTOS
void entete_tele  (int j)
#else
void	entete_tele(j)
int	j;
#endif
{
error("Telechargement %d par defaut\n",j);
telech_jeu_courant=j;
}

#ifdef M_USE_PROTOS
void debut_tele  (int c)
#else
void	debut_tele(c)
int	c;
#endif
{
int	i;

error("Telechargement %x '%c' engage\n",c,c);
drcs_courant=c;
drcs_bit=101;
for (i=0; i<10; i++)
    drcs_bitmap[i]=0;
to_let_pass=0;
US=0;
}

#ifdef M_USE_PROTOS
void drcs_abort  (void)
#else
void	drcs_abort()
#endif
{
if (drcs_courant<0) return;
if (drcs_courant<33 || drcs_courant>126 || drcs_bit>(10*8)) {
    drcs_courant=(-1);
    return;
    }

drcs_define(drcs_courant, telech_jeu_courant, drcs_bitmap, 0);
drcs_courant=(-1);
}

#ifdef M_USE_PROTOS
void loop_slave  (void)
#else
void	loop_slave()
#endif
{
int res;
char c;
if ((res=read(slave_fd,&c,1))<=0) {	/*try file*/
    if (res<0) { 	/* no car read */
	if (errno!=EWOULDBLOCK) {	/* error */
	    stop_teleinfo(0);
	    return;
	    }
			    /* EWOULDBLOCK */
	}
    else {	/* EOF */
	stop_teleinfo(0);
	return;
	}
    }
else {
	write_from(0x51, &c, 1);
	return;
    }
}

/* #define Return(X) return*/
#define Return(X) return(X)

#ifdef M_USE_PROTOS
int getinput  (void)
#else
int getinput()
#endif
{
unsigned  char c;
int	res;
fd_set	rfds;
fd_set	efds;
int	res_sel;
struct timeval	to;


to.tv_sec=0;
to.tv_usec=0;
while (1) {
    int	oob=0;
    FD_ZERO(&rfds);
    FD_ZERO(&efds);
    if (in_fd>=0) {
	FD_SET(in_fd, &rfds);
	FD_SET(in_fd, &efds);
	}
    if ((res_sel=select(32, &rfds, NULL, &efds, &to))<=0) {
	if (res_sel<0) {
	    perror("minitel.c select ");
	    Return (0);
	    }
	else {
	    Return (0);
	    }
	}
    res=(-1);
    if (ioctl(in_fd, SIOCATMARK, (char *)&oob))
	perror ("ioctl(in_fd, SIOCATMARK, (char *)&oob)");
    if (in_fd>=0){		/* is in_fd set */
	if (FD_ISSET(in_fd, &rfds)) {		/* is in_fd set */

	    if (oob) error("SIOCATMARK\n");
	    if ((res=read(in_fd, &c, 1))<=0) {	/* try extern */
		if (res<0) {			/* no car read */
		    if (errno!=EWOULDBLOCK) {	/* error */
			close_modem();
			Return(0);	
			}
		    FD_ZERO(&efds);
						/* EWOULDBLOCK */
		    }				
		else {		/* EOF */
		    close_modem();
		    Return(0);
		    }
		}
	    else {	/* car read */
		if (oob) {
		    error("int_modem() because SIOCATMARK\n");
		    int_modem(in_fd, &c, 1);
		    continue;
		    }
		if (player_mode=='R') {
		    posit_in_file++;
		    if (posit_in_file>total_file_length)
			total_file_length=posit_in_file;
		    write(save_file, &c, 1);
		    }
		FD_ZERO(&rfds);
		}
	    FD_ZERO(&efds);
	    }

	if (FD_ISSET(in_fd, &efds)) {		/* is in_fd set */
	    error( "OOB arrived on on Exceptions!\n");
	    if (oob) error("SIOCATMARK\n");
	    else continue;
	    if ((res=recv(in_fd, &c, 1, MSG_OOB))<=0) {	/* try extern */
		if (res<0) {			/* no car read */
		    perror("recv(in_fd, &c, 1, MSG_OOB)");
		    if (errno!=EWOULDBLOCK && errno!=EINVAL) {	/* error */
			close_modem();
			Return(0);	
			}
						/* EWOULDBLOCK */
		    }				
		else {		/* EOF */
		    close_modem();
		    Return(0);
		    }
		}
	    else {	/* car read */
		error("Read OOB data on in_fd -> int_modem()\n");
		int_modem(in_fd, &c, 1);
		continue;
		}
	    }	/* end OOB */

	}
    if (res<=0) Return(0);	/* no car read anywhere */
    Return(c);
    }
}

#ifdef M_USE_PROTOS

void getcar  (unsigned char c, int flag)
#else
void	getcar(c, flag)
unsigned  char c;
int	flag;		/* does getcar() must check if sequence is to leave
			 * MODE_TELEINFO ?
			 */
#endif
{
unsigned char	res;

res='\0';

if (cur_y!=0) {
    if (ext_jpeg(c)) return;
    }

do  {		/* do { } while(0) to permit exit from decoding block
		 * but stay in function (equivalent to goto no ? :-)
		 */

    if (c=='\0') break;
    /*fprintf(stderr,"[%X]", (int)c); fflush(stderr);*/
    if (terminal_mode_status==MODE_TELEINFO && flag) {
	switch (esc_phase) {
	case 0:
	    if (c=='\033') {
		esc_phase++;
		continue;
		}
	    esc_phase=0;
	    break;
	case 1:
	    if (c=='[') {
		esc_phase++;
		continue;
		}
	    esc_phase=0;
	    write(slave_fd, "\033",1);
	    break;
	case 2:
	    if (c=='?') {
		esc_phase++;
		continue;
		}
	    esc_phase=0;
	    write(slave_fd, "\033[",2);
	    break;
	case 3:
	    if (c==0x7B) {
		static char pro[6];

		esc_phase=0;
		pro[0]='\033';
		pro[1]='9';
		pro[2]=0x7F;
		protocol(pro, 3);
		continue;
		}
	    esc_phase=0;
	    write(slave_fd, "\033[?",2);
	    break;
	    }
	write(slave_fd, &c, 1);
	return;;
	}

	/*fprintf(stderr,"0x%02x,",(int)c); fflush(stderr);*/
	/* TODO: BUG car idram2 peut contenir des NUL */
	if (iden2>(-2)) {
	    if (c=='\001' && iden2==0) {	/* debut IDEN 2 : SOH */
		iden2=1;
		iden2_flag=1;
		}
	    else if (c=='\004') {	/* fin   IDEN 2 : EOT */
		if  (iden2_flag) {
		    idram2[iden2-1]='\0';
		    w_update_control(UPD_CTL_RAM2);
		    }
		iden2=(-2);
		iden2_flag=0;
		}
	    else if (iden2<1) {		/* IDEN 2 sans SOH */
		iden2=(-1);
		*idram2='\0';
		}
	    else {			/* IDEN 2 load */
		if (iden2_flag)
		    idram2[iden2-1]=c;
		iden2++;
		if (iden2>16) {		/* end IDEN 2 sans EOT */
		    if (iden2_flag) {
			idram2[iden2-1]='\0';
			w_update_control(UPD_CTL_RAM2);
			}
		    iden2=(-2);
		    iden2_flag=0;
		    }
		}
	    return;
	    }
    if (to_ignore>0) {
	to_ignore--;
	return;
	}
    if (drcs_courant>0) {
      if (to_let_pass) {
	to_let_pass--;
	}
      else if (US>0 && c!=0x1F /* US */);
      else {
	switch(c) {
	case 0x30:	/* B1 */
	    { int i;
	    if (drcs_bit<101) {
		drcs_define(drcs_courant, telech_jeu_courant, drcs_bitmap, 0);
		for (i=0; i<10; i++)
		    drcs_bitmap[i]=0;
		drcs_bit=0;
		drcs_courant++;
		}
	    else {
		drcs_bit=0;
		}
	    }
	    break;	/* US */
	case 0x1F:
	    US=1;
	    break;
	default: {
	    unsigned int	bits;
	    int	i;

	    if (drcs_bit>(10*8)) break;	/* out bitmap */;

	    bits=(c & 0x3f)<<2;

	    i=drcs_bit/8;
	    drcs_bitmap[i]|=(bits >> (drcs_bit % 8)) & 0xff;
	    bits=bits<<8;
	    drcs_bitmap[i+1]|=(bits >> (drcs_bit % 8)) & 0xff;
    
	    drcs_bit+=6;

	    if (drcs_bit>(10*8)) {
		drcs_define(drcs_courant, telech_jeu_courant, drcs_bitmap, 0);
		for (i=0; i<10; i++)
		    drcs_bitmap[i]=0;
		drcs_bit=101;
		drcs_courant++;
		}
	    }
	    break;
	    }
	return;
	}
      }

    switch(c) {
    case '\1':	/* SOH */
	phase_saisie=1;
	longueur_saisie=0;
	return;
	break;
    case '\4':	/* EOT */
	if (phase_saisie!=1) {	/* telechargement sans entete */
	    phase_saisie=0;
	    break;
	    /*
	    strcpy(saisie_numero.rang,"1");
	    longueur_saisie=0;
	    */
	    }
	else
	    saisie_numero.rang[longueur_saisie]='\0';
	phase_saisie=2;
	longueur_saisie=0;
	return;
	break;
    case '\2':	/* STX */
	if (phase_saisie!=2) {	/* telechargement sans entete */
	    strcpy(saisie_numero.rang,"1");
	    longueur_saisie=0;
	    }
	else
	    saisie_numero.description[longueur_saisie]='\0';
	phase_saisie=3;
	longueur_saisie=0;
	return;
	break;
    case '\3':	/* ETX */
	if (phase_saisie!=3) {	/* erreur de telechargement */
	    phase_saisie=0;
	    longueur_saisie=0;
	    return;
	    }
	else
	    saisie_numero.numero[longueur_saisie]='\0';
	phase_saisie=0;
	longueur_saisie=0;
	add_annuaire(saisie_numero);
	return;
	break;
    case '\20':	/* DLE */
	return;
	break;
    default:
	break;
	}
    DLE=0;


    if (c=='\20') {
	    DLE=1;
	    return;
	    }
    DLE=0;

    if (readed==9) {
	fprintf(stderr,"sequence[] buffer full; there is an error\n");
	readed=8;
	}
    sequence[readed++]=c;

    if (to_read) {
	to_read--;
	if (!to_read) {
	    switch (sequence[0]) {
	    case '\033':
		switch (sequence[1]) {
		case 0x25:
		    if (to_ignore<0 && sequence[2]==0x40)
			to_ignore=0;
		    break;
		case 0x2F:
		    if (to_ignore<0 && sequence[2]==0x3F)
			to_ignore=0;
		    break;
		case 0x35:
		case 0x36:
		case 0x37:
		    break;
		case 0x39:
		case 0x3A:
		case 0x3B:
		    protocol(sequence, readed);
		    break;
		default: {
		    int i;
		    for (i=0; i<readed; i++)
			error("(%x);", sequence[i]);
		    error("\n");
		    }
		}
		break;
	    default: {
		int i;
		for (i=0; i<readed; i++)
		    error("(%x),", sequence[i]);
		error("\n");
		}
	    }
	    esc_seq=0;
	    to_read=0;
	    readed=0;
	    }
	return;
	}

    if (esc_seq) {
	esc_seq=0;
	switch (c) {
	case 0x25:
	    if (to_ignore<0) {
		to_read=1;
		return;
		}
	    else {
		to_ignore=(-1);
		readed=0;
		}
	    break;
	case 0x2f:
	    if (to_ignore<0) {
		to_read=1;
		return;
		}
	    break;
	case 0x35:
	case 0x36:
	case 0x37:
	    to_read=1;
	    break;
	case 0x39:		/* PRO1 */
	    to_read=1;
	    break;
	case 0x3A:		/* PRO2 */
	    to_read=2;
	    break;
	case 0x3B:		/* PRO3 */
	    to_read=3;
	    readed=0;
	    break;
	case 0x61:		/* demande pos. curseur */
	    dem_pos();
	    to_read=0;
	    readed=0;
	    break;
	default:
	    to_read=0;
	    readed=0;
	    if (terminal_mode_status==MODE_MIXTE && US<2) {
		write(slave_fd, sequence, 2);
		}
	    else if (aiguillage[ECRAN][0] & ECRAN_MSK) {
		myylex(sequence, 2);
		return;
		}
	}
	return;
      }
    else {
	to_read=0;
	}

    if (drcs_courant>0 && US && US<8) {
	if (US==1) {	/* is Y */
	    tmp_a=c;
	    if (c=='@') US=2;	/* Y is line 0 then OK */
	    else if (c=='0') US=3;	/* perheaps */
	    else US=4;	/* no, Y is other line then end DRCS */
	    }
	else if (US==2)	
	    US=8;		/* is X and on line 0 then mode Videotex 00 */
	else if (US==3) {	
	    if (c=='0') US=8;	/* range 00 then mode Videotex 00 */
	    else US=9;
	    }
	else if (US==4)	/* is X  and not line 0*/
	    US=9;		/* then stay in mode insert */
	if (US==9)	/* abort drcs */
	    drcs_abort();
	if (US>=8) {	/* if mode videotex 00 send US Y X */
	    static char tmp[]="\037xx";

	    if (US>8) US=0;
	    readed=0;
	    to_read=0;
	    esc_seq=0;
	    tmp[1]=tmp_a;
	    tmp[2]=c;
	    myylex(tmp, 3);
	    return;
	    }
	readed=0;
	return;		/* else skip sequence */
	}
    if (terminal_mode_status==MODE_MIXTE && US && US<8) {
	if (US==1) {	/* is Y */
	    if (c=='@') US=2;	/* Y is line 0 then OK */
	    else US=4;	/* no, Y is other line */
	    }
	else if (US==4)	/* is X  and not line 0*/
	    US=0;		/* then stay in mode MIXTE */
	else if (US==2)	
	    US=8;		/* is X and on line 0 then modem Videotex */
	if (US==8) {	/* if mode videotex send US Y X */
	    static char us_seq[]="\037@XX";

	    readed=0;
	    to_read=0;
	    esc_seq=0;
	    us_seq[2]=c;
	    myylex(us_seq, 3);
	    return;
	    }
	readed=0;
	return;		/* else skip sequence */
	}

    switch (c) {
    case 0x05:	/* ENQ */
	esc_seq=0;
	to_read=0;
	readed=0;
	protocol(&c, 1);
	break;
    case '\033':
	esc_seq=1;
	to_read=0;
	break;
    default:
	esc_seq=0;
	to_read=0;
	readed=0;
	if (drcs_courant>0 && US==8) {
	    if (c=='\n') {
		US=0;
		}
	    if (c=='\014' || c=='\036') {
		US=0;
		drcs_courant=(-1);
		}
	    res=c;
	    continue;
	    }
	if (terminal_mode_status==MODE_MIXTE) {
	    if (US==8 && c=='\n') {
		cur_x=cur_y=1;
		US=0;
		return;
		}
	    if (c=='\037') {
		US=1;
		return;
		}
	    if (US!=8) {
		write(slave_fd, &c, 1);
		return;
		}
	    }
	if (to_ignore<0)
	    break;
	if (phase_saisie)
	    telecharge_numero(c);
	if (aiguillage[ECRAN][0] & ECRAN_MSK) {
	    if (c=='\014')
		if (FF)
		    return;
		else {
		    if (player_mode=='P' && stop_at_page) {
		       w_stop_file();
		       should_ff_at_play=1;
		       return;
		       }
		    FF=1;
		    res=(c);
		    continue;
		    }
	    FF=0;
	    res= (c);
	    continue;
	    }
	}
    }while(0);
if (res!='\0') myylex(&res, 1);

}

#ifdef M_USE_PROTOS
void telecharge_numero  (char c)
#else
void	telecharge_numero(c)
char	c;
#endif
{
if (phase_saisie) {
    if (phase_saisie==1) {
	if (longueur_saisie<(ANNUAIRE_RANG_SIZE-1) && isdigit(c)) {
	    saisie_numero.rang[longueur_saisie++]=c;
	    }
	}
    else if (phase_saisie==2) {
	if (longueur_saisie<(ANNUAIRE_DESCR_SIZE-1)) {
	    saisie_numero.description[longueur_saisie++]=c;
	    }
	}
    else if (phase_saisie==3) {
	if (longueur_saisie<(NUMBER_LEN-1) && (isdigit(c)
				   |c=='-'|c=='+'|c=='('|c==')'
				   |c=='C'|c=='#'|c=='*'|c=='!')) {
	    saisie_numero.numero[longueur_saisie++]=c;
	    }
	}
    }
}

#ifdef M_USE_PROTOS
void quitte  (int sts)
#else
void	quitte(sts)
int	sts;
#endif
{
stop_teleinfo(teleinfo_pid);
quitte_modem();
w_quitte(sts);
}

#ifdef M_USE_PROTOS
void insert_videotex  (unsigned char *s)
#else
void	insert_videotex(s)
unsigned char	*s;
#endif
{
while (*s) getcar(*s++, 0);
}

#ifdef M_USE_PROTOS
int	getnext  (void)
#else
int	getnext()
#endif
{
unsigned char	buftchar;
fd_set	rfds;
int	res_sel;
struct timeval	to;
int	res;

while (1) {
    to.tv_sec=0;
    to.tv_usec=0;
    FD_ZERO(&rfds);
    FD_SET(loop1200[0], &rfds);
    FD_SET(always_fd, &rfds);
    if (player_mode=='P' && replay_speed<='9') FD_SET(save_file, &rfds);
    if ((res_sel=select(32, &rfds, NULL, NULL, &to))<=0) {
	if (res_sel<0) {
	    perror("minitel.c select loop1200");
	    exit (1);
	    }
	else {
	    return (0);
	    }
	}
    if (FD_ISSET(always_fd, &rfds)) { /* is always_fd set */
	if ((res=read(always_fd, &buftchar, 1))<=0) {/* try intern fd first */
	    if (res<0) {		/* no car read ! */
		if (errno!=EWOULDBLOCK) {	/* error */
		    perror("Error on interne fd ");
		    exit(-1);
		    }
		    /* EWOULDBLOCK, doesn't matter */
		}
	    else {	/* EOF */
		fprintf(stderr,"always_fd end !!\n");
		exit(-1);
		}
	    }
	else {	/* car read */
	    if (buftchar & (unsigned char)0x80) {
		asynch_cmd(buftchar);
		continue;
		}
	    FD_ZERO(&rfds);
	    return (buftchar);
	    }
	}
    if (FD_ISSET(loop1200[0], &rfds)) { /* is loop1200[0] set */
	if ((res=read(loop1200[0], &buftchar, 1))<0) {
	    if (res<0) {
		perror("Read loop 1200");
		exit(-1);
		}
	    else {
		continue;
		}
	    }
	FD_ZERO(&rfds);
	return (buftchar);
	}
    if (smooth_in && connect_on==VXX_COM) {
	if ((res=getinput())>=0) {
	    return(res);
	    }
	}
    if (player_mode=='P' && replay_speed>='9') { /* is play mode and unlimited speed*/
	if (FD_ISSET(save_file, &rfds)) { /* is save_file set */
	    if ((res=read(save_file, &buftchar, 1))<=0) {	/*try file*/
		if (res<0) { 	/* no car read */
		    if (errno!=EWOULDBLOCK) {	/* error */
			w_stop_file();
			return(0);
			}
					/* EWOULDBLOCK */
		    }
		else {	/* EOF */
		    w_stop_file();
		    continue;
		    }
		}
	    else {
		FD_ZERO(&rfds);
		posit_in_file++;
		return (buftchar);
		}
	    }
	}
    return(0);
    }
#ifdef lint
return buftchar;
#endif
}

#ifdef M_USE_PROTOS
void stop_teleinfo  (int pid)
#else
void	stop_teleinfo(pid)
int	pid;
#endif
{
if (teleinfo_pid>1) {
    kill (teleinfo_pid, SIGKILL);
    sleep(0);
    sleep(0);
    sleep(0);
    }
teleinfo_pid=0;
}

#ifdef M_USE_PROTOS
void end_of_teleinfo  (int pid)
#else
void	end_of_teleinfo(pid)
int	pid;
#endif
{
teleinfo_pid=0;
if (slave_fd>=0) w_del_input(slave_id);
close(slave_fd);
slave_fd=(-1);
terminal_mode_status=MODE_VIDEOTEX;
}


/*********************** GESTION DU PROTOCOL *********************************/

#ifdef M_USE_PROTOS
void status_fonct  (int sts)
#else
void	status_fonct(sts)
int	sts;
#endif
{
unsigned char	buf[4];

buf[0]='\33';
buf[1]=':';
buf[2]=0x73;
buf[3]=multi_status;
write_prot(buf, 4, sts);
}

#ifdef M_USE_PROTOS
void status_vitesse  (int sts)
#else
void	status_vitesse(sts)
int	sts;
#endif
{
unsigned char	buf[4];

buf[0]='\33';
buf[1]=':';
buf[2]=0x75;
buf[3]=vitesse_status;
write_prot( buf, 4, sts);
}

#ifdef M_USE_PROTOS
void protocol  (unsigned char *seq, int len)
#else
void	protocol(seq, len)
unsigned char	*seq;
int		len;
#endif
{
if (*seq==0x05) {	/* ENQ RAM 1 */
    static unsigned char	idram_send[]="\001xxxxxxxxxxxxxxx\004";
    int	l;

    bcopy( (char *)idram1,  (char *)&idram_send[1], 15);
    l=strlen(idram_send);
    if (l<16) {
	idram_send[l]='\004';
	l++;
	}
    (void)write_prot( idram_send, l, TRUE);
    }
else {
switch(seq[1]) {
case 0x39:	/* PRO1 */
    /*fprintf(stderr,"PRO1,%0x02x\n",(int)seq[2]);*/
    switch (seq[2]) {
    case 0x50:		/* BIS */
	if (!*last_numero) {
	    show_info('4', "Il n'y a pas de numero en memoire"); break;
	    }
	if (status_minitel()>=ST_WAIT) (void)deconnexion();
/*	if (connection()<ST_IDENT) break;*/
	insert_videotex("\037@A \022h\r-> ");
	insert_videotex(last_numero);
	insert_videotex("\n");
	dial_modem(last_numero);
	break;
    case 0x53:		/* PLSD */
	break;
    case 0x54:		/* BASC1 */
	show_info(6, "Passage en mode phonie, fin de la connexion.");
	(void)deconnexion();	/* UPDATE  demande decroche et recrocher*/
	break;

    case 0x58:		/* CC */
	break;	/* Seul la prise ou le clavier peut le generer, pas si sur */
    case 0x57:		/* LL */
	(void)deconnexion();
	break;
    case 0x59:		/* EFF BUF */
	vide_annuaire();
	break;
    case 0x5A:		/* STATEL : STATUS TELEPHONE*/
	status_teleph(TRUE);
	break;
    case 0X60:		/* DBV ON */
    case 0X61:		/* DBV OFF */
	show_info('6', "PCE non disponible.");
	break;
    case 0x62:		/* BASC REPONDEUR */
	break;	/* TODO */
    case 0x63:		/* STOP STUTEL */
	{static unsigned char sep[]="\023\164";
	write_prot(sep, 2, FALSE);
	}
	break;	/* TODO */
    case 0x67:		/* DECONNEXION */
	(void)deconnexion();
	break;
    case 0x68:		/* CONNEXION */
	/* ne peut venir que de la prise !!! */
	break;
    case 0x6C:			/* RET1 */
	show_info(6, "Retournement du modem impossible.");
	break; /*ignore */
    case 0x6D:			/* RET2 */
	{ static unsigned char	buf[]="\023\121";
	write_prot(buf, 2, FALSE);
	show_info('6', "Retournement inverse du modem impossible.");
	}
	break;
    case 0x6E:			/* ACRET */
	break; /*ignore */
    case 0x6F:			/* OPPO */
	show_info(6, "Retournement pour l'opposabilite impossible.");
	break; /*ignore */
    case 0x70:		/* STATUS TERMINAL */
	status_terminal(TRUE);
	break;
    case 0x72:		/* status relatif different modules: STATUS FONCTION */
	status_fonct(TRUE);	/* STATUS FONCTIONNEMENT */
	break;
    case 0x74:		/* STATUS VITESSE ? */
	status_vitesse(TRUE);
	break;
    case 0x76:		/* STATUS PROTOCOLE ? */
	status_acquittement(TRUE);
	break;
    case 0x78:		/* IDEN1 */
	error("PRO1 IDEN1\n");
	break;	/* a ignoreer */
    case 0x79:		/* IDEN2 */
	iden2=0;
	iden2_flag=0;
	break;	/* a ignoreer */
    case 0x7A:		/* ENQ RAM 2*/
	{
	static unsigned char	idram_send[]="\001xxxxxxxxxxxxxxx\004";
	int	l;

	bcopy( (char *)idram2,  (char *)&idram_send[1], 15);
	l=strlen(idram_send);
	if (l<16) {
	    idram_send[l]='\004';
	    l++;
	    }
	(void)write_prot( idram_send, l, TRUE);
	}
	break;
    case 0x7B:		/* type minitel ? ENQ ROM */
	{
	static unsigned char	idrom_send[]="\001Bu0\004\r";

	error("ENQ ROM\n");
	bcopy( (char *)idrom,  (char *)&idrom_send[1], 3);
	if (acquittement & PADX3_MSK) {
	    idrom_send[2]+=(unsigned char)(0x40);
	    (void)write_prot( idrom_send, 6, TRUE);
	    error("Send idram %3s\n", &idrom_send[1]);
	    }
	else {
	    (void)write_prot( idrom_send, 5, TRUE);
	    error("Send idram %3s\n", &idrom_send[1]);
	    }
	}
	break;
    case 0x7F: {	/* RESET */
	static unsigned char	buf[]="\023\136";
	write_prot(buf, 2, TRUE);
	reset_protocole();
	reset_ecran();
	break;
	}
    default:
	error("PRO1,%X\n", seq[2]);
	}
    break;

case 0x3A:	/* PRO2 */
    /*fprintf(stderr,"PRO2,%0x02x,%0x02\n",(int)seq[2],(int)seq[3]);*/
    switch (seq[2]) {
    case 0x31:
	switch (seq[3]) {
	case 0x7D:	/* Teletel -> Teleinformatique (ANSI) TELEINFO */
	    { static unsigned char	buf[]="\33[?z";

	    error("Teletel -> Teleinformatique (ANSI) TELEINFO\n");
	    if (terminal_mode_status==MODE_TELEINFO) break;
	    if (terminal_mode_status==MODE_MIXTE)
	    	stop_teleinfo(teleinfo_pid);

	    write_prot(buf, 4, FALSE);
	    if ((teleinfo_pid=teleinfo())>1) {
		terminal_mode_status=MODE_TELEINFO;
		slave_id=w_set_input(slave_fd,loop_slave);
		}
	    else
		slave_fd=(-1);
	    }
	default:
	    break;
	    }
	break;
    case 0x32:
	switch (seq[3]) {
	case 0x7D:	/* Videotex -> Mixte MIXTE 1 */
	    { static unsigned char	buf[]="\023\160";

	    error("Videotex -> Mixte MIXTE 1\n");
	    if (terminal_mode_status==MODE_MIXTE) break;
	    if (terminal_mode_status==MODE_TELEINFO) break;

	    if (status_minitel()==ST_CONNECT)
		write_prot(buf, 2, FALSE);
	    multi_status|=COL80|ROLL|MAJMIN;
	    clavier_status|=CLA_ETEN;
	    cur_x=1;
	    cur_y=1;

	    if ((teleinfo_pid=mixte())>1) {
		terminal_mode_status=MODE_MIXTE;
		slave_id=w_set_input(slave_fd,loop_slave);
		}
	    else
		slave_fd=(-1);
	    w_update_control(UPD_CTL_CLAETD|UPD_CTL_CLAC0|UPD_CTL_MAJMIN);
	    }
	    break;
	case 0x7E:	/* Mixte -> Videotex MIXTE 2 */
	    { static unsigned char	buf[]="\023\161";

	    error("Videotex -> Mixte MIXTE 2\n");
	    write_prot(buf, 2, FALSE);
	    multi_status&=~(COL80|ROLL|MAJMIN);
	    clavier_status&=~(CLA_ETEN);
	    stop_teleinfo(teleinfo_pid);
	    w_update_control(UPD_CTL_CLAETD|UPD_CTL_CLAC0|UPD_CTL_MAJMIN);
	    }
	    break;
	default:
	    break;
	    }
	break;
    case 0x55:		/* BASC 2 */
	duree_phonie=seq[3]*2;
	show_info('6', "Passage en mode phonie pendant %d sec.\n\
Risque de perte de ligne", duree_phonie);
	break;
    case 0x56:		/* BASC 2 OPPO */
	duree_phonie=seq[3]*2;
	show_info(6, "Passage en mode phonie pendant %d sec.\n\
Risque de perte de ligne, retour en mode oppose impossible", duree_phonie);
	break;
    case 0x5B:		/* REPTEL */
	break; /* to ignore */
    case 0x62:		/* TO */
	status_aiguillage(seq[3], TRUE);
	break;
    case 0x64:		/* NON RETOUR ACQUITTEMENT / NON DIFFUSION*/
		/*	(1 si modem, 2 si prise)<<(2 si recep., 0 si emmet.)  */
		/*				     diffusion    acquittement*/
	acquittement|=( 1<<((seq[3]&0x07)-MODEM))<<((seq[3]&0x08)?2:0);
	status_acquittement(FALSE);
	break;
    case 0x65:		/* RETOUR ACQUITTEMENT / DIFFUSION */
		/*	(1 si modem, 2 si prise)<<(2 si recep., 0 si emmet.)  */
		/*				     diffusion    acquittement*/
	acquittement&=~(( 1<<((seq[3]&0x07)-MODEM))<<((seq[3]&0x08)?2:0));
	status_acquittement(FALSE);
	break;
    case 0x66: {	/* TRANSPARENCE */
	static unsigned char	buf[]="\023\127";
	to_ignore=seq[3];
	write_prot(buf, 2, FALSE);
	break;
    case 0x69:			/* START */
    case 0x6A: {		/* STOP */
	unsigned char	mask=0;

	switch (seq[3]) {
	case 0x43:
	    mask=ROLL;
	    break;
	case 0x44: /*mask=PCE; break;*/
	    mask= 0L;
	    show_info('6', "PCE non disponible.");
	    break;
	case 0X45: mask=MAJMIN; break;
	    }
	if (seq[2]==0x69)
	    multi_status|=mask; 
	else
	    multi_status&=~mask; 
	status_fonct(FALSE);
	w_update_control(UPD_CTL_MAJMIN);
	}
	break;
    case 0x6B:			/* PROG prise */
	vitesse_status=seq[3];
	status_vitesse(FALSE);
	break;
    case 0x6F:
	switch (seq[3]) {
	case 0x31:		/* OPPORE */
	    break;
	default:
	    break;
	    }
	status_terminal(FALSE);
	}
	break;
    case 0x71:			/* REP STATUS TERMINAL */
	break;	/* a ignore */
    case 0x72:			/* STATUS XXX */
	switch (seq[3]) {
	case 0x59:			/* STATUS CLAVIER */
	    status_clavier(TRUE);
	    break;
	case 0x5A:			/* STATUS MODEM */
	    status_modem(TRUE);
	    break;
	default:
	    fprintf(stderr,"Unknown STATUS ENQUIRE :0x%x\n", (int)seq[3]);
	    break;
	    }
	break;
    case 0x75:			/* REP STATUS VITESSE */
    case 0x77:			/* REP STATUS PROTOCOLE */
	break;	/* a ignore */
    case 0x7C:			/* COPIE */
	if (seq[3]==0x6A)
	    w_copie_ecran(0);	/* FR */
	else			
	    w_copie_ecran(1);	/* US */
	break;
    default:
	error("PRO2,%X,%X\n", seq[2],seq[3]);
	}
    break;
case 0x3B:	/* PRO3 */
    /*fprintf(stderr,"PRO3,%0x02x,%0x02,%0x02x\n",(int)seq[2],(int)seq[3],(int)seq[4]);*/
    switch(seq[2]) {
    case 0x51:		/* REP (REPertoire) */
	if (seq[3]<=0x3f && seq[3]>=0x30 && seq[4]<=0x3f && seq[4]>=0x30) {
	    fprintf(stderr, "Pas de repertoire (%d)\n",
			    (seq[3]&0xF)*10 + (seq[4]&0xF));
	    }
	break;
    case 0x52:		/* EC */
      if (((seq[3]<=0x3f && seq[3]>=0x30) || seq[3]==' ')
	  && ((seq[4]<=0x3f && seq[4]>=0x30) || seq[4]==' '))
	{ int	i;
	/*error("EC >%.2s<\n",&seq[3]);*/
	if (seq[3]==' ') {
	    seq[3]=seq[4];
	    seq[4]='\0';
	    }
	if (seq[4]==' ')
	    seq[4]='\0';
	/*error("EC donc >%.2s<\n",&seq[3]);*/
	for (i=0; i<TAILLE_ANNUAIRE; i++)
	    if (!strncmp(annuaire[i].rang,&seq[3], 2)) {
		if (status_minitel()>=ST_WAIT) (void)deconnexion();
/*		if (connection()<ST_IDENT) break;*/
		insert_videotex("\037@A \022h\r-> E ");
		insert_videotex(annuaire[i].rang);
		insert_videotex(" , ");
		insert_videotex(annuaire[i].numero);
		insert_videotex("\n");
		strncpy(last_numero, annuaire[i].numero, NUMBER_LEN);
		sleep(1);
		dial_modem(annuaire[i].numero);
		break;
		}
	if (i==TAILLE_ANNUAIRE) {
	    show_info(4, "Rang %s non trouve",&seq[3]);
	    *last_numero='\0';
	    }
	}
	break;
    case 0x60:		/* OFF */
	aiguillage[seq[4]&0x07][0]&=~map_msk[seq[3]&0x07];
	aiguillage[seq[3]&0x07][1]&=~map_msk[seq[4]&0x07];
	status_aiguillage(seq[3],FALSE);
	break;
    case 0x61:		/* ON */
	aiguillage[seq[4]&0x07][0]|=map_msk[seq[3]&0x07];
	aiguillage[seq[3]&0x07][1]|=map_msk[seq[4]&0x07];
	status_aiguillage(seq[3],FALSE);
	break;
    case 0x63:		/* FROM  */
	break;	/* a ignore */
    case 0x69:		/* START */
    case 0x6A:		/* STOP */
	switch (seq[3] & 0x07) {
	case CLAVIER: {
	    unsigned char	msk;
	    if (seq[4]==0x41)
		    msk=CLA_ETEN;
	    if (seq[4]==0x43)
		    msk=CLA_C0;
	    if (seq[2]==0x69)
		    clavier_status|=msk;
	    else
		    clavier_status&=~msk;
	    status_clavier(FALSE);
	    w_update_control(UPD_CTL_CLAC0|UPD_CTL_CLAETD);
	    }
	    break;
	case MODEM: {
	    unsigned char	msk;
	    if (seq[4]==0x41)
		msk=MODEM_FLUX;
	    if (seq[4]==0x42)
		msk=MODEM_AA;
	    if (seq[2]==0x69)
		    modem_status|=msk;
	    else
		    modem_status&=~msk;
	    status_modem(FALSE);
	    }
	    break;
	default:
	    break;
	    }
	break;
    case 0x73:		/* REP STATUS CLAVIER */
	break;	/* a ignore */
    default:
	error("PRO3,%X,%X,%X\n", seq[2],seq[3],seq[4]);
    }
    break;
default:
    error("not a PROn sequence\n");
    break;
    }
}
}


#ifdef M_USE_PROTOS
void status_terminal  (int sts)
#else
void	status_terminal(sts)
int	sts;
#endif
{
unsigned char buf[4];
buf[0]='\33';
buf[1]=':';	/* PRO2 */
buf[2]=0x71;	/* REP STATUS TERMINAL  */
buf[3]=terminal_status;
write_prot(buf, 4, sts);
}

#ifdef M_USE_PROTOS
void status_acquittement  (int sts)
#else
void	status_acquittement(sts)
int	sts;
#endif
{
unsigned char buf[4];
buf[0]='\033';
buf[1]=':';	/* PRO2 */
buf[2]=0x77;	/* REP STATUS PROTOCOLE  */
buf[3]=acquittement;
write_prot(buf, 4, sts);
}

#ifdef M_USE_PROTOS
void status_clavier  (int sts)
#else
void	status_clavier(sts)
int	sts;
#endif
{
unsigned char buf[5];
buf[0]='\033';
buf[1]=';';	/* PRO3 */
buf[2]=0x73;	/* FROM */
buf[3]=0x58+CLAVIER;	/* code recepteur clavier */
buf[4]=clavier_status;
write_prot(buf, 5, sts);
}

#ifdef M_USE_PROTOS
void status_modem  (int sts)
#else
void	status_modem(sts)
int	sts;
#endif
{
unsigned char buf[5];
buf[0]='\33';
buf[1]=';';	/* PRO3 */
buf[2]=0x73;	/* FROM */
buf[3]=0x58+MODEM;	/* code recepteur modem */
buf[4]=modem_status;
write_prot(buf, 5, sts);
}

#ifdef M_USE_PROTOS
void status_aiguillage  (unsigned char apropos, int sts)
#else
void	status_aiguillage(apropos, sts)
unsigned char	apropos;
int	sts;
#endif
{
unsigned char buf[5];
buf[0]='\33';
buf[1]=';';	/* PRO3 */
buf[2]=0x63;	/* FROM */
buf[3]=apropos;	/* code recepteur */

		/* code module	, Emmetteur(0)-Recepteur(1) */
buf[4]=aiguillage[apropos & 0x07][(apropos & 0x08)?1:0];
write_prot(buf, 5, sts);
}

#ifdef M_USE_PROTOS
void status_teleph  (int sts)
#else
void	status_teleph(sts)
int	sts;
#endif
{
unsigned char buf[5];
buf[0]='\33';
buf[1]=':';	/* PRO2 */
buf[2]=0x5B;	/* REPTEL : REP STATUS TELEPHONE */
buf[3]=teleph_status;
write_prot(buf, 4, sts);
}

#ifdef M_USE_PROTOS
int write_prot  (char *buf, int len, int sts)
#else
int	write_prot(buf, len, sts)
char 	*buf;
int	len, sts;
#endif
{
if (sts || (!(acquittement & NON_ACQU_MODEM_MSK)
	     && (
		 1 || !(acquittement & NON_DIFF_MODEM_MSK)
	         )
	     )
    ) {
    if (acquittement & PADX3_MSK) {
	int	res;			/* PAD-X3 */

	if (*buf=='\023' && len>1) {	/* Sep,X/Y -> Esc, 2/Y, 3/X, 0/D */
	    static char	Esc[5]="\033  \r";

	    if ((buf[1] & 0x0f)==0x5)
		Esc[1]=0x2F;		/* Sep,X/5 -> Esc, 2/F, 3/X, 0/D */
	    else
		Esc[1]=0x20 + (buf[1] & 0x0f);
	    Esc[2]=0x30 + ((buf[1]>>4) & 0x0f);

	    res=write(prot_out_fd, Esc, 4);
	    if (len>2)
		return (res+write(prot_out_fd, &buf[2], len-2));
	    else
		return(res);
	    }
	else {			/* no Sep, X/Y */
	    if (*buf!='\037') {				/* no pos. curs. */
		res=write(prot_out_fd, buf, len);
		return(res+write(prot_out_fd, "\r",1));
		}
	    else
		return(write(prot_out_fd, buf, len));
	    }
	}
    /* not PAD-X3 */
    return(write(prot_out_fd, buf, len));
    }
return (len);
}

#ifdef M_USE_PROTOS
int write_from  (unsigned char from, char *buf, int len)
#else
int	write_from(from, buf, len)
unsigned char	from;
char	*buf;
int	len;
#endif
{
int i;
unsigned char msk=aiguillage[from & 0x07][0];

if (!(aiguillage[from & 0x07][1] & map_msk[from & 0x07]))
    return (len);
if ((msk & ECRAN_MSK) && (aiguillage[ECRAN][0] &  ECRAN_MSK))
    for (i=0; i<len;i++ ) getcar(buf[i], 1);
if ((msk & TELEPH_MSK) && (aiguillage[TELEPH][0] &  TELEPH_MSK)) {
    /*no op */
    }
if ((msk & MODEM_MSK) && (aiguillage[MODEM][0] &  MODEM_MSK)) {
    if ((acquittement & PADX3_MSK) && *buf=='\023' && len>1) {
		/* PAD-X3 et type Sep X/Y */
	static char	Esc[5]="\033  \r";
	int	res;

	if ((buf[1] & 0x0f)==0x5)
	    Esc[1]=0x2F;		/* Sep,X/5 -> Esc, 2/F, 3/X, 0/D */
	else
	    Esc[1]=0x20 + (buf[1] & 0x0f);
	Esc[2]=0x30 + ((buf[1]>>4) & 0x0f);

	res=buf_write_out(out_fd, Esc, 4);
	if (len>2)
	    return (res+buf_write_out(out_fd, &buf[2], len-2));
	else
	    return(res);
	}
    else
	return (buf_write_out(out_fd, buf, len));
    }
return (len);
}

/******************************************************************************/

#ifdef M_USE_PROTOS
void vide_annuaire  (void)
#else
void	vide_annuaire()
#endif
{
int	i;
for (i=0; i<TAILLE_ANNUAIRE; i++) {
	*annuaire[i].rang='\0';
	*annuaire[i].description='\0';
	*annuaire[i].numero='\0';
	}
phase_saisie=0;
longueur_saisie=0;
next_numero=0;
*last_numero='\0';
}

#ifdef M_USE_PROTOS
void add_annuaire  (t_numero numero)
#else
void	add_annuaire(numero)
t_numero	numero;
#endif
{
int i;
int	flag_p;
int	pi;
static char	inter[7];
char 	*nbr;

nbr=numero.numero;

/*
error("Add %4.4s | %50.50s | %s\n", numero.rang,
		    numero.description, numero.numero);
*/


/* test si le numero a une forme valable */
flag_p=0;
pi=0;
for (i=0; nbr[i]; i++)
    switch (nbr[i]) {
    case '(':
	if (i!=0) return;
	flag_p=1;
	break;
    case ')':
	if (!flag_p || (flag_p && i==1)) return;
	flag_p=0;
	break;
    case '-':
	if (flag_p) {
	    if (i!=1) return;
	    inter[pi++]=nbr[i];
	    }
	break;
    case '+':
	break;
    case '*':
    case '#':
    case 'C':
    case 'A':
    case 'F':
    case 'X':
    case 'V':
	if (flag_p) return;
	break;
    default:
	if (flag_p) {
	    if (pi==6) return;
	    if (pi==1 && inter[pi]=='-') return;
	    inter[pi++]=nbr[i];
	    }
	break;
    }
/* a partir d'ici le numero doit avoir une forme a peut pres correct */
for (i=0; i<TAILLE_ANNUAIRE; i++)	/* pas deux ligne avec X et XY */
    if (annuaire[i].rang[1]=='\0'
	&& annuaire[i].rang[0]==numero.rang[0]) {
	bcopy((char *)&numero, (char *)&annuaire[i], sizeof(numero));
	return;
	}
bcopy((char *)&numero, (char *)&annuaire[next_numero], sizeof(numero));
next_numero=(next_numero+1) % TAILLE_ANNUAIRE;
}

#ifdef M_USE_PROTOS
void asynch_cmd  (unsigned char c)
#else
void	asynch_cmd(c)
unsigned char	c;
#endif
{
unsigned char	a;

switch (c) {
case	ASN_UPDATE_STATUS:
    if (read(always_fd, &a, 1)!=1) {
	perror("Erreur arg ASN_UPDATE_STATUS");
	break;
	}
    w_minitel_status((int)(a & 0x3F));
    break;
case	ASN_REFRESH_STATUS:
    w_update(38, 0);
    break;
default:
	/*
    fprintf(stderr,"Unknown asynchrone message 0x%x\n", c);
    */
    break;
    }
}

#define NDEBUG
/*
#undef NDEBUG
*/
#ifdef _ANSI_C_
void	error(char *fmt, ...)
#else
void	error(va_alist)
va_dcl
#endif
{
#ifndef NDEBUG
va_list		args;
#ifdef _ANSI_C_
va_start(args, fmt);
#else
char		*fmt;

va_start(args);
fmt = va_arg(args, char *);
#endif
vfprintf(stderr, fmt, args);
va_end(args);
#endif
}
