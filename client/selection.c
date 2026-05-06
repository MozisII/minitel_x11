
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
#include <stdlib.h>

#include "define.h"
#include <ctype.h>
#include <errno.h>
#include <netinet/in.h>

#include <X11/Xlib.h>
#include <X11/StringDefs.h>
#include <X11/Xatom.h>
#include <X11/Xmu/Atoms.h>

#if ( XlibSpecificationRelease == 5 )
#  ifndef _X11R5
#    define _X11R5
#  endif
#endif

#include <X11/Intrinsic.h>

#include "minitel.h"
#include "modem.h"
#include "win.h"

extern int	sys_nerr;
extern char	*sys_errlist[];

static int	start_x, start_y, end_x, end_y;
static int	extend_which=(-1);	/* -1: no, 0: start, 1:end */
static Widget	select_owner_wt=NULL;
static char	selection_value[((L_VIDEOTEX+1)*H_VIDEOTEX+1)*3];
static int	selection_length;
static Atom	*atom_lst=NULL, *atom_ptr=NULL, req_type;
static XtPointer *sel_ptr,sel_data[1];
static Time	event_time;
static int	multi_click=0;
static XtIntervalId	multi_click_timer=None;


#define CAR_SIZE(atr)	(((atr).taille & Double_largeur)?2:1)

static Boolean	convert_proc  M_DEC_PROTO((Widget w, Atom *selection, Atom *target, Atom *type_r, XtPointer *value_r, long unsigned int *length_r, int *format_r));
static void	done_proc  M_DEC_PROTO((Widget w, Atom *which, Atom *what));
static void	receive_selection  M_DEC_PROTO((Widget w, XtPointer data, Atom *which, Atom *type, XtPointer value, long unsigned int *length, int *format));
static void	select_multi_click  M_DEC_PROTO((XtPointer data, XtIntervalId *timer));

static
#ifdef M_USE_PROTOS
Atom NameToAtom  (char *name)
#else
Atom	NameToAtom(name)
char	*name;
#endif
{
Atom	a;
if ((a=XInternAtom(dpy, name, True))==None) {
    fprintf(stderr,"Can't find atom %s (Selection)\n", name);
    return (None);
    }
/*fprintf(stderr, "Atom %s est %x\n", name, a);*/
return(a);
}

static
#ifdef M_USE_PROTOS
void ConvCoord  (int ox, int oy, int *x, int *y)
#else
void	ConvCoord(ox, oy, x, y)
int	ox, oy, *x, *y;
#endif
{
*x=ox/car_larg+1;
*y=oy/car_haut;
if (*x>(L_VIDEOTEX+1)) *x=L_VIDEOTEX+1;
if (*y>=H_VIDEOTEX) *y=(H_VIDEOTEX-1);
/*fprintf(stderr, "X=%d, y=%d\n",*x, *y);*/
}

static
#ifdef M_USE_PROTOS
void OwnSelection  (Widget w, Atom which, Time time)
#else
void	OwnSelection(w, which, time)
Widget	w;
Atom	which;
Time	time;
#endif
{
/*fprintf(stderr, "Own Selection <%s> ...\n", XGetAtomName(dpy, which));*/
if (XtOwnSelection(ecran_wt, which, time, convert_proc, lose_select_proc,
			     done_proc)==False) {
    /*fprintf(stderr, "Fail to get selection\n");*/
    lose_select_proc(w, &which);
    return;
    }
/*
fprintf(stderr, "Succed to get selection\n");
fprintf(stderr, "From %d,%d to %d,%d\n", start_x, start_y, end_x, end_y);
*/
select_owner_wt=w;
}

