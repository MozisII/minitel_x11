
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
#include <ctype.h>
#include <errno.h>
#include <signal.h>
#include <netinet/in.h>

#include <X11/Xlib.h>
#include <X11/StringDefs.h>

#if ( XlibSpecificationRelease == 5 )
#  ifndef _X11R5
#    define _X11R5
#  endif
#endif

#include <X11/Intrinsic.h>
#include <X11/Xaw/MenuButton.h>
#include <X11/Xaw/SmeBSB.h>
#include <X11/Xaw/Label.h>
#include <X11/Xaw/Box.h>
#include <X11/Xaw/Dialog.h>
#include <X11/Xaw/Toggle.h>
#include <X11/Xaw/List.h>
#include <X11/Xaw/Scrollbar.h>
#include <X11/Xaw/Text.h>
#include <X11/Xaw/SimpleMenu.h>

#include "minitel.h"
#include "modem.h"
#include "version.h"
#include "win.h"
#include "mfcntl.h"
#include "jdefs.h"
#include "usleep.h"

#include "bitmaps/pop_menu.xbm"

#ifdef _ANSI_C_
#include <stdarg.h>
#else
#include <varargs.h>
#endif

extern int	sys_nerr;
extern char	*sys_errlist[];

static int	service_counter=0;

/* widget struct list of avaible services */
/* ok, NBR_MAX_SVC_ENTRY static but it is ... more simple */
#define NBR_MAX_SVC_ENTRY	100
typedef	struct s_sel_svc_lst {
	char	choix[NBR_MAX_SVC_ENTRY];
	Widget	button_wt;
	Widget	menu_wt;
	char	button_name[80];
	char	*menu_name;
	} t_sel_svc_lst;
static t_sel_svc_lst	sel_svc[NBRMAXSVC];

static int compose_key=0;	/* phase of compose sequence */
static int last_compose=0;	/* ranq of first compose char */
static char last_char='\0';	/* first compose char */

				/* letters part of compose sequence */
static char letter_compose[]=     {'e','o','a','u','i','c'};
static char *accent_compose[]= {/*  |   |   |   |   |   | */
	"'`^:",		/* e <------+   |   |   |   |   | */
	"^",		/* o <----------+   |   |   |   | */
	"`^:",		/* a <--------------+   |   |   | */
	"`^",		/* u <------------------+   |   | */
	"^:",		/* i <----------------------+   | */
	"5,",		/* c <--------------------------+ */
	};				/* possible accent with letters */

				/* accent / code for SS2 sequence */
static char *accent_translate[]= {"'`^:5,",	"BACHKK"};
				
char	*parse_kbd_str();
#ifdef ClientX25
void	ask_for_x25();
#endif

/*
 * Parse data from kbd to detect compose sequence. Map upper/lower, filter
 * the ctrl char if enable true.
 */

#ifdef M_USE_PROTOS
char *	parse_kbd_str( char *buf, int len, int enable)
#else
char *	parse_kbd_str( buf, len, enable)
char	*buf;
int	len;
int	enable;
#ifdef M_USE_PROTOS
char *parse_kbd_str  (char *buf, int len, int enable)
#else
#endif
#endif
{
int	a_ecr;
static char	tmp[LG_CLA];
int 	i;
static char	cancel_compose;	/* first char if sequence canceled or bad */

a_ecr=0;

for (i=0; i<len; i++) {
    switch (compose_key) {
    case 0:			/* not in compose sequense	*/
	if (buf[i]=='\031') {	/* is begin of compose sequence	*/
	    compose_key=1;
	    continue;
	    }
	if (enable && !(clavier_status & CLA_ETEN))
	    if (iscntrl(buf[i]))
		continue;
	if (enable && !(multi_status & MAJMIN)) {
	    if (islower(buf[i]))
		tmp[a_ecr++]=toupper(buf[i]);
	    else if (isupper(buf[i]))
		tmp[a_ecr++]=tolower(buf[i]);
	    else tmp[a_ecr++]=buf[i];
	    }
	else
	    tmp[a_ecr++]=buf[i];
	break;
    case 1: {		/* compose key pressed */
	int	j;
	char	c=tolower(buf[i]);
	char	*accent;

	cancel_compose=buf[i];
	last_char=c;
	for (j=0; j<sizeof(letter_compose); j++) {	/* is char letter of..*/
	    if (c==letter_compose[j]) {
		last_compose=j;
		compose_key=2;
		break;
		}
	    }
	if (compose_key>1) continue;

	accent=accent_translate[0];	/* is char sign of sequence ... */
	for (j=0; *accent; j++, accent++) {
	    if (c==(*accent)) {
		last_compose=j;
		compose_key=3;
		break;
		}
	    }
	if (compose_key>1) continue;
	compose_key=0;			/* no then cancel */
	tmp[a_ecr++]=buf[i];
	}
	break;
    case 2: {		/* first was a letter */
	int	j;
	char	c=buf[i];
	char	*accent;

	accent=accent_compose[last_compose];
	for (j=0; *accent; j++ ,accent++) {
	    if (c==(*accent)) {			/* valide sequence */
		tmp[a_ecr++]='\031';
		accent=accent_translate[0];
		for (j=0; *accent; j++, accent++) {	/*  translate */
		    if (c==(*accent)) {
			tmp[a_ecr++]=accent_translate[1][j];
			break;
			}
		    }
		tmp[a_ecr++]=last_char;
		compose_key=0;
		break;
		}
	    }
	if (compose_key) {	/* bad sequence */
	    compose_key=0;
	    tmp[a_ecr++]=cancel_compose;
	    tmp[a_ecr++]=c;
	    }
	}
	break;
    case 3: {		/* first was accent */
	int	j;
	char	c=tolower(buf[i]);
	int	letter;
	char	*accent;

	for (j=0; j<sizeof(letter_compose); j++) {	/* find letter */
	    if (c==letter_compose[j]) {
		letter=j;
		accent=accent_compose[letter];
		for (j=0; *accent; j++, accent++) {
		    if (last_char==(*accent)) {		/* valide sequence */
			tmp[a_ecr++]='\031';;
			tmp[a_ecr++]=accent_translate[1][last_compose];
			tmp[a_ecr++]=c;
			compose_key=0;
			break;
			}
		    }
		break;
		}
	    }
	if (compose_key) {	/* bad sequence */
	    compose_key=0;
	    tmp[a_ecr++]=cancel_compose;
	    tmp[a_ecr++]=buf[i];
	    }
	}
	break;
    default:
	compose_key=0;
	fprintf(stderr, "Internal error: compose analyze sequencer\n");
	break;
	}
    }
tmp[a_ecr]='\0';
return(tmp);
}

/*
**	Callback for button widget. Will put client_data (char *) in kbd
**	stream of minitel.
*/

#ifdef M_USES_PROTOS
void	press_button( Widget w, char *seq, caddr_t call_data)
#else
#ifdef M_USE_PROTOS
void press_button  (Widget w, char *seq, caddr_t call_data)
#else
void	press_button(w, seq, call_data)
Widget	w;
char	*seq;
caddr_t	call_data;
#endif
#endif
{

if (seq)
    write_from(0x51, seq, strlen(seq));
}

/*
**	To put in Action table. Will used in translations ressource on Key
**	event. Put key sequence in kbd stream of minitel.
*/

#ifdef M_USE_PROTOS
void press_touche  (Widget w, XKeyEvent *evt, String *parms, Cardinal nparams)
#else
void	press_touche(w, evt, parms, nparams)
Widget	w;
XKeyEvent *evt;
String	*parms;
Cardinal nparams;
#endif
{
char buf[LG_CLA];
int	lut;
KeySym	ks;
char	*p;

if ((lut=XLookupString(evt, buf, LG_CLA, &ks, NULL))>0) {
    p=parse_kbd_str(buf, lut, 1);
    if (*p)
	write_from(0x51, p, strlen(p));

    }
}


/*
**	To put in Action table. To be use by translations table. Will put
**	data (string) in kbd stream of minitel.
*/

#ifdef M_USE_PROTOS
void press_button_accel  (Widget w, XEvent *event, String *seq, Cardinal *len)
#else
void	press_button_accel(w, event, seq, len)
Widget w;
XEvent	*event;	
String	 *seq;
Cardinal	*len;
#endif
{
char	*p;

if (*len>0 && seq)
    if (seq[0]) {
	p=parse_kbd_str(seq[0], strlen(seq[0]), 0);
	if (*p)
	    write_from(0x51, p, strlen(p));
	}
}

/*
**	Callback for button. TO be used by player panel.
*/

#ifdef M_USE_PROTOS
void fichier_act  (Widget w, char *code, caddr_t call_data)
#else
void	fichier_act(w, code, call_data)
Widget w;
char *code;
caddr_t call_data;
#endif
{

switch(*code) {
case 'L': 
    up_pop_read(w, "Fichier :", fichier, "L", "* 14 *", 1);
    break;
case 'N': 
    up_pop_read(w, "Fichier :", fichier, "N", "* 14 *", 1);
    break;
case 'S':	/* close */
    w_stop_file();
    if (save_file>=0) close(save_file);
    save_file=(-1);
    get_file_stat(save_file);
    set_marker(marker_wt);
    change_sensitive(False);
    break;
default:
    fprintf(stderr,"unknow menu item %s\n",code);
    }
}

/*
**	Callback for menu.
*/