static
#ifdef M_USE_PROTOS
void change_extremity  (int x, int y)
#else
void	change_extremity(x, y)
int	x,y;
#endif
{
switch(extend_which) {
case (-1):
    fprintf(stderr, "Internal Warning: No extend selected\n");
    return;
case 0:
    if (plan_attrib[x][y].partie & PART_DROITE)
	x--;
    if (y<end_y || (y==end_y && x<=end_x)) {	/* before end */
	start_x=x; start_y=y;
	}
    else {				/*	change extended extremity */
	start_x=end_x; start_y=end_y;
	if (plan_attrib[start_x][start_y].partie & PART_DROITE)
	    start_x--;
	if (plan_attrib[x][y].partie & PART_GAUCHE)
	    x++;
	end_x=x; end_y=y;
	extend_which=1;
	}
    break;
case 1:
    if (plan_attrib[x][y].partie & PART_GAUCHE)
	x++;
    if (y>start_y || (y==start_y && x>=start_x)) {	/* after start */
	end_x=x; end_y=y;
	}
    else {				/*	change extended extremity */
	end_x=start_x; end_y=start_y;
	if (plan_attrib[end_x][end_y].partie & PART_GAUCHE)
	    end_x++;
	if (plan_attrib[x][y].partie & PART_DROITE)
	    x--;
	start_x=x; start_y=y;
	extend_which=0;
	}
    break;
default:
    break;
    }
/*fprintf(stderr,"From %d,%d to %d,%d change %s\n",start_x, start_y, end_x, end_y, extend_which==0?"start":(extend_which==1?"end":"no"));*/
}

static
#ifdef M_USE_PROTOS
void set_multi_click_timer  (void)
#else
void	set_multi_click_timer()
#endif
{
if (multi_click_timer!=None)
    XtRemoveTimeOut(multi_click_timer);
multi_click_timer=XtAddTimeOut((unsigned long)400L, select_multi_click, NULL);
}

static
#ifdef M_USE_PROTOS
void rm_multi_click_timer  (void)
#else
void	rm_multi_click_timer()
#endif
{
if (multi_click_timer!=None)
    XtRemoveTimeOut(multi_click_timer);
multi_click=0;
multi_click_timer=(None);
}

#ifdef M_USE_PROTOS
void select_word  (Widget w, XButtonEvent *event, String *seq, Cardinal *len_of_seq)
#else
void	select_word(w, event, seq, len_of_seq)
Widget w;
XButtonEvent    *event;
String          *seq;
Cardinal        *len_of_seq;
#endif
{
int	x,y,was_x;
int	j;
int	first, last;
t_attribut	atr;
int	digit_flag;

/*fprintf(stderr,"Select Word\n");*/

ConvCoord(event->x, event->y, &x, &y);

atr=plan_attrib[x][y];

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
for (last=x+CAR_SIZE(atr);
     last<=L_VIDEOTEX;
     last+=CAR_SIZE(plan_attrib[last][y]))
    if (!check_attrib(&atr, last, y, digit_flag)) {
	break;
	}
    else {
	j=last;
	}
last=j;
	
start_x=first;
end_x=last;
if (end_x<=L_VIDEOTEX)
    end_x++;
start_y=end_y=y;
extend_which=1;
w_update_selection(start_x, start_y, end_x, end_y);

/*
for (i=0; i< *len_of_seq; i++) {
    if (!seq[i]) continue;
    if (!*seq[i]) continue;
    if (!(selection=NameToAtom(seq[i]))) continue;

    OwnSelection(w, selection, event->time);
    }
*/
}


#ifdef M_USE_PROTOS
void select_line  (Widget w, XButtonEvent *event, String *seq, Cardinal *len_of_seq)
#else
void	select_line(w, event, seq, len_of_seq)
Widget w;
XButtonEvent    *event;
String          *seq;
Cardinal        *len_of_seq;
#endif
{
int	x, y;

/*fprintf(stderr,"Select Line\n");*/

ConvCoord(event->x, event->y, &x, &y);

start_x=1; end_x=L_VIDEOTEX+1;
start_y=end_y=y;
extend_which=1;
w_update_selection(start_x, start_y, end_x, end_y);
/*
for (i=0; i< *len_of_seq; i++) {
    if (!seq[i]) continue;
    if (!*seq[i]) continue;
    if (!(selection=NameToAtom(seq[i]))) continue;

    OwnSelection(w, selection, event->time);
    }
*/
}

#ifdef M_USE_PROTOS
void select_all  (Widget w, XButtonEvent *event, String *seq, Cardinal *len_of_seq)
#else
void	select_all(w, event, seq, len_of_seq)
Widget w;
XButtonEvent    *event;
String          *seq;
Cardinal        *len_of_seq;
#endif
{

/*fprintf(stderr,"Select All\n");*/

start_x=1; end_x=L_VIDEOTEX+1;
start_y=0; end_y=H_VIDEOTEX-1;
extend_which=1;
w_update_selection(start_x, start_y, end_x, end_y);
/*
for (i=0; i< *len_of_seq; i++) {
    if (!seq[i]) continue;
    if (!*seq[i]) continue;
    if (!(selection=NameToAtom(seq[i]))) continue;

    OwnSelection(w, selection, event->time);
    }
*/
}

#ifdef M_USE_PROTOS
void select_start  (Widget w, XButtonEvent *event, String *seq, Cardinal *len_of_seq)
#else
void	select_start(w, event, seq, len_of_seq)
Widget w;
XButtonEvent    *event;
String          *seq;
Cardinal        *len_of_seq;
#endif
{
int	x,y;

switch(multi_click++) {
case	0:
    /*fprintf(stderr,"Select start\n");*/
    ConvCoord(event->x, event->y, &x, &y);
    if (plan_attrib[x][y].partie & PART_DROITE)
	x--;
    start_x=end_x=x;
    start_y=end_y=y;
    w_update_selection(start_x, start_y, end_x, end_y);
    extend_which=1;
    break;
case	1:
    select_word(w, event, seq, len_of_seq);
    break;
case	2:
    select_line(w, event, seq, len_of_seq);
    break;
case	3:
    select_all(w, event, seq, len_of_seq);
    multi_click=0;
    break;
default:
    fprintf(stderr, "Multi click out![%d]\n", multi_click);
    multi_click=0;
    break;
    }

set_multi_click_timer();
*selection_value='\0';
selection_length=0;
}

#ifdef M_USE_PROTOS
void select_adjust  (Widget w, XButtonEvent *event, String *seq, Cardinal *len_of_seq)
#else
void	select_adjust(w, event, seq, len_of_seq)
Widget w;
XButtonEvent    *event;
String          *seq;
Cardinal        *len_of_seq;
#endif
{
int	x,y;

/*fprintf(stderr,"Select adjust\n");*/
ConvCoord(event->x, event->y, &x, &y);
change_extremity(x, y);
w_update_selection(start_x, start_y, end_x, end_y);
}