#ifdef M_USE_PROTOS
void telephone  (Widget w, char *code, caddr_t call_data)
#else
void	telephone(w, code, call_data)
Widget w;
char *code;
caddr_t call_data;
#endif
{
static char	buf[NUMBER_LEN];
int	i;

switch(*code) {
#ifdef WithVXX
case 'M': 	/* manual dial */
    if (status_minitel()>=ST_WAIT) {
	show_info('4', "Le minitel est deja en cours de connexion...");
	break;
	}
/*    if (connection()<ST_IDENT) break;*/
/*    (void)do_when_ready(ask_for_dial, "");*/
    ask_for_dial();
    break;
#endif
#ifdef	ClientX25
case 'X':	/* connection X25 */
    if (status_minitel()>=ST_WAIT) {
	show_info('4', "Le minitel est deja en cours de connexion...");
	break;
	}
/*    if (connection()<ST_IDENT) break;*/
/*    (void)do_when_ready(ask_for_x25, "");*/
    ask_for_x25();
    break;
#endif
case 'R':	/* hang up */
    (void)deconnexion();
    break;
#ifdef	ClientX25
case 'V':	/* view remote loaded numbers */
    reset_ecran();
    insert_videotex("\014\037@A \022h\rNumeros Telecharges\n");
    for (i=TAILLE_ANNUAIRE; i>=0; i--) 
      if (*annuaire[i].rang) {
	insert_videotex(annuaire[i].description);
	sprintf(buf,"%s", annuaire[i].numero);
	insert_videotex(buf);
	/*
	sprintf(buf,"\037%cZ %s ",i+'@'+1, annuaire[i].numero);
	sprintf(buf,"\037%cA %2.2s ",i+'@'+1, annuaire[i].rang);
	*/
	sprintf(buf,"\r\031.%2.2s",annuaire[i].rang);
	insert_videotex(buf);
	}
    insert_videotex("\n\r");
    out_flag=1;
    break;
case 'T':	/* teleloaded number dial */
    up_pop_read(w, "Rang: ", "", "T", "* 15 *", 2);
    break;
#endif
case 'S':	/* services list ... */
    if (status_minitel()>=ST_WAIT) {
	show_info('4', "Le minitel est deja en cours de connexion...");
	break;
	}
/*						*
*    if (status_minitel()<ST_IDENT)		*
*	if (connection()<ST_IDENT) break;	*
*/
    XtPopup (pop_service_wt, XtGrabNone);
    configure_popup(pop_service_wt, 1);
    XSync(dpy,False);
    ask_list_service();
    break;
default:
    fprintf(stderr,"unknow menu item %s\n",code);
    }
}

/*
**	Callback for menu.
*/