#ifdef M_USE_PROTOS
void select_end  (Widget w, XButtonEvent *event, String *seq, Cardinal *len_of_seq)
#else
void	select_end(w, event, seq, len_of_seq)
Widget w;
XButtonEvent    *event;
String          *seq;
Cardinal        *len_of_seq;
#endif
{
Atom	selection;
int	x, y, i, j;
static  translate[3][128] = {
	{' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',
	' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',
	' ','!','"',' ',' ','%','&','\'','(',')','*','+',',','-','.','/',
	'0','1','2','3','4','5','6','7','8','9',':',';','<','=','>','?',
	'@','A','B','C','D','E','F','G','H','I','J','K','L','M','N','O',
	'P','Q','R','S','T','U','V','W','X','Y','Z','[','\\',']',' ','_',
	'-','a','b','c','d','e','f','g','h','i','j','k','l','m','n','o',
	'p','q','r','s','t','u','v','w','x','y','z','|','|','|','-','*',
	},
	{' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',
	' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',
	' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',
	' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',
	' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',
	' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',
	' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',
	' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',
	},
	{' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',
	' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',
	' ','i','c','L','$','Y','#','_','X',' ',' ',' ','<','^','>','v',
	'`','-',' ',' ',' ',' ','I',' ',' ',' ',' ',' ','4','2','4',' ',
	' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',
	' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',
	' ',' ',' ',' ','#',' ',' ',' ',' ',' ','E',' ',' ',' ',' ',' ',
	' ',' ',' ',' ',' ',' ',' ',' ',' ',' ','e','B',' ',' ',' ',' ',
	},
	};


/*fprintf(stderr,"Select end\n");*/
if (!seq) return;

/*
ConvCoord(event->x, event->y, &x, &y);
change_extremity(x, y);
*/
extend_which=(-1);
w_update_selection(start_x, start_y, end_x, end_y);

for (j=0, x=start_x, y=start_y;x<end_x || y<end_y;j++) {
    t_attribut attr;
    if (x>L_VIDEOTEX) {
	x=1; y++;
	selection_value[j++]='\n';
	}
    /* fprintf(stderr,"%d,%d   ",x,y); fflush(stderr); */
    attr=plan_attrib[x][y];
    if (!IS_BIS(attr.jeu)) {
	switch((unsigned char)plan_car[x][y][0]) {
	case 177: selection_value[j++]='+';
		  selection_value[j++]='/';
		  break;
	case 182: selection_value[j++]='P';
		  break;
	case 188: selection_value[j++]='1';
		  selection_value[j++]='/';
		  break;
	case 189: selection_value[j++]='1';
		  selection_value[j++]='/';
		  break;
	case 190: selection_value[j++]='3';
		  selection_value[j++]='/';
		  break;
	case 234: selection_value[j++]='O';
		  break;
	case 250: selection_value[j++]='o';
		  break;
	default: break;
	      }
	selection_value[j]= translate[JEU(attr.jeu)][plan_car[x][y][0]];
	}
    else
	selection_value[j]=' ';
    x+=CAR_SIZE(plan_attrib[x][y]);
    }
if (x>L_VIDEOTEX)
    selection_value[j++]='\n';
selection_value[j]='\0';
selection_length=j;

for (i=0; i< *len_of_seq; i++) {
    if (!seq[i]) continue;
    if (!*seq[i]) continue;
    if (!(selection=NameToAtom(seq[i]))) continue;

    OwnSelection(w, selection, event->time);
    }
}

#ifdef M_USE_PROTOS
void extend_start  (Widget w, XButtonEvent *event, String *seq, Cardinal *len_of_seq)
#else
void	extend_start(w, event, seq, len_of_seq)
Widget w;
XButtonEvent    *event;
String          *seq;
Cardinal        *len_of_seq;
#endif
{
int	i,j,ds,de, x, y;

ConvCoord(event->x, event->y, &x, &y);

if (start_x<0) {
    select_start(w, event, seq, len_of_seq);
    return;
    }
	
if ((i=(x-start_x))<0) i= -i;
if ((j=(y-start_y))<0) j= -j;
ds=j*L_VIDEOTEX+i;
if ((i=(x-end_x))<0) i= -i;
if ((j=(y-end_y))<0) j= -j;
de=j*L_VIDEOTEX+i;
if (ds<de) extend_which=0;	/* start closest pointer */
else extend_which=1;		/* end closest pointer */
select_adjust(w, event, seq, len_of_seq);
}

#ifdef M_USE_PROTOS
void extend_adjust  (Widget w, XButtonEvent *event, String *seq, Cardinal *len_of_seq)
#else
void	extend_adjust(w, event, seq, len_of_seq)
Widget w;
XButtonEvent    *event;
String          *seq;
Cardinal        *len_of_seq;
#endif
{
select_adjust(w, event, seq, len_of_seq);
}

#ifdef M_USE_PROTOS
void extend_end  (Widget w, XButtonEvent *event, String *seq, Cardinal *len_of_seq)
#else
void	extend_end(w, event, seq, len_of_seq)
Widget w;
XButtonEvent    *event;
String          *seq;
Cardinal        *len_of_seq;
#endif
{
/*
Atom	selection;
int	i;
if (!seq) return;

for (i=0; i< *len_of_seq; i++) {
    if (!seq[i]) continue;
    if (!*seq[i]) continue;
    if (!(selection=NameToAtom(seq[i]))) continue;

    OwnSelection(w, selection, event->time);
    }
*/
select_end(w, event, seq, len_of_seq);
}

#ifdef M_USE_PROTOS
void insert_selection  (Widget w, XButtonEvent *event, String *seq, Cardinal *len_of_seq)
#else
void	insert_selection(w, event, seq, len_of_seq)
Widget w;
XButtonEvent    *event;
String          *seq;
Cardinal        *len_of_seq;
#endif
{
int	i, j;

rm_multi_click_timer();

if (!seq) return;

for (i=j=0; i< *len_of_seq; i++) {
    if (!seq[i]) continue;
    if (!*seq[i]) continue;
    if (!(NameToAtom(seq[i]))) continue;
    j++;	/* Count number of valid Selection Name */
    }
if (j<=0) return;
if (!(atom_lst=(Atom *)malloc(sizeof(Atom)*(j+1)))) {	/* last is NULL */
    perror("Alloc space for selection list");
    return;
    }
for (i=j=0; i< *len_of_seq; i++) {
    if (!seq[i]) continue;
    if (!*seq[i]) continue;
    if (!(atom_lst[j]=NameToAtom(seq[i]))) continue;
    j++;
    }
atom_lst[j]=None;
atom_ptr=atom_lst;
req_type=XA_STRING;
sel_ptr=sel_data;
XtGetSelectionValues(w, *atom_ptr++, &req_type, 1, receive_selection, sel_ptr,
		  event_time=event->time);
 /* fprintf(stderr, "Ask selection value\n");*/
}

static
#ifdef M_USE_PROTOS
Boolean convert_proc  (Widget w, Atom *selection, Atom *target, Atom *type_r, XtPointer *value_r, long unsigned int *length_r, int *format_r)
#else
Boolean	convert_proc(w, selection, target, type_r, value_r, length_r, format_r)
Widget	w;
Atom	*selection, *target, *type_r;
XtPointer	*value_r;
unsigned long	*length_r;
int		*format_r;
#endif
{
#define	NBR_SUPPORTED	6
static	Atom supported[NBR_SUPPORTED];
Atom	A_TARGETS, A_MULTIPLE, A_TIMESTAMP, A_STRING, A_TEXT, A_LENGTH,
	A_INTEGER;

rm_multi_click_timer();

/*fprintf(stderr, "Ask Selection <%s>, target <%s>\n", XGetAtomName(dpy, *selection), XGetAtomName(dpy, *target));*/
A_TARGETS	= XA_TARGETS(dpy);
/*A_MULTIPLE	= XA_MULTIPLE(dpy);*/
A_MULTIPLE	= NameToAtom("MULTIPLE");
A_TIMESTAMP	= XA_TIMESTAMP(dpy);
A_STRING	= XA_STRING;
A_TEXT		= XA_TEXT(dpy);
A_LENGTH	= XA_LENGTH(dpy);
A_INTEGER	= XA_INTEGER;

if (*target == A_TARGETS) {
    *type_r=XA_ATOM;
    *value_r=(XtPointer)supported;
    *length_r=NBR_SUPPORTED;
    *format_r=sizeof(*supported)*8;
    supported[0]=A_TARGETS;
    supported[1]=A_MULTIPLE;
    supported[2]=A_TIMESTAMP;
    supported[3]=A_STRING;
    supported[4]=A_TEXT;
    supported[5]=A_LENGTH;
    return(True);
    }

if (*target == A_MULTIPLE || *target == A_TIMESTAMP)
    return(False);

if (*target == A_LENGTH) {
    *type_r=A_INTEGER;
    *value_r=(XtPointer)&selection_length;
    *length_r=1;
    *format_r=sizeof(selection_length)*8;
    /*fprintf(stderr, "Selection length: [%d], de %d element de %d bits\n", selection_length, *length_r, *format_r);*/
    return(True);
    }

if (*target == A_TEXT || *target == A_STRING) {
    *type_r=A_STRING;
    *value_r=(XtPointer)selection_value;
    *length_r=selection_length;
    *format_r=sizeof(*selection_value)*8;
    /*fprintf(stderr, "Selection: [%s], de %d element de %d bits\n", selection_value, *length_r, *format_r);*/
    return(True);
    }
return (False);
}