#ifdef M_USE_PROTOS
void actionne  (Widget w, char *code, caddr_t call_data)
#else
void	actionne(w, code, call_data)
Widget w;
char *code;
caddr_t call_data;
#endif
{
switch(*code) {
case 'L':
    popup_player ();
    configure_popup(pop_player_wt, 1);
    break;
case 'P':
#ifdef Beta
    show_info('5', "Minitel V%d.%d.%d Beta\t\tEmulateur de Minitel 1B/10B/2\n\
\n\
\tCopyrigth S. Meunier 1992\n\
\n\
Auteur: Sylvain Meunier\t\tEmail: meunier@inf.enst.fr\n",
#else
    show_info('5', "Minitel V%d.%d.%d\t\tEmulateur de Minitel 1B/10B/2\n\
\n\
\tCopyrigth S. Meunier 1992\n\
\n\
Auteur: Sylvain Meunier\t\tEmail: meunier@inf.enst.fr\n",
#endif
					MINITEL_VERSION,
				 	MINITEL_RELEASE,
				 	MINITEL_SUBRELEASE);
    break;
case 'Q':
    error("Quitte\n");
    quitte(0);
    break;
default:
    fprintf(stderr,"unknow menu item %s\n",code);
    }
}


/*
**	Callback for menu.
*/

#ifdef M_USE_PROTOS
void fonctions  (Widget w, char *code, caddr_t call_data)
#else
void	fonctions(w, code, call_data)
Widget w;
char *code;
caddr_t call_data;
#endif
{
unsigned char	pro[6];
unsigned char	sep[6];

sep[0]='\023';
pro[0]='\033';

switch(*code) {
case 'M':	/* Maj/Min */
    pro[1]=':';
    if (multi_status&MAJMIN) pro[2]=0x6A;	/*STOP */
    else pro[2]=0x69;			/*START*/
    pro[3]='E';				/*MAJMIN*/
    protocol(pro, 4);
    show_info('1', "Passage en mode %s par defaut",
	       (multi_status&MAJMIN)?"minuscule":"majuscule");
    break;	/* Page */
case 'D':
    if (!masque_ecran)
	masque_ecran=1;
    else
	masque_ecran=0;
    w_update_control(UPD_CTL_MSK);
    show_info('2', "Masquage ecran %s", (masque_ecran)?"actif":"desactive");
    break;
case 'P':	/* mode Page */
    multi_status&= ~ROLL;
    w_update_control(UPD_CTL_ROLL);
    break;
case 'R':	/* Rouleau */
    multi_status|= ROLL;
    w_update_control(UPD_CTL_ROLL);
    break;
case 'T':	/* Teleinfo */
    pro[1]=':';
    pro[2]='1';
    pro[3]=0x7D;
    protocol(pro, 4);
    break;
case 'C':	/* Copie ecran */
    if (code[1]=='F')
	w_copie_ecran(0);	/* FR */
    else
	w_copie_ecran(1);	/* US */
    break;
case 'c':	/* PCE */
    sep[1]=0x4a;
    write_from(0x51, sep, 2);
    break;
case 'X':	/* Videotex */
    pro[1]='9';
    pro[2]=0x7F;	/*RESET*/
    protocol(pro, 3);
    break;
case 'm':	/* Mixte */
    pro[1]='9';
    pro[2]=0x7F;	/*RESET*/
    protocol(pro, 3);
    pro[1]=':';
    pro[2]=0x32;	/*MIXTE*/
    pro[3]=0x7D;	/*1*/
    protocol(pro, 4);
    break;
case 'x':	/* PAD-X3 */
    acquittement^=PADX3_MSK;
    w_update_control(UPD_CTL_PADX3);
    show_info('1', "Compatibilite PAD-X3 %s",
	       (acquittement&PADX3_MSK)?"active":"desactive");
    break;
case 'E':	/* Clavier Etendu */
    clavier_status^=CLA_ETEN;
    if (clavier_status & CLA_ETEN)	/* si passage en etendu */
	clavier_status&=~(CLA_C0);	/* codage CSI des touches curseur */
    w_update_control(UPD_CTL_CLAETD|UPD_CTL_CLAC0);
    show_info('1', "Clavier etendu %s",
			(clavier_status&CLA_ETEN)?"active":"desactive");
    break;
case '0':
    if (clavier_status & CLA_ETEN) {	/* si en CSI */
	clavier_status ^= CLA_C0;
	w_update_control(UPD_CTL_CLAETD|UPD_CTL_CLAC0);
	show_info('1', "Clavier curseur %s", (clavier_status&CLA_C0)?"C0":"CSI");
	}
    else {
	show_info('1',  "Le clavier n'est pas en mode etendu.");
	}
    break;
case 'V':
    clavier_status &= ~(CLA_ETEN | CLA_C0);
    w_update_control(UPD_CTL_CLAETD|UPD_CTL_CLAC0);
    show_info('1', "Clavier en videotex standard.");
    break;
case '\n':
    fprintf(stderr,"Fonction %s non implemente\n",code);
    break;
default:
    fprintf(stderr,"Fonction %s indefinie\n",code);
    break;
    }
}


/*
**	Callback for menu.
*/

#ifdef M_USE_PROTOS
void plus_act  (Widget w, char *code, caddr_t call_data)
#else
void	plus_act(w, code, call_data)
Widget w;
char *code;
caddr_t call_data;
#endif
{

switch(*code) {
case 'c': 
    popup_control ();
    configure_popup(pop_control_wt, 1);
    break;
case 'a': 
    view_annexe=!view_annexe;
    w_update_control(UPD_CTL_ANNEXE);
    break;
case 'S': 
    fast_scroll=!fast_scroll;
    w_update_control(UPD_CTL_FSCROL);
    XSetGraphicsExposures(dpy, ecran_gc, fast_scroll?False:True);
    show_info('1', "Scrolling rapide %s", (fast_scroll)?"actif":"desactive");
    break;
case 'D':
case 'C':
case 'G':
case 'N':
    w_set_mode(*code);
    break;
default:
    fprintf(stderr,"unknow menu item plus %s\n",code);
    }
}


/*
**	Callback for menu.
*/

#ifdef M_USE_PROTOS
void pages_dump  (Widget w, char *code, caddr_t call_data)
#else
void	pages_dump(w, code, call_data)
Widget w;
char *code;
caddr_t call_data;
#endif
{

switch(*code) {
case 'r': 
    up_pop_read(w, "Nom de la page a lire", pages_name, "r", "* 14 *", 1);
    break;
case 'w':
    up_pop_read(w, "Nom de la page sauver", pages_name, "w", "* 14 *", 1);
    break;
case 'c':
    w_copie_ecran(0);
    break;
case 't':
    w_copie_ecran(2);
    break;
default:
    fprintf(stderr,"unknow menu item pages %s\n",code);
    }
}


/*
**	Callback for button in dialog. Will popdown widget give in client_data.
**	Will also remove Callbacks from Ok button in dialog for some widget
*/


#ifdef M_USE_PROTOS
void read_cancel  (Widget w, Widget pop, caddr_t call_data)
#else
void	read_cancel(w, pop, call_data)
Widget	w, pop;
caddr_t	call_data;
#endif
{
if (pop == pop_read_wt )
    XtRemoveAllCallbacks(read_valide_wt, XtNcallback);
if (pop == pop_confirm_wt )
    XtRemoveAllCallbacks(confirm_valide_wt, XtNcallback);
if (pop == pop_pass_wt )
    XtRemoveAllCallbacks(pass_valide_wt, XtNcallback);
XtPopdown(pop);
/*
XSetInputFocus (dpy, PointerRoot, 0, CurrentTime);
*/
}

/*
**	Will place the shell widget 'which' in manner that the center of  
**	the widget 'ref' be under pointer.
*/

#define ABS(x) ((x)>0?(x):-(x))
#ifdef M_USE_PROTOS
void set_widget_pos  (Widget ref, Widget which)
#else
void set_widget_pos (ref, which)
Widget which, ref;
#endif
{
int	n;
static Arg	args[20];
int xr_a, yr_a;
int xr, yr;
Dimension xw, yw;
Dimension lr, hr;
Window	dumb1, dumb2;
int	d3, d4;
unsigned int	d5;
Window	ref_w, which_w;
static	int of_x=0, of_y=0;

int	i;

ref_w=XtWindow(ref);
which_w=XtWindow(which);

if (ref_w==None || which_w==None) {
    xr=lr=20;
    yr=hr=20;
    }
else {
    Position rw_x, rw_y;
    int w_x, w_y;

    n = 0;
    XtSetArg (args[n], XtNwidth, &lr); n++;
    XtSetArg (args[n], XtNheight, &hr); n++;
    XtGetValues (ref, args, n);

    lr/=2;
    hr/=2;
	
    /* position of center of ref from upper left corner of which */
    
    XTranslateCoordinates(dpy, ref_w,  which_w, lr, hr,
			       &xr, &yr, &dumb1);

    /* horrible hack to find which offset window manager add in coord.	   */
    /* we detect it by difference beetwen coord in resource and from xcall */
    /* As window had lantency to add decor to window we must wait for it   */
    /* As this take a long time we only do it one time en rebember it	   */
    if (ABS(of_x) <=1 && ABS(of_y)<=1) {
      Window r_w, p_w, *c_w;
      unsigned int nw;

      p_w=r_w=ref_w;

      for (i=0; i<10 && r_w==p_w;i++){	/*wait until which_w reparent or 1 sec*/
	XSync(dpy, 0);
	m_usleep(100000);
	XSync(dpy, 0);
	if (!XQueryTree(dpy, which_w, &r_w, &p_w, &c_w, &nw)) break;
	}

      n = 0;
      XtSetArg (args[n], XtNx, &rw_x); n++;
      XtSetArg (args[n], XtNy, &rw_y); n++;
      XtGetValues (which, args, n);

      XTranslateCoordinates(dpy, which_w,  root_w, 0, 0,
				 &w_x, &w_y, &dumb1);

      if (ABS(w_x-rw_x)>1 || ABS(w_y-rw_y)>1) {
	of_x=(w_x-rw_x);
	of_y=(w_y-rw_y);
	}
      }

    xr+=of_x;
    yr+=of_y;

    }

n = 0;
XtSetArg (args[n], XtNwidth, &xw); n++;
XtSetArg (args[n], XtNheight, &yw); n++;
XtGetValues (which, args, n);
	
XQueryPointer(dpy, root_w, &dumb1, &dumb2, &xr_a, &yr_a, &d3, &d4, &d5);

xr_a-=xr;
yr_a-=yr;

if ((xr_a+xw)>XDisplayWidth(dpy, screen))
    xr_a=XDisplayWidth(dpy, screen)-xw;
if (xr_a<0) xr_a=0;

if ((yr_a+yw)>XDisplayHeight(dpy, screen))
    yr_a=XDisplayHeight(dpy, screen)-yw;
if (yr_a<0) yr_a=0;

n = 0;
XtSetArg (args[n], XtNx, xr_a); n++;
XtSetArg (args[n], XtNy, yr_a); n++;
XtSetValues (which, args, n);
}

/*
**	Will popup a dialog widget in a shell. Popup "popup" will be place in
**	manner "from" be under pointer . Dialog "dialog" will have "label" label
**	and will containt "value". "ok" is the Ok button of "dialog". On "ok"
**	selection "dialog" will call read_valide() with "code" as client_data.
*/

#ifdef M_USE_PROTOS
void up_pop_widget  (Widget from, Widget ok, Widget popup, Widget dialog,
		     char *label, char *value, char * code)
#else
void up_pop_widget ( from, ok, popup, dialog, label, value, code)
Widget from, ok, popup, dialog;
char	*label, *value;
char	*code;
#endif
{
int	n;
static Arg	args[5];
Widget	wt;


    n=0;
    XtSetArg(args[n], XtNvalue, value); n++;
    XtSetArg(args[n], XtNlabel, label); n++;
    XtSetValues (dialog, args, n);

    if ((wt=XtNameToWidget(dialog, "value")) !=NULL) {
	n=0;
	if (*value) {
	    XtSetArg(args[n], XtNinsertPosition, strlen(value)); n++;
	    }
	if (popup!=pop_read_wt && popup!=pop_pass_wt) {
	    XtSetArg(args[n], XtNdisplayCaret, False); n++;
	    }
	else {
	    XtSetArg(args[n], XtNdisplayCaret, True); n++;
	    }
	XtSetValues (wt, args, n);
	}

    if (popup == pop_read_wt)
      XtAddCallback (ok, XtNcallback, (XtCallbackProc)read_valide,
			 (caddr_t) code);
    if (popup == pop_confirm_wt)
      XtAddCallback (ok, XtNcallback, (XtCallbackProc)read_valide,
			 (caddr_t) code);
    if (popup == pop_pass_wt)
      XtAddCallback (ok, XtNcallback, (XtCallbackProc)read_valide,
			 (caddr_t) code);

    set_widget_pos (from, popup);
    XtPopup (popup, XtGrabNonexclusive);
    /*XtPopupSpringLoaded (popup, XtGrabNonexclusive);*/
    configure_popup(popup, 1);
    set_widget_pos (from, popup);  /* if size+coord > screen_size */
    /*
    if (popup == pop_read_wt)
	XSetInputFocus (dpy, XtWindow (popup), RevertToParent, CurrentTime);
    if (popup == pop_pass_wt)
	XSetInputFocus (dpy, XtWindow (popup), RevertToParent, CurrentTime);
    */
}

/*
**	Callback for button in dialog widget.
*/

#ifdef M_USE_PROTOS
void read_valide  (Widget w, char *code, caddr_t data)
#else
void	read_valide(w, code, data)
Widget	w;
char 	*code;
caddr_t	data;
#endif
{
char	*str;
char	*pass;
static	unsigned char	pro[6];
struct stat	buf_stat;

str=XawDialogGetValueString(read_wt);
pass=XawDialogGetValueString(pass_wt);

/*
XSetInputFocus(dpy, PointerRoot, 0, CurrentTime);
*/
XtRemoveAllCallbacks(read_valide_wt, XtNcallback);
XtPopdown(pop_read_wt);
XtRemoveAllCallbacks(confirm_valide_wt, XtNcallback);
XtPopdown(pop_confirm_wt);
XtRemoveAllCallbacks(pass_valide_wt, XtNcallback);
XtPopdown(pop_pass_wt);

switch(*code) {
#ifdef	WithVXX
case	'M':	/* Manual dialing */
    if (!*str) return;
    strncpy(numero, str, NUMBER_LEN);
    insert_videotex("\037@A \022h\r-> ");
    insert_videotex(str);
    insert_videotex("\n");
    dial_modem(str);
    break;
case	'T':	/* Teleloaded dialing */
    if (!*str) break;
    pro[0]='\033';
    pro[1]=';';
    pro[2]=0x52;	/* EC */
    if (!str[1]) {
	pro[3]=' ';
	pro[4]=(*str);
	}
    else {
	pro[3]=str[0];
	pro[4]=str[1];
	}
    protocol(pro, 5);
    break;
#endif
case	'L':	/* load */
    { long	mode;
    int		perm;

    if (!*str) return;
    mode=O_RDONLY;
    w_stop_file();
    if (save_file>=0) close(save_file);
    save_file=(-1);
    get_file_stat(save_file);
    set_marker(marker_wt);
    change_sensitive(False);
    strncpy(fichier, str, 80);
    perm=get_file_perm(fichier);
    if (perm==0)
	break;
    if (perm & 2)
	mode=O_RDWR;
    if ((save_file=open_file(fichier, mode, 0 /* dummy */))<0)
	break;

    how_file_open='r';
    get_file_stat(save_file);
    set_marker(marker_wt);
    change_sensitive(True);
    break;
    }
case	'N':	/* New de Rec*/
    if (!*str) return;
    w_stop_file();
    if (save_file>=0) close(save_file);
    save_file=(-1);
    get_file_stat(save_file);
    set_marker(marker_wt);
    change_sensitive(False);
    strncpy(fichier, str, 80);

    if (lstat(fichier, &buf_stat)>=0) {	/* fichier existant */
	if ( !(get_file_perm(fichier) & 2)) {
	   show_info('8', "%s est protege en ecriture", fichier);
	   break;
	   }
	if (buf_stat.st_size!=0L) {	/* fichier taille > 0 */
	    up_pop_widget(confirm_valide_wt, confirm_valide_wt, pop_confirm_wt,
				       confirm_wt, "Attention", 
				       "Voulez-vous effacer ce fichier ?", "n");
	    break;
	    }
	}
    else {
	if (errno!=ENOENT) {	/* erreur autre que fichier inexistant */
	    show_error('6', "Erreur de test du fichier %s", fichier);
	    break;
	    }
	}	    /* OK on peut continuer */
case	'n':	    /* confirme ecrasement */
    if ((save_file=open_file(fichier, O_RDWR|O_CREAT|O_TRUNC, 0666))<0)
	break;
    how_file_open='w';
    get_file_stat(save_file);
    set_marker(marker_wt);
    change_sensitive(True);
    break;
case	'r':	/* read a page */
    {
    int	pages;
    char	buf[7];
    int		res;
    int		cancel;
    int		j, c;
    extern int	nbr_cols;
    /*
    unsigned char	car[L_VIDEOTEX+2][H_VIDEOTEX][2];
    t_attribut	attrib[L_VIDEOTEX+2][H_VIDEOTEX];
    */

    cancel=0;
    if (!*str) return;
    strncpy(pages_name, str, 256);
    if ((pages=open(pages_name, O_RDONLY))<0) {
	show_error('6', "Erreur d'ouverture de la page %s", pages_name);
	break;
	}
    if ((res=read(pages, buf, 7))!=7) {
	if (res<0) {
	  show_error('4', "erreur d'acces au fichier `page' %s", pages_name);
	  close(pages);
	  break;
	  }
	show_info('8', "le fichier `page' %s est endommage", pages_name);
	close(pages);
	break;
	};
    if(!strncmp("@*%_1s", buf, 6)) {	/* minitel version 1.4.x */
	if (load_old(buf, pages, pages_name)<0)
	    cancel=1;
	}
    else {
      if(!strncmp("@*%_15", buf, 6)) {	/* minitel version 1.5.x */
	do {
	  res=read(pages, plan_car, sizeof(plan_car));
	  if (res<0) {
	    cancel=1;
	    show_error('4', "erreur lors de la lecture du fichier `page' %s",
			    pages_name);
	    break;
	    }
	  if (res!=sizeof(plan_car)) {
	    show_info('4', "Le fichier `page' %s est endommage\n", pages_name);
	    cancel=1;
	    break;
	    }
		
	  res=read(pages, plan_attrib,sizeof(plan_attrib));
	  if (res<0) {
	    cancel=1;
	    show_error('4', "erreur lors de la lecture du fichier `page' %s",
			    pages_name);
	    break;
	    }
	  if (res!=sizeof(plan_attrib)) {
	    show_info('4', "Le fichier `page' %s est endommage\n", pages_name);
	    cancel=1;
	    break;
	    }
	  if (buf[6] & 0x2 ) {
	    int	j, c;

	    res=read(pages, gbis_c, sizeof(gbis_c));
	    if (res<0) {
	      cancel=1;
	      show_error('4', "erreur lors de la lecture du fichier `page' %s",
			      pages_name);
	      break;
	      }
	    if (res!=sizeof(gbis_c)) {
	      show_info('4', "Le fichier `page' %s est endommage\n",
			      pages_name);
	      cancel=1;
	      break;
	      }
	    for (j=0; j<2; j++) for(c=0; c<94; c++)
		drcs_define(c+'!', j, &gbis_c[j][c][0], 1);
	    }
	  if (buf[6] & 0x4 ) {
	      off_t	pos;
	      FILE	*fpages;

	      pos = lseek(pages, 0L, SEEK_CUR);
	      close(pages);
	      if ((fpages=fopen(pages_name, "r"))==NULL) {
		  show_info('8', "le fichier `page' %s est endommage",
				 pages_name);
		  cancel=1;
		  break;
		  }
	      if (fseek(fpages, (long)pos, 0)) {
		  show_info('4', "le fichier `page' %s a change de taille pendant la lecture !", pages_name);
		  fclose(fpages);
		  cancel=1;
		  break;
		  }
		  /*
	      while ((c2=getc(fpages))!=EOF)
		ext_jpeg((unsigned char)c2);
		*/
	      if (!alloc_jpeg_ctx()) {	/* no error */
		(void)jdmain(0, nbr_cols, 1, 0, (nbr_cols<24), 1,
				jpeg_px, jpeg_gc, dpy, car_larg/8,
				fpages, 1, 0, jpeg_pixels);
		}
	      fclose(fpages);
	      }
	  } while (0);
	}
      else {
	show_info('8', "%s n'est pas un fichier `page'", pages_name);
	close(pages);
	break;
	}
      }
    close(pages);
    if (cancel) {
	static unsigned char buf[10]={0,0,0,0,0, 0,0,0,0,0};

	for (j=0; j<2; j++) for(c=0; c<94; c++)
	    drcs_define(c+'!', j, buf, 1);
	clr_scr();
	}
    else {
	w_update_zone(1,0, L_VIDEOTEX, H_VIDEOTEX);
	}
    }
    break;
case	'w':	/* write a page */
    { int	pages;
    int	i,j;
    unsigned char	flag=0x1;
    extern int	nbr_cols;

    if (!*str) return;
    strncpy(pages_name, str, 256);
    if ((pages=open(pages_name, O_WRONLY|O_CREAT|O_TRUNC, 0666))<0) {
	show_error('6', "Erreur d'ouverture de la page %s", pages_name);
	break;
	}
    flag=0;
    for(j=0; j<H_VIDEOTEX && !(flag==0x6); j++)
	for(i=1; i<L_VIDEOTEX && !(flag==0x6); i++) {
	    if (IS_BIS(plan_attrib[i][j].jeu))
		flag|=0x2;
	    if (plan_attrib[i][j].jeu & JEU_JPEG)
		flag|=0x4;
	    }
    write(pages, "@*%_15", 6);
    write(pages, (char *)&flag, 1);
    write(pages, plan_car, sizeof(plan_car));
    write(pages, plan_attrib, sizeof(plan_attrib));
    if (flag & 0x2)
	write(pages, gbis_c, sizeof(gbis_c));
    if (flag & 0x4 && jpeg_px != None) {
	FILE	*fpages;

	if ((fpages = fdopen(pages, "a+")) == NULL) {
	  show_info('6', "Erreur d'ajout du font jpeg a %s", pages_name);
	  }
	else {
	  jcmain(0, nbr_cols, -1, -1, 0, -1, jpeg_px, jpeg_gc, dpy, car_larg/8,
		    fpages, 0, 0, L_VIDEOTEX, H_VIDEOTEX, jpeg_pixels);
	  fclose(fpages);
	  }
	}
    close(pages);
    }
    break;
case 'C': 	/* clear end of file */
    if (save_file<0)
	return;
    how_file_open='w';
    if (ftruncate(save_file, posit_in_file)<0)
	show_error('5', "Erreur de tronquage");
    get_file_stat(save_file);
    set_marker(marker_wt);
    break;;
case 'e':	/* ecrase ?? */
    how_file_open='w';
    XawToggleSetCurrent(stop_wt, player_switch[PLAYER_REC]);
    player_button(rec_wt, "R", NULL);
    break;
case 'W':	/* Passwd */
    if (!*pass) deconnexion();
    pass[31]='\0';
    strcpy(user_pass, pass);
    send_passwd(pass);
    break;
default:
    fprintf(stderr,"Unknow read_valide %s\n", code);
    break;
    }
}

/*
**	Will popup a window to ask user&password.
*/

#ifdef M_USE_PROTOS
void w_ask_pass  (char *prompt)
#else
void	w_ask_pass(prompt)
char	*prompt;
#endif
{
up_pop_widget(pass_valide_wt, pass_valide_wt, pop_pass_wt, pass_wt,
			   prompt, user_pass, "W");
}

/*
**	Callback for control of player/recorder in player widget.
*/

#ifdef M_USE_PROTOS
void player_button  (Widget w, char *code, caddr_t call_data)
#else
void	player_button(w, code, call_data)
Widget w;
char *code;
caddr_t call_data;
#endif
{
int	n;
Arg	args[5];

if (save_file<0) {
    switch  (*code) {
    case  'R':
	XawToggleSetCurrent(stop_wt, player_switch[PLAYER_STOP]);
	up_pop_read(w, "Nom du fichier d'enregistrement", fichier, "N",
		       "* 14 *", 1);
	return;
    case  'P':
	XawToggleSetCurrent(stop_wt, player_switch[PLAYER_STOP]);
	up_pop_read(w, "Fichier :", fichier, "L", "* 14 *", 1);
	return;
    default: return;
	}
    }

switch(*code) {
    case  'C':	/* Clear en of file */
	up_pop_widget(confirm_valide_wt, confirm_valide_wt, pop_confirm_wt,
				   confirm_wt, "Attention", 
				   "Voulez-vous effacer la fin ?", "C");
	break;
    case 's':	/* Stop at page */
	n=0;
	XtSetArg (args[n], XtNstate, &stop_at_page); n++;
	XtGetValues (w, args, n);
	break;
    case 'S':	/* Stop */
	switch (player_mode) {
	case 'P':
	    /*
	    if (file_id) XtRemoveInput(file_id);
	    file_id=NULL;
	    */
	    player_mode='S';
	    set_input_from_file();
	    set_marker(marker_wt);
	    break;
	case 'S':
	case 'R':
	    break;
	    }
	player_mode='S';
	break;
    case 'D':	/* Set Begin */
	set_posit_in_file(save_file, 0, SEEK_SET);
	break;
    case 'F':	/* Set End */
	set_posit_in_file(save_file, 0, SEEK_END);
	break;
    case 'P':	/* Play */
	switch (player_mode) {
	case 'P':
	case 'R':
	    break;
	case 'S':
	    player_mode='P';
	    set_input_from_file();
	/*
	    file_id=XtAddInput(save_file, XtInputReadMask, w_wait_for_input,
					  NULL);
	*/
	    if (should_ff_at_play) {
		/*insert_videotex("\014");*/	/* FF */
		myylex("\014",1);	/* FF */
		should_ff_at_play=0;
		}
	    break;
	    }
	break;
    case 'R':	/* Record */
	switch (player_mode) {
	case 'P':
	    XawToggleSetCurrent(stop_wt, player_switch[PLAYER_STOP]);
	    break;
	case 'R':
	    break;
	case 'S':
	    if (how_file_open=='w')
		player_mode='R';
	    else {
		XawToggleSetCurrent(stop_wt, player_switch[PLAYER_STOP]);
		up_pop_widget(confirm_valide_wt, confirm_valide_wt,
				   pop_confirm_wt,
				   confirm_wt, "Attention", 
				   "Voulez-vous ecraser le fichier ?", "e");
		}
	    break;
	    }
	break;
    case 'f':	/* Forward */
	set_posit_in_file(save_file, 20, SEEK_CUR);
	break;
    case 'r':	/* Rewind */
	set_posit_in_file(save_file, -20, SEEK_CUR);
	break;
    case 'p':	/* Step by Step */
	switch (player_mode) {
	case 'R':
	    break;
	case 'P':
	    player_mode='S';
	    set_input_from_file();
	    set_marker(marker_wt);
	    XawToggleSetCurrent(stop_wt, player_switch[PLAYER_STOP]);
	    /*
	    if (file_id) XtRemoveInput(file_id);
	    file_id=NULL;
	    */
	case 'S':
	    {char	buf[2];

	    if (read(save_file, buf, 1)<=0)
		w_stop_file();
	    else {
		posit_in_file++;
		set_marker(marker_wt);
		buf[1]='\0';
		insert_videotex(buf);
		}
	    }
	    player_mode='S';
	    break;
	    }
	break;
default:
    fprintf(stderr, "unknow player button <%s>\n", code);
    }
}

/*
**	Sensitive or unsensitive player buttons following "flag". 
*/

#ifdef M_USE_PROTOS
void change_sensitive  (int flag)
#else
void	change_sensitive(flag)
int	flag;
#endif
{
static Arg	args[2];
int	n;

if (pop_player_wt==NULL) return;

n=0;
XtSetArg(args[n], XtNsensitive, flag); n++;
XtSetValues (fullrew_wt, args, n);
XtSetValues (fullff_wt, args, n);
XtSetValues (rew_wt, args, n);
XtSetValues (ff_wt, args, n);
XtSetValues (step_wt, args, n);
XtSetValues (marker_wt, args, n);

n=0;
if (flag==False) {
    XtSetArg(args[n], XtNsensitive, False); n++;
    }
else {
    if (how_file_mode & S_IWUSR) {
	XtSetArg(args[n], XtNsensitive, True); n++;
	}
    else {
	XtSetArg(args[n], XtNsensitive, False); n++;
	}
    }
XtSetValues (clear_end_of_file_wt, args, n);

n=0;
if (flag==False) {
    XtSetArg(args[n], XtNsensitive, True); n++;
    }
else {
    if (how_file_mode & S_IWUSR) {
	XtSetArg(args[n], XtNsensitive, True); n++;
	}
    else {
	XtSetArg(args[n], XtNsensitive, False); n++;
	}
    }
XtSetValues (rec_wt, args, n);

}

/*
**	Stop the played file if any.
*/

#ifdef M_USE_PROTOS
void w_stop_file  (void)
#else
void	w_stop_file()
#endif
{
if (save_file<0) return;

switch (player_mode) {
case 'P':
    player_mode='S';
    set_input_from_file();
    /*
    if (file_id) XtRemoveInput(file_id);
    file_id=NULL;
    */
    break;
case 'S':
case 'R':
    break;
    }
player_mode='S';
XawToggleSetCurrent(stop_wt, player_switch[PLAYER_STOP]);
}

/*
**	Update the scrollbar of file status player following some var.
*/

#ifdef M_USE_PROTOS
void set_marker  (Widget w)
#else
void	set_marker(w)
Widget	w;
#endif
{
Dimension	larg;
Dimension	thumb;
float	pos;
float	shown;
Arg	args[2];
int	n;
static char	buf[10];

if (!w) return;
if (total_file_length<=0) {
    shown=1.0;
    pos=0.0;
    XawScrollbarSetThumb(w, pos, shown);
    n=0;
    XtSetArg (args[n], XtNlabel, "------"); n++;
    if (counter_wt)
      XtSetValues (counter_wt, args, n);
    return;
    }

n=0;
XtSetArg (args[n], XtNwidth, &larg); n++;
XtSetArg (args[n], XtNminimumThumb, &thumb); n++;
XtGetValues (w, args, n);

shown= (float)(2000)/(float)(total_file_length);
if (shown>0.9)
    shown=0.9;
if ((shown*larg)<thumb)
    shown=(float)(thumb)/(float)(larg);
pos=((float)(posit_in_file)/(float)(total_file_length))*(1.0-shown);

XawScrollbarSetThumb(w, pos, shown);

sprintf(buf, "%6d", posit_in_file);
n=0;
XtSetArg (args[n], XtNlabel, buf); n++;
if (counter_wt)
  XtSetValues (counter_wt, args, n);
}

/*
**	Update var and file_name widget of player following "fd"
*/

#ifdef M_USE_PROTOS
void get_file_stat  (int fd)
#else
void	get_file_stat(fd)
int	fd;
#endif
{
static struct stat	buf;
Arg	args[2];
int	n;

if (fd<0) {
    n=0;
    XtSetArg (args[n], XtNlabel, "No File"); n++;
    if (file_name_wt) {
      XtSetValues (file_name_wt, args, n);
      }
    how_file_mode=0L;
    total_file_length=0;
    posit_in_file=0;
    return;
    }

n=0;
XtSetArg (args[n], XtNlabel, fichier); n++;
if (file_name_wt) {
  XtSetValues (file_name_wt, args, n);
  }
if (fstat(fd, &buf)<0) {
    perror("lstat ");
    return;
    }

total_file_length=buf.st_size;
if ((posit_in_file=lseek(fd, 0, SEEK_CUR))<0)
    posit_in_file=0;

how_file_mode=buf.st_mode;

}

/*
**	Change position in played file. Update player status widgets
*/

#ifdef M_USE_PROTOS
void set_posit_in_file  (int fd, off_t offs, int whence)
#else
void	set_posit_in_file(fd, offs, whence)
int	fd;
off_t	offs;
int	whence;
#endif
{

if ((posit_in_file=lseek(fd, offs, whence))<0)
    posit_in_file=0;

if (posit_in_file>total_file_length) {
    posit_in_file=total_file_length;
    lseek(fd, posit_in_file, SEEK_SET);
    }

set_marker(marker_wt);
}

/*
**	Callback for scrollbar in player. Will update position in file
**	following scrollbar.
*/

#ifdef M_USE_PROTOS
void scrollbar_proc  (Widget w, char *code, XtPointer data)
#else
void	scrollbar_proc(w, code, data)
Widget	w;
char	*code;
XtPointer	data;
#endif
{
Arg	args[2];
int		n;
Dimension	larg;
float	pos;
int	delta;

switch (*code) {
case 'j':
    pos= *(float*)data;
    set_posit_in_file(save_file, (off_t)(total_file_length*pos), SEEK_SET);
    break;
case 's':
    delta=(int)data;
    n=0;
    XtSetArg (args[n], XtNwidth, &larg); n++;
    XtGetValues (w, args, n);
    set_posit_in_file(save_file,
		      (off_t)((float)total_file_length*(float)delta
			      /(float)larg),
		      SEEK_CUR);
    break;
case 'm':
    pos= *(float*)data;
    replay_speed = '0' + pos*10.0;
    w_update_control(UPD_CTL_RPLSPD);
    break;
case 'c':
    delta=(int)data;
    n=0;
    XtSetArg (args[n], XtNwidth, &larg); n++;
    XtGetValues (w, args, n);
    replay_speed -= (delta<0.0)?(-1):1;
    w_update_control(UPD_CTL_RPLSPD);
    break;

    }
}


/*
**	Popup the asking widget for phone number.
*/

#ifdef M_USE_PROTOS
void ask_for_dial  (void)
#else
void	ask_for_dial()
#endif
{
up_pop_read(ecran_wt, "Numero :", numero, "M", "* 5 *", 0);
}

/*
**	Test permission of file "fp" for read/write/execute. Return a bitmap
**	with 1 if executable, 0x2 if writable and 0x4 if readable.
*/

#ifdef M_USE_PROTOS
int get_file_perm  (char *fp)
#else
int	get_file_perm(fp)
char	*fp;
#endif
{
static struct stat	buf;
int	perm;

perm=0;

if (!*fp) return (perm);

if (lstat(fp, &buf)<0) {
    show_error('7', "Erreur d'acces au fichier %s", fp);
    return (perm);
    }

if (geteuid()==buf.st_uid)
    perm |= (((buf.st_mode & S_IXUSR)?1:0)
	     | ((buf.st_mode & S_IWUSR)?2:0)
	     | ((buf.st_mode & S_IRUSR)?4:0));
else if (getegid()==buf.st_gid)
    perm |= (((buf.st_mode & S_IXGRP)?1:0)
	     | ((buf.st_mode & S_IWGRP)?2:0)
	     | ((buf.st_mode & S_IRGRP)?4:0));

return ((perm) | ((buf.st_mode & S_IXOTH)?1:0)
	| ((buf.st_mode & S_IWOTH)?2:0) 
	| ((buf.st_mode & S_IROTH)?4:0));
}


/*
**	To be put in Action table. To be put in translations table. Will be
**	call on button event. Select the word under the cursor. If word is
**	name of minitel special key or an abreviation (Somm.), it will send
**	the byte sequence sorresponding. If arg of function call then will
**	send it also as text. All this sequences are send in kbd stream of
**	minitel.
*/

#ifdef M_USE_PROTOS
void click_word  (Widget w, XButtonEvent *event, String *seq, Cardinal *len_of_seq)
#else
void	click_word(w, event, seq, len_of_seq)
Widget w;
XButtonEvent	*event;	
String	 	*seq;
Cardinal	*len_of_seq;
#endif
{
int	x,y,was_x;
int	i,j,len;
int	first, last;
char	word[L_VIDEOTEX];
t_attribut	atr;
int	digit_flag;
int	point_flag;

#define CAR_SIZE(atr)	(((atr).taille & Double_largeur)?2:1)
if (status_minitel()<ST_CONNECT) return;	/* only when connected */

x=event->x/car_larg+1;
y=event->y/car_haut;
if (x>L_VIDEOTEX) x=L_VIDEOTEX;
if (y>=H_VIDEOTEX) y=H_VIDEOTEX-1;

atr=plan_attrib[x][y];
if (atr.jeu==1 || (atr.jeu==2 && plan_car[x][y][1]==' ')) return;/* only text */

was_x=x;
if (atr.partie & PART_GAUCHE)	/* put end of double wide */
    x=was_x+1;

digit_flag=isdigit(plan_car[x][y][0]);
j=x;
for (first=x-CAR_SIZE(atr); first>=1; first-=CAR_SIZE(plan_attrib[first][y]))
    if (!check_attrib(&atr, first, y, digit_flag)) { /*find begin of word*/
	break;
	}
    else j=first;
first=j;

if (plan_attrib[first][y].partie & PART_DROITE)	/*put at begin of double wide*/
    first--;

if (atr.partie & PART_DROITE)	/* put at begin of double wide */
    x=was_x-1;
j=x;
point_flag=(plan_car[x+CAR_SIZE(plan_attrib[x][y])][y][0]=='.');
for (last=x+CAR_SIZE(atr);
     last<=L_VIDEOTEX;
     last+=CAR_SIZE(plan_attrib[last][y]))
    if (!check_attrib(&atr, last, y, digit_flag)) {
	break;
	}
    else {
	j=last;
	point_flag=(plan_car[last+CAR_SIZE(plan_attrib[last][y])][y][0]=='.');
	}
last=j;
	
for (j=0,i=first; i<=last; j++,i+=CAR_SIZE(plan_attrib[i][y]))	/* copy word */
    word[j]=toupper(plan_car[i][y][0]);
word[j]='\0';

if (!(len=j)) return;	/* if empty string then return */

/*if (!strcmp(word, touches[i].nom)) *//* if it is a defined special key */

for (i=0; i<number_of_touches; i++) {	/* for all special keys */
	/* look where too word are different null end also */
    for (j=0; j<(len+1) && touches[i].nom[j]==word[j] ; j++);
	/* if we reach end of two words the ok */
    if (j==(len+1)) {
	write_from(0x51, touches[i].seq, strlen(touches[i].seq));
	return;
	}
    else /* else if we have more than 4 letter and we have reach end of word
	    end the last letter was a point then it a abrevation */
	if (j>=4 && word[j]=='\0' && point_flag) {
	    write_from(0x51, touches[i].seq, strlen(touches[i].seq));
	    return;
	}
    }
/* if not special key then send word */
write_from(0x51, word, strlen(word));
if (seq)
    write_from(0x51, (char *)seq, strlen((char *)seq));
		    /* put the argument string */
}


/*
**	Delete a service list. "which" -1 for total delete, n for n.
*/

#ifdef M_USE_PROTOS
void w_del_service  (int which)
#else
void	w_del_service(which)
int	which;
#endif
{
int	start, stop;
int	p;
Arg	args[5];
int	n;

if (which>=nbr_service) return;

start=(which<0)?0:which;
stop=(which<0)?nbr_service:(start+1);

if (stop<nbr_service) {		/* correction of position */
    n=0;
    XtSetArg(args[n], XtNfromVert,
		      start==0?quit_serv_wt:sel_svc[start-1].button_wt); n++;
    XtSetValues(sel_svc[stop].button_wt, args, n);
    }

for (p=start; p<stop; p++) {
    XtDestroyWidget(sel_svc[p].button_wt);
    free(sel_svc[p].menu_name);
    }

bcopy((char *)&sel_svc[stop], (char *)&sel_svc[start],
      sizeof(*sel_svc)*(nbr_service-stop));

if (nbr_service==0) {
    n=0;
    XtSetArg(args[n], XtNfromHoriz, quit_serv_wt); n++;
    if (empty_svc_wt) XtDestroyWidget(empty_svc_wt);
    empty_svc_wt=XtCreateManagedWidget(PAS_SVC, labelWidgetClass, service_wt,
					  args, n);
    }
}


/*
**	Update the service list. "which" -2 for refresh, -1 for total update 
**	and n for update n.
*/

#ifdef M_USE_PROTOS
void w_set_service  (int which)
#else
void	w_set_service(which)
int	which;
#endif
{
t_service_elm	*ptr;
int	i, start, stop;
int	p;
char	*s;
Arg	args[5];
int	n;
Widget	w, menu_wt;

if (which<(-1)) {
    if (which<(-10)) {
	XtPopdown(pop_service_wt);
	}
    else if (nbr_service<=0) {
	if (nbr_service==0) {
	    s=PAS_SVC;
	    }
	else s=RECHERCHE_SVC;
	n=0;
	XtSetArg(args[n], XtNfromVert, quit_serv_wt); n++;
	if (empty_svc_wt) XtDestroyWidget(empty_svc_wt);
	empty_svc_wt=XtCreateManagedWidget(s, labelWidgetClass, service_wt,
					      args, n);
	}
    return;
    }


if (which< -1 || which>=NBRMAXSVC) return;

if (nbr_service==0 && which==0) {	/* First service */
    if (empty_svc_wt) XtDestroyWidget(empty_svc_wt);
    empty_svc_wt=NULL;
    }

start=(which<0)?0:which;
stop=(which<0)?nbr_service:(start+1);

for (p=start; p<stop; p++) {
    int	ns;

    sprintf(sel_svc[p].button_name, "%s @ %s",
	    service_root[p].nom, service_root[p].host);
    /*fprintf(stderr,"Menu <%s>\n",sel_svc[p].button_name);*/
    if (p>=nbr_service)
	if (!(sel_svc[p].menu_name=(char *)malloc(sizeof(char)*10))) {
	    perror("Malloc service menu entry ");
	    exit(120);
	    }
    sprintf(sel_svc[p].menu_name, "svc%d", service_counter++);
    for (i=0; i< NBR_MAX_SVC_ENTRY; i++) sel_svc[p].choix[i]=i;
    n=0;
    XtSetArg(args[n], XtNmenuName, sel_svc[p].menu_name); n++;

    if (p>=nbr_service) {
	XtSetArg(args[n], XtNleftBitmap, pop_menu_px); n++;
	/*
	XtSetArg(args[n], XtNfromVert,
			  p==0?quit_serv_wt:sel_svc[p-1].button_wt); n++;
	*/
	w=sel_svc[p].button_wt=XtCreateWidget(sel_svc[p].button_name,
						     menuButtonWidgetClass,
						    service_view, args, n);
	}
    else {
	XtUnmanageChild(w=sel_svc[p].button_wt);
	XtSetArg(args[n], XtNlabel, sel_svc[p].button_name); n++;
	XtSetValues(w, args, n);
	XtDestroyWidget(sel_svc[p].menu_wt);
	}
    n=0;
    menu_wt=sel_svc[p].menu_wt=XtCreatePopupShell(sel_svc[p].menu_name,
						simpleMenuWidgetClass,
						w, args, n);
    ns=service_root[p].info[1];
						/* nbr line + title */
    for (i=1,ptr=service_root[p].first;
	 ptr && i<NBR_MAX_SVC_ENTRY;
	 ptr=ptr->next,i++) {
	char	name[20];
	sprintf(name, "service_entry %d", i);

	n=0;
	XtSetArg(args[n], XtNlabel, ptr->nom); n++;
	w=XtCreateManagedWidget(name, smeBSBObjectClass, menu_wt, args, n);
	XtAddCallback(w, XtNcallback, (XtCallbackProc)w_select_service,
			 (caddr_t)ptr);
	/*fprintf(stderr,"-[%s]\n",ptr->nom);*/
	
	}
    XtManageChild(sel_svc[p].button_wt);
    }
}

/*
**	Select service by its name.
*/

#ifdef M_USE_PROTOS
void w_select_service_nom  (Widget w, XButtonEvent *event, String *seq, Cardinal *len_of_seq)
#else
void	w_select_service_nom(w, event, seq, len_of_seq)
Widget w;
XButtonEvent	*event;	
String	 *seq;
Cardinal	*len_of_seq;
#endif
{
/* TODO: Will perheaps be used for select service by name */
}

/*
**	CAllback for simple menu widget. Select a service in simple menu by its
**	position (number in widget name of Sme) and addr of entry.
**	Put name of service on line 0 of minitel. Call select_service().
*/

void select_service  M_DEC_PROTO ((t_service *svc));

#ifdef M_USE_PROTOS
void w_select_service  (Widget w, t_service_elm *code)
#else
void	w_select_service(w, code)
Widget w;
t_service_elm	*code;
#endif
{
int	choix;
char	choix_char[4];
int	i;
int	which;
Widget	SM_wt;
t_service	choice;

insert_videotex("\037@A \022h\r->S");
if (nbr_service<1) {
    insert_videotex("Pas de service propose.\n");
    return;
    }
sscanf(XtName(w), "%*s %d", &choix);
sscanf(XtName(w), "%*s %s", choix_char);
SM_wt=XtParent(w);
for (i=0; i<nbr_service; i++)
    if (sel_svc[i].menu_wt == SM_wt) {
	which=i;
	break;
	}
if (i==nbr_service) {
    fprintf(stderr, "Inter Error: Inconsistance de la liste des services\n");
    return;
    }
insert_videotex(choix_char);
insert_videotex(",");
#ifdef FULL_INFO
insert_videotex(sel_svc[which].button_name);	/* name of service */
#else
insert_videotex(service_root[which].host);
#endif
insert_videotex("/");
insert_videotex(code->nom);
insert_videotex("\n");
bcopy((char *)&service_root[which], (char *)&choice, sizeof(choice));
choice.info[1]=choix;
select_service(&choice);
XtPopdown(pop_service_wt);

}


/*
**	Callback for rescan servernames in Control Panel. To be call by Timeout.
**      Rearme Timeout.
*/

#ifdef M_USE_PROTOS
void rescan_servers  (void)
#else
void	rescan_servers()
#endif
{

if (status_minitel()>=ST_WAIT) {	/* if connected retry in 1 min */
    (void)XtAddTimeOut(60000L, (XtTimerCallbackProc)rescan_servers, NULL);
    return;
    }
free_servers(SVRALL);
add_servers(SVRALL, server_name);
(void)XtAddTimeOut(300000L, (XtTimerCallbackProc)rescan_servers, NULL);
}

/*
**	Callback for toggle and text widgets in control panel.
*/

#ifdef M_USE_PROTOS
void control_act  (Widget w, char *code, caddr_t call_data)
#else
void	control_act(w, code, call_data)
Widget w;
char *code;
caddr_t call_data;
#endif
{

switch (*code) {
case 'i':
case '1':
case '2':
case 'o':
    break;
case 'R':	/* return in server list text widget */
    if (status_minitel()>=ST_WAIT) break;
    deconnexion();
    free_servers(SVRALL);
    add_servers(SVRALL, server_name);
    break;
case 's':
    server_has_change=1;
    break;
case 'u':
    if (user_level!=0 && !isdigit(user_level)) {
	user_level='0';
	w_update_control(UPD_CTL_USRLVL);
	}
case 'p':
    if (replay_speed!=0 && !isdigit(replay_speed)) {
	replay_speed='9';
	}
    if (isdigit(replay_speed))
	w_update_control(UPD_CTL_RPLSPD);
    break;
default:
    fprintf(stderr,"unknow control button <%s>\n",code);
    }
}

/*
**	To be put in Acion table. Call from translation table on button event.
*/

#ifdef M_USE_PROTOS
void control_notify  (Widget w, XButtonEvent *event, String *code, Cardinal *len_of_seq)
#else
void	control_notify(w, event, code, len_of_seq)
Widget w;
XButtonEvent	*event;	
String	 	*code;
Cardinal	*len_of_seq;
#endif
{
Arg	args[5];
int	n;
Boolean	toggle_state;

n=0;
XtSetArg (args[n], XtNstate, &toggle_state); n++;
XtGetValues (w, args, n);
if (toggle_state==True)
    toggle_state=1;
else
    toggle_state=0;

switch (**code) {
case 'h':
    smooth_in=toggle_state;
    break;
case 'c':
    if (toggle_state) {
	clavier_status |= CLA_ETEN;
	w_update_c0();
	}
    else {
	clavier_status &= ~CLA_ETEN;
	XtOverrideTranslations(ecran_wt, nEtend_trans);
	}
    break;
case '0':
    if (toggle_state)
	clavier_status |= CLA_C0;
    else
	clavier_status &= ~(CLA_C0);
    w_update_c0();
    break;
case 'm':
    if (toggle_state)
	multi_status |= MAJMIN;
    else
	multi_status &= ~MAJMIN;
    break;
case 'M':
    masque_ecran= !toggle_state;
    update_zone(ecran_w, 1, 0, L_VIDEOTEX, H_VIDEOTEX);
    break;
case 'r':
    if (toggle_state)
	multi_status |= ROLL;
    else
	multi_status &= ~ROLL;
    break;
case 'x':
    if (toggle_state)
	acquittement |= PADX3_MSK;
    else
	acquittement &= ~PADX3_MSK;
    break;
case 'l':
    fast_scroll= (toggle_state==True)?1:0;
    break;
case 'L': 
    log_popup= toggle_state;
    if (!pop_log_wt) break;
    if (log_popup)
	XtPopup (pop_log_wt, XtGrabNone);
    else
	XtPopdown(pop_log_wt);
    break;
case 'a':
    view_annexe= (toggle_state==True)?1:0;
    if (view_annexe) {
	if (!XtIsManaged(annexe_wt))
	    XtManageChild(annexe_wt);
	}
    else {
	if (XtIsManaged(annexe_wt))
	    XtUnmanageChild(annexe_wt);
	}
    break;
default:
    fprintf(stderr,"unknow control notify <%s>\n", *code);
    }
}

/*
**	Update the control panel for element specify by bitmap "what".
*/

#ifdef M_USE_PROTOS
void w_update_control  (long unsigned int what)
#else
void	w_update_control(what)
unsigned long what;
#endif
{
int	n;
Arg	args[5];
Boolean	toggle_state;

if (what&UPD_CTL_ROM) {
    n=0;
    XtSetArg(args[n], XtNstring, idrom); n++;
    if (rom_value_wt) XtSetValues (rom_value_wt, args, n);
    }

if (what&UPD_CTL_RAM1) {
    n=0;
    XtSetArg(args[n], XtNstring, idram1); n++;
    if (ram1_value_wt) XtSetValues (ram1_value_wt, args, n);
    }

if (what&UPD_CTL_RAM2) {
    n=0;
    XtSetArg(args[n], XtNstring, idram2); n++;
    if (ram2_value_wt) XtSetValues (ram2_value_wt, args, n);
    }

if (what&UPD_CTL_SVRNM) {
    n=0;
    XtSetArg(args[n], XtNstring, server_name); n++;
    if (server_value_wt) XtSetValues (server_value_wt, args, n);
    }

if (what&UPD_CTL_USRLVL) {
    n=0;
    XtSetArg(args[n], XtNstring, &user_level); n++;
    if (user_level_value_wt) XtSetValues (user_level_value_wt, args, n);
    }

if (what&UPD_CTL_INISTR) {
    n=0;
    XtSetArg(args[n], XtNstring, init_string); n++;
    if (init_str_value_wt) XtSetValues (init_str_value_wt, args, n);
    }

if (what&UPD_CTL_RPLSPD) {
    float	pos;

    if (replay_speed>'9') replay_speed='9';
    else if (replay_speed<'0') replay_speed='0';
    n=0;
    XtSetArg(args[n], XtNstring, &replay_speed); n++;
    if (replay_speed_value_wt) XtSetValues (replay_speed_value_wt, args, n);
    if (speed_index_wt) {
      pos=((float)(replay_speed-'0')/10.0);
      XawScrollbarSetThumb(speed_index_wt, pos, 0.1);
      }
    set_input_from_file();
    }

if (what&UPD_CTL_SMOOTH) {
    toggle_state=(smooth_in)?True:False;
    n=0;
    XtSetArg(args[n], XtNstate, toggle_state); n++;
    if (smooth_value_wt) XtSetValues (smooth_value_wt, args, n);
    }

if (what&UPD_CTL_CLAETD) {
    toggle_state=(clavier_status & CLA_ETEN)?True:False;
    n=0;
    XtSetArg(args[n], XtNstate, toggle_state); n++;
    if (clav_etend_value_wt) XtSetValues (clav_etend_value_wt, args, n);
    }

if (what&UPD_CTL_CLAC0) {
    toggle_state=(clavier_status & CLA_C0)?True:False;
    n=0;
    XtSetArg(args[n], XtNstate, toggle_state); n++;
    if (c0_value_wt) XtSetValues (c0_value_wt, args, n);
    w_update_c0();
    }

if (what&UPD_CTL_MAJMIN) {
    toggle_state=(multi_status & MAJMIN)?True:False;
    n=0;
    XtSetArg(args[n], XtNstate, toggle_state); n++;
    if (min_maj_value_wt) XtSetValues (min_maj_value_wt, args, n);
    }

if (what&UPD_CTL_MSK) {
    toggle_state=(!masque_ecran)?True:False;
    n=0;
    XtSetArg(args[n], XtNstate, toggle_state); n++;
    if (masque_value_wt) XtSetValues (masque_value_wt, args, n);
    if (ecran_w) update_zone(ecran_w, 1, 0, L_VIDEOTEX, H_VIDEOTEX);
    }

if (what&UPD_CTL_ROLL) {
    toggle_state=(multi_status & ROLL)?True:False;
    n=0;
    XtSetArg(args[n], XtNstate, toggle_state); n++;
    if (rouleau_value_wt) XtSetValues (rouleau_value_wt, args, n);
    }

if (what&UPD_CTL_PADX3) {
    toggle_state=(acquittement & PADX3_MSK)?True:False;
    n=0;
    XtSetArg(args[n], XtNstate, toggle_state); n++;
    if (pad_x3_value_wt) XtSetValues (pad_x3_value_wt, args, n);
    }

if (what&UPD_CTL_FSCROL) {
    toggle_state=(fast_scroll)?True:False;
    n=0;
    XtSetArg(args[n], XtNstate, toggle_state); n++;
    if (scroll_value_wt) XtSetValues (scroll_value_wt, args, n);
    }

if (what&UPD_CTL_LOGUP && log_value_wt && pop_log_wt) {
    toggle_state=(log_popup)?True:False;
    if (toggle_state==True)
	XtPopup (pop_log_wt, XtGrabNone);
    else
	XtPopdown(pop_log_wt);
    n=0;
    XtSetArg(args[n], XtNstate, toggle_state); n++;
    XtSetValues (log_value_wt, args, n);
    }

if (what&UPD_CTL_ANNEXE) {
    if (annexe_wt) {
	if (view_annexe) {
	    toggle_state=True;
	    if (!XtIsManaged(annexe_wt))
		XtManageChild(annexe_wt);
	    }
	else {
	    toggle_state=False;
	    if (XtIsManaged(annexe_wt))
		XtUnmanageChild(annexe_wt);
	    }
	}

    n=0;
    XtSetArg(args[n], XtNstate, toggle_state); n++;
    if (annexe_value_wt) XtSetValues (annexe_value_wt, args, n);
    }

}

/*
**	Update translation table of ecran widget about cursor keys.
*/
#ifdef M_USE_PROTOS
void w_update_c0  (void)
#else
void	w_update_c0()
#endif
{
if (!(clavier_status & CLA_ETEN)) {
    if (nEtend_trans && ecran_wt)
	XtOverrideTranslations(ecran_wt, nEtend_trans);
    return;
    }

if (clavier_status & CLA_C0) {
    if (C0_trans && ecran_wt)
	XtOverrideTranslations(ecran_wt, C0_trans);
    }
else {
    if (nC0_trans && ecran_wt)
	XtOverrideTranslations(ecran_wt, nC0_trans);
    }
}

static char	*C0_tbl[] = {
	"\013",		"",		"",
	"\012",		"",		"",
	"\010",		"",		"\177",
	"\011",		"",		"",
	"\015",		"\036",		"\014",
	};

static char	*nC0_tbl[] = {
	"\033[A",	"\033[M",	"",
	"\033[B",	"\033[L",	"",
	"\033[D",	"\033[P",	"\177",
	"\033[C",	"\033[4h",	"\033[4l",
	"\015",		"\033[H",	"\033[2J",
	};

static char	*nEtend_tbl[] = {
	"",		"",		"",
	"",		"",		"",
	"",		"",		"",
	"",		"",		"",
	"\015",		"\036",		"\014",
	};

#ifdef M_USE_PROTOS
void annexe_button  (Widget w, XEvent *event, String *seq, Cardinal *len)
#else
void	annexe_button(w, event, seq, len)
Widget w;
XEvent	*event;	
String	 *seq;
Cardinal	*len;
#endif
{
int	tbl_entry;
char	*codes;

if (!(*len>0 && seq)) return;
if (!(*seq)) return;

tbl_entry=atoi(*seq);

if (clavier_status & CLA_ETEN) {
    if (clavier_status & CLA_C0)
	codes=C0_tbl[tbl_entry];
    else 
	codes=nC0_tbl[tbl_entry];
    }
else {
    codes=nEtend_tbl[tbl_entry];
    }

	
write_from(0x51, codes, strlen(codes));
}


#ifdef M_USE_PROTOS
void a_telephone  (Widget w, XEvent *event, String *code, Cardinal *len)
#else
void	a_telephone(w, event, code, len)
Widget w;
XEvent	*event;	
String	 *code;
Cardinal	*len;
#endif
{
if (!(*len>0 && code)) return;
if (!(*code)) return;
error("a_telephone(%s)\n",*code);
telephone(w, *code, *code);
}

#ifdef M_USE_PROTOS
void a_actionne  (Widget w, XEvent *event, String *code, Cardinal *len)
#else
void	a_actionne(w, event, code, len)
Widget w;
XEvent	*event;	
String	 *code;
Cardinal	*len;
#endif
{
if (!(*len>0 && code)) return;
if (!(*code)) return;
error("actionne(%s)\n",*code);
actionne(w, *code, *code);
}

#ifdef M_USE_PROTOS
void a_pages_dump  (Widget w, XEvent *event, String *code, Cardinal *len)
#else
void	a_pages_dump(w, event, code, len)
Widget w;
XEvent	*event;	
String	 *code;
Cardinal	*len;
#endif
{
if (!(*len>0 && code)) return;
if (!(*code)) return;
error("a_pages_dump(%s)\n",*code);
pages_dump(w, *code, *code);
}

#ifdef M_USE_PROTOS
void a_fonctions  (Widget w, XEvent *event, String *code, Cardinal *len)
#else
void	a_fonctions(w, event, code, len)
Widget w;
XEvent	*event;	
String	 *code;
Cardinal	*len;
#endif
{
if (!(*len>0 && code)) return;
if (!(*code)) return;
error("a_fonctions(%s)\n",*code);
fonctions(w, *code, *code);
}

#ifdef M_USE_PROTOS
void a_plus_act  (Widget w, XEvent *event, String *code, Cardinal *len)
#else
void	a_plus_act(w, event, code, len)
Widget w;
XEvent	*event;	
String	 *code;
Cardinal	*len;
#endif
{
if (!(*len>0 && code)) return;
if (!(*code)) return;
error("a_plus_act(%s)\n",*code);
plus_act(w, *code, *code);
}

#ifdef M_USE_PROTOS
void get_focus  (Widget w, XEvent *event, String *code, Cardinal *len)
#else
void	get_focus(w, event, code, len)
Widget w;
XEvent	*event;	
String	 *code;
Cardinal	*len;
#endif
{
Widget	who_want_wt;
int	i;

#ifdef	ClientX25
Widget	lst[5];

lst[0]=	toplevel;
lst[1]=	pop_player_wt;
lst[2]=	pop_service_wt;
lst[3]=	pop_x25_wt;
lst[4]=	pop_control_wt;
#else
Widget	lst[4];

lst[0]=	toplevel;
lst[1]=	pop_player_wt;
lst[2]=	pop_service_wt;
lst[3]=	pop_control_wt;
#endif


if (!(*len>0 && code)) return;
if (!(*code)) return;
error("get_focus(%s)\n",*code);

who_want_wt=NULL;
for (i=0; i< (sizeof(lst)/sizeof(Widget)); i++) {
  if (lst[i]!=NULL) {
      who_want_wt=XtNameToWidget(lst[i], *code);
      }
  }
if (who_want_wt != NULL) {
    XtSetKeyboardFocus(who_want_wt, w);
    }
}

#ifdef M_USE_PROTOS
void call_callback  (Widget w, XEvent *event, String *code, Cardinal *len)
#else
void	call_callback(w, event, code, len)
Widget w;
XEvent	*event;	
String	 *code;
Cardinal	*len;
#endif
{
if (!(*len>0 && code)) return;
if ((!*code) || (!code[1])) return;
error("call_callback(%s)\n",*code);
XtCallCallbacks(w, *code, code[1]);
}

#ifdef	ClientX25
#ifdef M_USE_PROTOS
void x25_act  (Widget w, char *code, caddr_t call_data)
#else
void	x25_act(w, code, call_data)
Widget w;
char *code;
caddr_t call_data;
#endif
{
int	n;
Arg	args[2];
Widget	wt;

switch(*code) {
case	' ':	/* Connexction X25 */
    XtPopdown(pop_x25_wt);
    if (strlen(adresseX121)<3) return;
    insert_videotex("\037@A \022h\rX25-> ");
    insert_videotex(adresseX121);
    if (*x25_data) {
	insert_videotex("*");
	insert_videotex(x25_data);
	}
    insert_videotex("\n");
    dial_x25(adresseX121, x25_data, x25_passwd, (int)(profile-'1'),
			  (int)(transcode-'A'), 0, 0);
    break;
case	'1':
case	'2':
case	'3':
    profile= *code;
    n=0;
    XtSetArg(args[n], XtNlabel, profile_lst[profile-'1'].nom); n++;
    if (!(wt=XtNameToWidget(x25_wt, "profileButton")))
	fprintf(stderr,"Error when getting profileButton widget id\n");
    else
	XtSetValues (wt, args, n);
    n=0;
    XtSetArg(args[n], XtNpopupOnEntry,
		      XtNameToWidget(profile_pop_wt,
				     profile_lst[profile-'1'].resName)); n++;
    XtSetValues (profile_pop_wt, args, n);
    break;
case	'A':
case	'B':
case	'C':
    transcode= *code;
    n=0;
    XtSetArg(args[n], XtNlabel, transcode_lst[transcode-'A'].nom); n++;
    if (!(wt=XtNameToWidget(x25_wt, "transcodeButton")))
	fprintf(stderr,"Error when getting transcodeButton widget id\n");
    else
	XtSetValues (wt, args, n);
    n=0;
    XtSetArg(args[n], XtNpopupOnEntry,
		      XtNameToWidget(transcode_pop_wt,
				     transcode_lst[transcode-'A'].resName));
    n++;
    XtSetValues (transcode_pop_wt, args, n);
    break;
default:
	break;
    }
}
#endif


#ifdef _ANSI_C_
void w_status_line  (void (*cancel)(), ...)
#else
void	w_status_line(va_alist)
va_dcl
#endif
{
va_list	lst;
char	*fmt;
Arg	args[5];
int	n=0;
static char	msg[256];
#ifdef _ANSI_C_
va_start(lst, cancel);
#else
void	(*cancel)();

va_start(lst);
cancel=(void (*)())va_arg(lst, void *);
#endif
fmt=va_arg(lst, char *);
va_end(lst);

vsprintf(msg, fmt, lst);

n=0;
XtSetArg(args[n], XtNstring, msg); n++;
XtSetValues (status_line_wt, args, n);

XtRemoveAllCallbacks(status_btn_wt, XtNcallback);
if (cancel) {
    XtAddCallback (status_btn_wt, XtNcallback, cancel, (caddr_t) NULL);
    }

n=0;
XtSetArg(args[n], XtNsensitive, (cancel?True:False)); n++;
XtSetValues (status_btn_wt, args, n);
XFlush(dpy);
}


#ifdef _ANSI_C_
void	w_status_error(void (*cancel)(), ...)
#else
void	w_status_error(va_alist)
va_dcl
#endif
{
va_list		args;
static	char	buf[1024];
char	*fmt;
#ifdef _ANSI_C_
va_start(args, cancel);
#else
void	(*cancel)();

va_start(args);
cancel=(void (*)())va_arg(args, void *);
#endif

fmt=va_arg(args, char *);
va_end(args);

vsprintf(buf, fmt, args);

if (errno<sys_nerr) {
    strcat(buf, " : ");
    strcat(buf, sys_errlist[errno]);
    }
w_status_line(cancel, buf);
XFlush(dpy);
}


#ifdef M_USE_PROTOS
void a_control_act  (Widget w, XEvent *event, String *code, Cardinal *len)
#else
void	a_control_act(w, event, code, len)
Widget w;
XEvent	*event;	
String	 *code;
Cardinal	*len;
#endif
{
if (!(*len>0 && code)) return;
if (!(*code)) return;
error("control_act(%s)\n",*code);
control_act(w, *code, *code);
}


#ifdef ClientX25
#ifdef M_USE_PROTOS
void ask_for_x25  (void)
#else
void	ask_for_x25()
#endif
{
    set_widget_pos (x25_ok_wt, pop_x25_wt);
    XtPopup (pop_x25_wt, XtGrabNonexclusive);
    configure_popup(pop_x25_wt, 1);
    set_widget_pos (x25_ok_wt, pop_x25_wt);
}
#endif

#ifdef M_USE_PROTOS
void up_pop_read  (Widget from, char *label, char *value, char * code,
		   char * help_id, int icon)
#else
void up_pop_read ( from, label, value, code, help_id, icon)
Widget from;
char	*label, *value;
char	*code, *help_id;
int	icon;
#endif
{
int	n;
Arg	args[2];
Pixmap	icon_px;


strcpy(read_aide_value, help_id);
switch(icon) {
case 0:	icon_px = interoge_px; break;
case 1:	icon_px = min_file_px; break;
case 2:	icon_px = entree_px; break;
default: icon_px = entree_px; break;
    }

n=0;
if (icon_px) {
    XtSetArg(args[n], XtNicon, icon_px); n++;
    }
XtSetValues(read_wt, args,  n);
up_pop_widget(read_valide_wt, read_valide_wt, pop_read_wt, read_wt, label,
			      value, code);
}

void	w_deiconify_raised M_DEC_PROTO((void))
{

/* De-iconify shell: This SetValues should be sufficient...
*/
XtVaSetValues( toplevel, XtNiconic, False, NULL );

/* ... but Motif is so screwed up, we need to do all of this!
*/
XtPopup( toplevel, XtGrabNone );
XtMapWidget( toplevel);
XRaiseWindow( dpy, XtWindow(toplevel) );
}