#ifdef M_USE_PROTOS
void lose_select_proc  (Widget w, Atom *which)
#else
void	lose_select_proc(w, which)
Widget	w;
Atom	*which;
#endif
{
/*
if (which) 
  fprintf(stderr, "Lose selection <%s>\n",XGetAtomName(dpy, *which));
else
  fprintf(stderr, "Lose unnamed selection\n"));
*/
start_x=start_y=end_x=end_y=(-1);
select_owner_wt=NULL;
w_update_selection(start_x, start_y, end_x, end_y);
*selection_value='\0';
selection_length=0;
}

static
#ifdef M_USE_PROTOS
void done_proc  (Widget w, Atom *which, Atom *what)
#else
void	done_proc(w, which, what)
Widget	w;
Atom	*which;
Atom	*what;
#endif
{
/*fprintf(stderr, "Parse selection <%s>/<%s> done\n", XGetAtomName(dpy, *which), XGetAtomName(dpy, *what));*/
}

static
#ifdef M_USE_PROTOS
void receive_selection  (Widget w, XtPointer data, Atom *which, Atom *type, XtPointer value, long unsigned int *length, int *format)
#else
void	 receive_selection(w, data, which, type, value, length, format)
Widget w;
XtPointer	data;
Atom	*which, *type;
XtPointer	value;
unsigned long	*length;
int		*format;
#endif
{
/*fprintf(stderr,"Selection received is ...\n");*/
if (*type==XT_CONVERT_FAIL || (*type!=XA_STRING)) {
/*fprintf(stderr, "Bad selection result\n");*/
    if (*atom_ptr) {
	/*fprintf(stderr, "Try next selection\n");*/
	XtGetSelectionValues(w, *atom_ptr++, &req_type, 1, receive_selection,
			  sel_ptr, event_time);
	return;
	}
    }
else {
    char *string;
    int	i;

/*fprintf(stderr, "Receive selection <%s> type <%s> of %d element of %d bytes\n", XGetAtomName(dpy, *which),XGetAtomName(dpy, *type), *length, *format/8);*/
    if (!(string=(char *)malloc((*length+1)*sizeof(char)))) {
	perror("Alloc tmp buffer to receive selection");
	free(atom_lst);
	atom_lst=atom_ptr=NULL;
	return;
	}
    for(i=0; i< *length; i++) 
	string[i]=((char *)value)[i*(*format/8)/sizeof(char)];
    string[i]='\0';
/*fprintf(stderr,"Receive [%s]\n", string);*/
    write_from(0x51, string, *length);
    }
free(atom_lst);
atom_lst=atom_ptr=NULL;
}

static
#ifdef M_USE_PROTOS
void select_multi_click  (XtPointer data, XtIntervalId *timer)
#else
void	select_multi_click(data, timer)
XtPointer	data;
XtIntervalId	*timer;
#endif
{
multi_click=0;
multi_click_timer=None;
/*fprintf(stderr, "Time out\n");*/
}
