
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
#ifdef SYS_HAVE_FILIO_H
#include <sys/filio.h>
#endif
#include <ctype.h>
#include <errno.h>
#include <signal.h>
#include <malloc.h>
#include <sys/wait.h>
#include <netinet/in.h>

#include <X11/Xlib.h>
#include <X11/Xresource.h>
#include <X11/Xutil.h>
#include <X11/StringDefs.h>
#include <X11/Xproto.h>

#if ( XlibSpecificationRelease == 5 )
#  ifndef _X11R5
#    define _X11R5
#  endif
#endif

#include <X11/Intrinsic.h>
#include <X11/Shell.h>
#include <X11/Xaw/Form.h>
#include <X11/Xaw/Command.h>
#include <X11/Xaw/MenuButton.h>
#include <X11/Xaw/SimpleMenu.h>
#include <X11/Xaw/SmeBSB.h>
#include <X11/Xaw/SmeLine.h>
#include <X11/Xaw/Dialog.h>
#include <X11/Xaw/Toggle.h>
#ifdef _X11R5
#    include <X11/Xaw/Repeater.h>
#endif
#include <X11/Xaw/Label.h>
#include <X11/Xaw/Scrollbar.h>
#include <X11/Xaw/Text.h>
#include <X11/Xaw/AsciiText.h>
#include <X11/Xaw/List.h>
#include <X11/Xaw/Box.h>
#include <X11/Xaw/Viewport.h>
#include <X11/Xaw/Paned.h>

#ifdef _ANSI_C_
#include <stdarg.h>
#else
#include <varargs.h>
#endif

#include "minitel.h"
#include "modem.h"
#include "version.h"
#include "wincmpl.h"
#include "signaux.h"


/*#include <X11/bitmaps/icon>*/
#include <X11/bitmaps/black>
#include <X11/bitmaps/dimple1>
#include <X11/bitmaps/light_gray>
#include <X11/bitmaps/gray>
#include <X11/bitmaps/flipped_gray>
#include <X11/bitmaps/gray3>
/*#include <X11/bitmaps/cross_weave>*/
#include "bitmaps/unx1"
#include "bitmaps/white"

#include "bitmaps/icon.xbm"
#include "bitmaps/minitel.xbm"
#include "bitmaps/player.xbm"
#include "bitmaps/service.xbm"
#include "bitmaps/control.xbm"

#include "bitmaps/fullrew.xbm"
#include "bitmaps/rew.xbm"
#include "bitmaps/ff.xbm"
#include "bitmaps/fullff.xbm"
#include "bitmaps/play.xbm"
#include "bitmaps/rec.xbm"
#include "bitmaps/stop.xbm"
#include "bitmaps/step.xbm"

#include "bitmaps/timer.xbm"

#include "bitmaps/c_up.xbm"
#include "bitmaps/c_down.xbm"
#include "bitmaps/c_left.xbm"
#include "bitmaps/c_right.xbm"
#include "bitmaps/c_return.xbm"

#include "bitmaps/pop_menu.xbm"

#include "bitmaps/log.xbm"
#include "bitmaps/min_file.xbm"
#include "bitmaps/inform.xbm"
#include "bitmaps/pass.xbm"
#include "bitmaps/entree.xbm"
#include "bitmaps/confirm.xbm"
#include "bitmaps/interoge.xbm"

#include "bitmaps/void_jpeg.xbm"

#include "winhead.h"

extern int	sys_nerr;
extern char	*sys_errlist[];

void	delete_window_hdl();

#define	MAX_FD_BUFFERED	64
typedef	struct s_write_buf {
	struct s_write_buf	*next;
	int	len;
	char	data[1];
	} t_write_buf;

t_write_buf	*root_write_buf;
t_write_buf	*last_write_buf;

#
#define	HELP_WIDGET(top, pattern) {\
    Widget tmp_wt;\
    tmp_wt=XtCreateManagedWidget("aide_button", commandWidgetClass,\
						  top, NULL, 0);\
    XtAddCallback(tmp_wt, XtNcallback, (XtCallbackProc)aide_act, pattern);\
    XtInstallAllAccelerators(top, tmp_wt);\
    }

#ifdef M_USE_PROTOS
int init_win  (int *argc, char **argv)
#else
int	init_win(argc,argv)
int	*argc;
char	**argv;
#endif
{
XGCValues	gc_values;
int		i, n;
static Arg	args[20];
char 		buf[256];
Pixmap		tmp_px;
static	t_attribut  att_B_N = {Noir, Blanc, Normale, Fixe,
			0, PART_NORM, 0, 0, SET_COURANT};
for (i=0; i<4; i++) {
    status_zone_car[i]=' ';
    status_zone_attrib[i]=att_B_N;
    }
replay_speed='9';
wait_for_input=0;
wait_for_play=0;
externe_input=(-1);
externe_id=None;
play_to=in_to=None;
out_flag=0;
ctrl_flag=0;
strcpy(fichier, "sans_nom.log");
save_file=(-1);
file_id=None;
may_have_jpeg_flag=0;
*numero='\0';
strcpy(numero,"");
*pages_name='\0';
strcpy(pages_name,"sans_nom.pg");
#ifdef	ClientX25
*adresseX121= *x25_data= *x25_passwd='\0';
profile= *(profile_lst[0].seq);
transcode= *(transcode_lst[0].seq);
#endif

sel_s_x=sel_s_y=sel_e_x=sel_e_y=(-1);

player_mode='S';
stop_at_page=0;
should_ff_at_play=0;
nbr_imp_en_cours=0;
nbr_service=(-1);
drcs_flags[0]=drcs_flags[1]=0;

pgm_name=(char *)strrchr(argv[0], '/');
if (pgm_name)
	pgm_name++;
else
	pgm_name=argv[0];

toplevel=XtInitialize (pgm_name, APP_CLASS, opTable,
				 XtNumber(opTable), argc, argv);
dpy=XtDisplay(toplevel);

#ifdef Beta
sprintf(buf,"minitel V%d.%d.%d Beta",	MINITEL_VERSION,
				 	MINITEL_RELEASE,
				 	MINITEL_SUBRELEASE);
#else
sprintf(buf,"minitel V%d.%d.%d",	MINITEL_VERSION,
				 	MINITEL_RELEASE,
				 	MINITEL_SUBRELEASE);
#endif

n=0;
XtSetArg(args[n], XtNtitle, buf); n++;
XtSetValues (toplevel, args, n);


screen = DefaultScreen(dpy);
root_w= XtScreen(toplevel)->root;
Pwhite= WhitePixel(dpy, screen);
Pblack= BlackPixel(dpy, screen);

if ((depth=DisplayPlanes(dpy,screen))<3)
    def_dither=1;
else
    def_dither=0;


XtAddActions(actions_touches, XtNumber(actions_touches));

XtGetApplicationResources(toplevel, (caddr_t) NULL, resources,
			  XtNumber(resources), NULL, (Cardinal) 0);

if (rserver_name)
	strncpy(server_name, rserver_name, 255);
server_name[255]='\0';

if (pad_X3==True)
    acquittement|=PADX3_MSK;
else
    acquittement&=(~PADX3_MSK);

fast_scroll=(t_fast_scroll==True)?1:0;
w_update_control(UPD_CTL_ALL);

NetB[0]=Pblack;
NetB[1]= NetB[2]= NetB[3]= NetB[4]= NetB[5]= NetB[6]= NetB[7]=Pwhite;


/* try to load fonts */ 
    {
    XFontStruct	*f0221, *f0222, *f0212;
    int	flag_error=0;

    G02_font_info =XLoadQueryFont(dpy, G02_font_name);
    G11_font_info =XLoadQueryFont(dpy, G11_font_name);
    f0221 =XLoadQueryFont(dpy, G02_font21_name);
    f0222 =XLoadQueryFont(dpy, G02_font22_name);
    f0212 =XLoadQueryFont(dpy, G02_font12_name);

    if (!(G02_font_info && G11_font_info &&f0221 &&f0222 && f0212)) {
	fprintf(stderr, "Try to fix font path..."); fflush(stderr);
	flag_error=1;
	add_font_path_fct();
	}
    if (!G02_font_info) G02_font_info =XLoadQueryFont(dpy, G02_font_name);
    if (!G11_font_info ) G11_font_info =XLoadQueryFont(dpy, G11_font_name);
    if (!f0221 ) f0221 =XLoadQueryFont(dpy, G02_font21_name);
    if (!f0222 ) f0222 =XLoadQueryFont(dpy, G02_font22_name);
    if (!f0212 ) f0212 =XLoadQueryFont(dpy, G02_font12_name);

    if (!(G02_font_info && G11_font_info &&f0221 &&f0222 && f0212)) {
	fprintf(stderr, "\nError to acces fonts G02 and/or G11\n");
	exit(3);
	}
    else {
	if (flag_error) fprintf(stderr, "Ok!\n");
	}

    G02_font21=f0221->fid;
    G02_font22=f0222->fid;
    G02_font12=f0212->fid;
    }

G02_font=G02_font_info->fid;
G11_font=G11_font_info->fid;

if (((G02_font_info->max_bounds.ascent + G02_font_info->max_bounds.descent) !=
     (G11_font_info->max_bounds.ascent + G11_font_info->max_bounds.descent)) ||
    ((G02_font_info->max_bounds.width) != (G11_font_info->max_bounds.width))){
	fprintf(stderr,"G02 and G11 font incompatible\n");
	exit(1);
	}

i=0;
xtw= XtCreateManagedWidget("boitier_minitel",
			   /*formWidgetClass,*/
			   boxWidgetClass,
			   toplevel,
			   args,
			   i);
/****/
pop_menu_px=XCreateBitmapFromData(dpy, root_w, pop_menu_bits,
				    pop_menu_width, pop_menu_height);
/**/
i=0;
menu_bar= XtCreateManagedWidget("menu_bar", formWidgetClass, xtw, args, i);

cmd_pop_wt=create_menu(menu_bar, "menu_commandes", "commandes_button",
			   cmd_actions, XtNumber(cmd_actions),
			   (XtCallbackProc)actionne);
/**/
page_pop_wt=create_menu(menu_bar, "menu_pages", "pages_button",
			   cmd_pages, XtNumber(cmd_pages),
			   (XtCallbackProc)pages_dump);
/**/
fctn_pop_wt=create_menu(menu_bar, "menu_fonctions", "fonctions_button",
			   cmd_clavier, XtNumber(cmd_clavier),
			   (XtCallbackProc)fonctions);
/**/
teleph_pop_wt=create_menu(menu_bar, "menu_telephone", "telephone_button",
			   cmd_telephone, XtNumber(cmd_telephone),
			   (XtCallbackProc)telephone);
/**/
n=0;
XtSetArg(args[n], XtNlabel, "00:00"); n++;
XtSetArg(args[n], XtNresize, True); n++;
XtSetArg(args[n], XtNleftBitmap,
	XCreateBitmapFromData(dpy, root_w, timer_bits,
				   timer_width, timer_height)); n++;
timer_wt=XtCreateManagedWidget("timer_wt", labelWidgetClass,
				      menu_bar, args, n);
/**/
plus_pop_wt=create_menu(menu_bar, "plus_pages", "plus_button",
			   cmd_plus, XtNumber(cmd_plus),
			   (XtCallbackProc)plus_act);
/**/

HELP_WIDGET(menu_bar, "* 1 *");

/** **/
i=0;
status_bar_wt= XtCreateManagedWidget("status_bar", formWidgetClass,
						   xtw, args, i);

i=0;
XtSetArg(args[n], XtNdataCompression, False); n++;
XtSetArg(args[n], XtNtype, XawAsciiString); n++;
XtSetArg(args[n], XtNuseStringInPlace, True); n++;
status_line_wt=XtCreateManagedWidget("status_line", asciiTextWidgetClass,
				      status_bar_wt, args, i);
i=0;
status_btn_wt=XtCreateManagedWidget("status_btn", commandWidgetClass,
					status_bar_wt, args, i);

/** **/
ew_height=H_VIDEOTEX*(car_haut=(G11_font_info->max_bounds.ascent +
		     G11_font_info->max_bounds.descent));
ew_width=L_VIDEOTEX*(car_larg=(G11_font_info->max_bounds.width ));

if ((car_haut % 10) || (car_larg % 8)) {
    fprintf(stderr, "fonts must be multiple of 8x10\n");
    exit(2);
    }

n=0;
XtSetArg (args[n], XtNwidth, ew_width); n++;
XtSetArg (args[n], XtNheight, ew_height); n++;
ecran_wt=XtCreateManagedWidget(
			       "ecran_minitel",
			       simpleWidgetClass,
			       xtw,
			       args,
			       n);

/**/
n=0;
clavier_wt=XtCreatePopupShell("menu_clavier", simpleMenuWidgetClass, ecran_wt,
				args, n);

number_of_touches=XtNumber(touches);	/* hack to use it in control.c */
for (i=0; i<number_of_touches; i++) {
    static Widget	entry;
    String item=touches[i].resName;

    if (touches[i].nom[0]) {
	n=0;
	/*XtSetArg(args[n], XtNlabel, touches[i].nom); n++; */
	entry=XtCreateManagedWidget(item, smeBSBObjectClass,
				    clavier_wt, args, n);
	XtAddCallback(entry, XtNcallback, (XtCallbackProc)press_button,
			     (caddr_t)touches[i].seq);
	}
    else
	entry=XtCreateManagedWidget(item, smeLineObjectClass,
				    clavier_wt, NULL, 0);
    }

/****/
n=0;
pop_read_wt=XtCreatePopupShell("pop_read", transientShellWidgetClass,
					   toplevel, args, n);
pop_pass_wt=XtCreatePopupShell("pop_pass", transientShellWidgetClass,
					   toplevel, args, n);
pop_inform_wt=XtCreatePopupShell("pop_inform", transientShellWidgetClass,
					       toplevel, NULL, 0);
pop_log_wt=XtCreatePopupShell("pop_log", transientShellWidgetClass,
					       toplevel, NULL, 0);
pop_confirm_wt=XtCreatePopupShell("pop_confirm", transientShellWidgetClass,
					       toplevel, NULL, 0);
/*
pop_read_wt=XtCreatePopupShell("pop_read", overrideShellWidgetClass,
					   toplevel, args, n);
pop_pass_wt=XtCreatePopupShell("pop_pass", overrideShellWidgetClass,
					   toplevel, args, n);
pop_inform_wt=XtCreatePopupShell("pop_inform", overrideShellWidgetClass,
					       toplevel, NULL, 0);
pop_confirm_wt=XtCreatePopupShell("pop_confirm", overrideShellWidgetClass,
					       toplevel, NULL, 0);
*/
/****/
n=0;
XtSetArg(args[n], XtNicon,
	interoge_px=XCreateBitmapFromData(dpy, root_w, interoge_bits,
				  interoge_width, interoge_height)); n++;
read_wt=XtCreateManagedWidget("read_info", dialogWidgetClass,
					   pop_read_wt, NULL, 0);
read_valide_wt=XtCreateManagedWidget("read_valide", commandWidgetClass,
						read_wt, args, n);
XawDialogAddButton(read_wt, "read_cancel", (XtCallbackProc)read_cancel,
			    pop_read_wt);


strcpy(read_aide_value, "* 0 *");
HELP_WIDGET(read_wt, NULL);


if ((tmp_wt=XtNameToWidget(read_wt, "value")) != 0) {
    XtInstallAccelerators(tmp_wt, read_valide_wt);
    }

/****/
n=0;
XtSetArg(args[n], XtNicon,
	XCreateBitmapFromData(dpy, root_w, pass_bits,
				  pass_width, pass_height)); n++;
pass_wt=XtCreateManagedWidget("pass_info", dialogWidgetClass,
					   pop_pass_wt, args, n);
n=0;
pass_valide_wt=XtCreateManagedWidget("pass_valide", commandWidgetClass,
						pass_wt, args, n);

HELP_WIDGET(pass_wt, "* 10 *");


if ((tmp_wt=XtNameToWidget(pass_wt, "value")) != 0) {
    XtInstallAccelerators(tmp_wt, pass_valide_wt);
    }

/****/
n=0;
XtSetArg(args[n], XtNicon,
	XCreateBitmapFromData(dpy, root_w, inform_bits,
				  inform_width, inform_height)); n++;
inform_wt=XtCreateManagedWidget("information", dialogWidgetClass,
					   pop_inform_wt, args, n);
XawDialogAddButton(inform_wt, "inform_cancel", (XtCallbackProc)read_cancel,
			      pop_inform_wt);
if ((inform_cancel_wt=XtNameToWidget(inform_wt, "inform_cancel")) == 0) {
    inform_cancel_wt=inform_wt;
    }

HELP_WIDGET(inform_wt, "* 8 *");


/****/
n=0;
XtSetArg(args[n], XtNvalue, "Log window");
XtSetArg(args[n], XtNicon,
	XCreateBitmapFromData(dpy, root_w, log_bits,
				  log_width, log_height)); n++;
log_wt=XtCreateManagedWidget("log_window", dialogWidgetClass,
				   pop_log_wt, args, n);
XawDialogAddButton(log_wt, "log_cancel",(XtCallbackProc)read_cancel,
			   pop_log_wt);
if ((tmp_wt=XtNameToWidget(log_wt, "value")) != 0) {
    n=0;
    XtSetArg(args[n], XtNeditType, XawtextAppend ); n++;
    XtSetArg(args[n], XtNuseStringInPlace, False ); n++;
    XtSetArg(args[n], XtNresize, XawtextResizeNever ); n++;
    XtSetArg(args[n], XtNscrollHorizontal, XawtextScrollWhenNeeded); n++;
    XtSetArg(args[n], XtNscrollVertical, XawtextScrollAlways); n++;
    XtSetValues(tmp_wt, args, n);
    }


HELP_WIDGET(log_wt, "* 13 *");


if (log_popup)
    XtPopup (pop_log_wt, XtGrabNone);

/****/
n=0;
XtSetArg(args[n], XtNicon,
	XCreateBitmapFromData(dpy, root_w, confirm_bits,
				  confirm_width, confirm_height)); n++;
confirm_wt=XtCreateManagedWidget("confirm", dialogWidgetClass,
					   pop_confirm_wt, args, n);
confirm_valide_wt=XtCreateManagedWidget("confirm_valide", commandWidgetClass,
						confirm_wt, NULL, 0);
XawDialogAddButton(confirm_wt, "confirm_cancel",
			       (XtCallbackProc)read_cancel, pop_confirm_wt);


HELP_WIDGET(confirm_wt, "* 9 *");


if ((tmp_wt=XtNameToWidget(confirm_wt, "value")) != 0)
    XtInstallAccelerators(tmp_wt, confirm_valide_wt);

/****/
n=0; 
XtSetArg(args[n], XtNiconPixmap,
	XCreateBitmapFromData(dpy, root_w, service_bits,
				   service_width, service_height)); n++;
pop_service_wt=XtCreatePopupShell ("pop_service", transientShellWidgetClass,
						toplevel, args, n);
n=0;
/*service_view=service_wt=XtCreateManagedWidget("service", formWidgetClass,*/
service_view=service_wt=XtCreateManagedWidget("service", boxWidgetClass,
					  pop_service_wt, args, n);
n=0;
quit_serv_wt=XtCreateManagedWidget("quit_service", commandWidgetClass,
					      service_wt, args, n);
XtAddCallback(quit_serv_wt, XtNcallback, (XtCallbackProc)read_cancel,
			    (caddr_t)pop_service_wt);

HELP_WIDGET(service_view, "* 7 *");


n=0;
XtSetArg(args[n], XtNfromVert, quit_serv_wt); n++;
empty_svc_wt=XtCreateManagedWidget(RECHERCHE_SVC, labelWidgetClass,
						  service_wt, args, n);

/**/
i=0;
/* annexe is not yet managed because depend of user config file at start up*/
annexe_wt= XtCreateWidget("annexe", formWidgetClass, xtw, args, i);

n=0;
tmp_wt=XtCreateManagedWidget("sommaire_button", commandWidgetClass,
					      annexe_wt, args, n);
XtAddCallback(tmp_wt, XtNcallback, (XtCallbackProc)press_button,
		      (caddr_t)"\023F");

n=0;
tmp_wt=XtCreateManagedWidget("annulation_button", commandWidgetClass,
					      annexe_wt, args, n);
XtAddCallback(tmp_wt, XtNcallback, (XtCallbackProc)press_button,
		      (caddr_t)"\023E");

n=0;
tmp_wt=XtCreateManagedWidget("retour_button", commandWidgetClass,
					      annexe_wt, args, n);
XtAddCallback(tmp_wt, XtNcallback, (XtCallbackProc)press_button,
		      (caddr_t)"\023B");

n=0;
tmp_wt=XtCreateManagedWidget("repetition_button", commandWidgetClass,
					      annexe_wt, args, n);
XtAddCallback(tmp_wt, XtNcallback, (XtCallbackProc)press_button,
		      (caddr_t)"\023C");

n=0;
tmp_wt=XtCreateManagedWidget("guide_button", commandWidgetClass,
					      annexe_wt, args, n);
XtAddCallback(tmp_wt, XtNcallback, (XtCallbackProc)press_button,
		      (caddr_t)"\023D");

n=0;
tmp_wt=XtCreateManagedWidget("correction_button", commandWidgetClass,
					      annexe_wt, args, n);
XtAddCallback(tmp_wt, XtNcallback, (XtCallbackProc)press_button,
		      (caddr_t)"\023G");

n=0;
tmp_wt=XtCreateManagedWidget("suite_button", commandWidgetClass,
					      annexe_wt, args, n);
XtAddCallback(tmp_wt, XtNcallback, (XtCallbackProc)press_button,
		      (caddr_t)"\023H");

n=0;
tmp_wt=XtCreateManagedWidget("envoi_button", commandWidgetClass,
					      annexe_wt, args, n);
XtAddCallback(tmp_wt, XtNcallback, (XtCallbackProc)press_button,
		      (caddr_t)"\023A");

n=0;
tmp_wt=XtCreateManagedWidget("connexionFin_button", commandWidgetClass,
					      annexe_wt, args, n);
XtAddCallback(tmp_wt, XtNcallback, (XtCallbackProc)press_button,
		      (caddr_t)"\023I");

n=0;
XtSetArg(args[n], XtNbitmap,
	XCreateBitmapFromData(dpy, root_w, c_up_bits,
				   c_up_width, c_up_height)); n++;
tmp_wt=XtCreateManagedWidget("up_button", commandWidgetClass,
					      annexe_wt, args, n);

n=0;
XtSetArg(args[n], XtNbitmap,
	XCreateBitmapFromData(dpy, root_w, c_down_bits,
				   c_down_width, c_down_height)); n++;
tmp_wt=XtCreateManagedWidget("down_button", commandWidgetClass,
					      annexe_wt, args, n);

n=0;
XtSetArg(args[n], XtNbitmap,
	XCreateBitmapFromData(dpy, root_w, c_left_bits,
				   c_left_width, c_left_height)); n++;
tmp_wt=XtCreateManagedWidget("left_button", commandWidgetClass,
					      annexe_wt, args, n);

n=0;
XtSetArg(args[n], XtNbitmap,
	XCreateBitmapFromData(dpy, root_w, c_right_bits,
				   c_right_width, c_right_height)); n++;
tmp_wt=XtCreateManagedWidget("right_button", commandWidgetClass,
					      annexe_wt, args, n);

n=0;
XtSetArg(args[n], XtNbitmap,
	XCreateBitmapFromData(dpy, root_w, c_return_bits,
				   c_return_width, c_return_height)); n++;
tmp_wt=XtCreateManagedWidget("return_button", commandWidgetClass,
					      annexe_wt, args, n);
HELP_WIDGET(annexe_wt, "* 4 *");

/**/
#ifdef ClientX25
n=0;
pop_x25_wt=XtCreatePopupShell("pop_x25", transientShellWidgetClass,
					   toplevel, args, n);
n=0;
x25_wt=XtCreateManagedWidget("x25_panel", formWidgetClass,
					  pop_x25_wt, args, n);

n=0;
x25_ok_wt=XtCreateManagedWidget("ok_x25", commandWidgetClass,
				  x25_wt, args, n);
XtAddCallback(x25_ok_wt, XtNcallback, (XtCallbackProc)x25_act, (caddr_t)" ");

n=0;
x25_cancel_wt=XtCreateManagedWidget("cancel_x25", commandWidgetClass,
					x25_wt, args, n);
XtAddCallback(x25_cancel_wt, XtNcallback, (XtCallbackProc)read_cancel,
			     (caddr_t)pop_x25_wt);
XtInstallAllAccelerators(pop_x25_wt, x25_cancel_wt);


HELP_WIDGET(x25_wt, "* 6 *");


last_place_widget = NULL;
/* Text value widgets */

x121_value_wt=create_control_text("x121_addr_val", x25_wt,
					"x121_addr_label",
					NULL, "", adresseX121, 15);
data_value_wt=create_control_text("data_cpl_val", x25_wt,
					"data_cpl_label",
					NULL, "", x25_data, 12);
passwd_value_wt=create_control_text("passwd_val", x25_wt,
					"passwd_label",
					NULL, "", x25_passwd, 12);

/* multichoice  */
profile_pop_wt=create_menu(x25_wt, "menuProfile", "profileButton",
			   profile_lst, XtNumber(profile_lst),
			   (XtCallbackProc)x25_act);
n=0;
XtSetArg(args[n], XtNleftBitmap, pop_menu_px); n++;
XtSetArg(args[n], XtNlabel, profile_lst[profile-'1'].nom); n++;
if (!(last_place_widget=XtNameToWidget(x25_wt, "profileButton")))
    fprintf(stderr,"Error when getting profileButton widget id\n");
else
    XtSetValues (last_place_widget, args, n);

transcode_pop_wt=create_menu(x25_wt, "menuTranscode", "transcodeButton",
			   transcode_lst, XtNumber(transcode_lst),
			   (XtCallbackProc)x25_act);
n=0;
XtSetArg(args[n], XtNleftBitmap, pop_menu_px); n++;
XtSetArg(args[n], XtNlabel, transcode_lst[transcode-'A'].nom); n++;
if (!(last_place_widget=XtNameToWidget(x25_wt, "transcodeButton")))
    fprintf(stderr,"Error when getting transcodeButton widget id\n");
else
    XtSetValues (last_place_widget, args, n);

/* Toggle value widgets  */
possibl_wt=create_control_toggle("possibl_val", x25_wt,
				  "possibl_label", NULL, "");
fast_select_wt=create_control_toggle("fast_select_val", x25_wt,
				   "fast_select_label", NULL, "");

XtInstallAllAccelerators(pop_x25_wt, x25_ok_wt);
#endif /* ClientX25 */
/** **/
n=0;
XtAddEventHandler (ecran_wt, ExposureMask, True, (XtEventHandler)refresh_ecran,
			     NULL);
/*
XtAddEventHandler( pop_read_wt, EnterWindowMask, False, evenement_entre_widget);
XtAddEventHandler( pop_pass_wt, EnterWindowMask, False, evenement_entre_widget);
*/

XtRealizeWidget(toplevel);

n=0;
XtSetArg (args[n], XtNiconPixmap, &tmp_px); n++;
XtGetValues(toplevel, args, n);

if (tmp_px==None) {
    n=0;
    XtSetArg(args[n], XtNiconPixmap,
	    XCreateBitmapFromData(dpy, root_w, minitel_bits,
				   minitel_width, minitel_height)); n++;
    XtSetValues (toplevel, args, n);
    }

ecran_w=XtWindow(ecran_wt);
toplevel_w=XtWindow(toplevel);
XtInstallAllAccelerators(xtw, ecran_wt);

#ifdef LARGE_MEMORY
/*
Allocate when need only 

if ((print_px=XCreatePixmap(dpy, ecran_w, ew_width, ew_height, depth))==None) {
	fprintf(stderr,"Can't create tmp pixmap\n");
	w_quitte(-1);
	}

Allocate when need only 
if ((jpeg_px=XCreatePixmap(dpy, ecran_w, ew_width, ew_height, depth))==None) {
	fprintf(stderr,"Can't create jpeg pixmap\n");

	w_quitte(-1);
	}
*/
#endif

if ((void_jpeg_px= XCreateBitmapFromData(dpy, root_w,
		    void_jpeg_bits, void_jpeg_width, void_jpeg_height))==None) {
	fprintf(stderr, "Can't create void jpeg bitmap\n");
	w_quitte(-1);
	}
/*
Not usefull for moment (and probably never !!)

if ((masque_px=XCreatePixmap(dpy, ecran_w, ew_width, ew_height, depth))==None) {
	fprintf(stderr,"Can't create masque pixmap\n");
	w_quitte(-1);
	}
if ((unmasque_px=XCreatePixmap(dpy, ecran_w, ew_width, ew_height, depth))
								     ==NULL) {
	fprintf(stderr,"Can't create unmasque pixmap\n");
	w_quitte(-1);
	}
*/
gc_values.foreground = Pblack;
gc_values.background = Pwhite;
gc_values.graphics_exposures=(fast_scroll)?False:True;
ecran_gc=XCreateGC(dpy, ecran_w, GCForeground | GCBackground
				 |GCGraphicsExposures,
				 &gc_values);

  {
  Pixmap	tmp_px;

  if  ((tmp_px= XCreatePixmap(dpy, ecran_w, 8, 8, 1L))==None) {
      fprintf(stderr,"Can't create tmp bitmap for DRCS \n");
      w_quitte(2);
      }

  gc_values.foreground = 0;
  gc_values.background = 0;
  drcs_gc=XCreateGC(dpy, tmp_px, GCForeground | GCBackground, &gc_values);
  XFreePixmap(dpy, tmp_px);
  }
  {
  int i;

  XSetTSOrigin(dpy, ecran_gc, 0, 0);
  XSetFillStyle(dpy, ecran_gc,FillOpaqueStippled);

  pattern[(int)Noir]=XCreateBitmapFromData(dpy, ecran_w, black_bits,
					   black_width, black_height);
  pattern[(int)Rouge]=XCreateBitmapFromData(dpy, ecran_w, unx1_bits,
					   unx1_width, unx1_height);
  pattern[(int)Vert]=XCreateBitmapFromData(dpy, ecran_w, light_gray_bits,
				       light_gray_width, light_gray_height);
  pattern[(int)Jaune]=XCreateBitmapFromData(dpy, ecran_w,  gray3_bits,
					    gray3_width,  gray3_height);
  pattern[(int)Bleu]=XCreateBitmapFromData(dpy, ecran_w, flipped_gray_bits,
				   flipped_gray_width, flipped_gray_height);
  pattern[(int)Cyan]=XCreateBitmapFromData(dpy, ecran_w, gray_bits,
					   gray_width, gray_height);
  pattern[(int)Magenta]=XCreateBitmapFromData(dpy, ecran_w, dimple1_bits,
					   dimple1_width, dimple1_height);
  pattern[(int)Blanc]=XCreateBitmapFromData(dpy, ecran_w, white_bits,
					   white_width, white_height);
  pattern[(int)Transparent]=pattern[(int)Noir];

  for (i=(int)Blanc; i<=(int)Transparent; i++)
      if (!pattern[i]) {
	      fprintf(stderr,"Can not create bitmap[%d]\n",i);
	      w_quitte(1);
	      }
  }
min_file_px= XCreateBitmapFromData(dpy, root_w,
			    min_file_bits, min_file_width, min_file_height);
entree_px= XCreateBitmapFromData(dpy, root_w,
			    entree_bits, entree_width, entree_height);

clip_rects[0].x=0;
clip_rects[0].y=0;
clip_rects[0].width=car_larg;
clip_rects[0].height=car_haut;

had_d_w=0;
wm_protocols=XInternAtom(dpy, "WM_PROTOCOLS", False);
wm_delete_window=XInternAtom(dpy, "WM_DELETE_WINDOW", False);
if (wm_protocols!=None && wm_delete_window!=None) had_d_w=1;

if (had_d_w) {
    (void)XSetWMProtocols(dpy, toplevel_w, &wm_delete_window, 1);
    XtAddEventHandler(toplevel, NoEventMask, True,
				(XtEventHandler)delete_window_hdl, NULL);
    }
  {
  XWMHints	*xwmh;

  if (!(xwmh=XGetWMHints(dpy, toplevel_w)))
      xwmh=XAllocWMHints();
  if (xwmh) {
      xwmh->window_group=toplevel_w;
      xwmh->flags|=WindowGroupHint;
      XSetWMHints(dpy, toplevel_w, xwmh);
      }
  }

XtSetKeyboardFocus(annexe_wt, ecran_wt);
XtSetKeyboardFocus(menu_bar, ecran_wt);

curseur_on=0;

if (dither)
    w_set_mode('D');
else
    w_set_mode('C');

get_file_stat(save_file);
set_marker(marker_wt);

if (*fichier_rsc)  do {
    int	perm;
    long	mode;

    strcpy(fichier, fichier_rsc);
    mode=O_RDONLY;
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
    } while(0);


siginstall(SIGCHLD, fin_impression);

(void)w_set_input(loop1200[0], NULL);
(void)XtAddTimeOut(500, (XtTimerCallbackProc)w_clignote, NULL);
(void)XtAddTimeOut(300000L, (XtTimerCallbackProc)rescan_servers, NULL);
w_wait_for_input();
w_wait_for_play();
return(0);
}


#ifdef M_USE_PROTOS
void w_quitte  (int sts)
#else
void	w_quitte(sts)
int	sts;
#endif
{
static int	exit_sts;

quitte_jpeg();
exit_sts=sts;
XtUnmapWidget(toplevel);
XtDestroyWidget(toplevel);
exit(sts);
}


#ifdef M_USE_PROTOS
Widget create_menu  (Widget on, char *menu_name, char *button_name, t_touche *menu, int size, XtCallbackProc fct)
#else
Widget	create_menu(on, menu_name, button_name, menu, size, fct)
Widget	on;
char 	*menu_name, *button_name;
t_touche	*menu;
int	size;
void	(*fct)();
#endif
{
int	n, i;
static Arg	args[2];
static Widget	b_wt, m_wt;

n=0;
XtSetArg(args[n], XtNleftBitmap, pop_menu_px); n++;
XtSetArg(args[n], XtNmenuName, menu_name); n++;
b_wt=XtCreateManagedWidget(button_name, menuButtonWidgetClass, on, args, n);
m_wt=XtCreatePopupShell(menu_name, simpleMenuWidgetClass, b_wt, NULL, 0);

for (i=0; i<size; i++) {
    static Widget	entry;
    String item=menu[i].resName;

    if (menu[i].seq[0]=='\1') continue;
    if (menu[i].nom[0]) {
	n=0;
	/*XtSetArg(args[n], XtNlabel, menu[i].nom); n++; */
	if (menu[i].seq[0]=='\n') {
	    XtSetArg(args[n], XtNsensitive, False); n++;
	    }
	entry=XtCreateManagedWidget(item, smeBSBObjectClass,
				    m_wt, args, n);
	XtAddCallback(entry,XtNcallback, fct,(caddr_t)menu[i].seq);
	}
    else
	entry=XtCreateManagedWidget(item, smeLineObjectClass,
				    m_wt, NULL, 0);
    }
return(m_wt);
}


#ifdef M_USE_PROTOS
Widget create_control_toggle  (char *val, Widget p_wt, char *label, XtCallbackProc act, char *arg)
#else
Widget	create_control_toggle(val, p_wt, label, act, arg)
char	*val, *label, *arg;
Widget	p_wt;
XtCallbackProc	(*act)();
#endif
{
Widget	label_wt, value_wt;
static Arg	args[5];
int	n;

n=0;
if (last_place_widget!=NULL) {
    XtSetArg(args[n], XtNfromVert, last_place_widget); n++;
    }
XtSetArg(args[n], XtNbitmap, toggle_pix); n++;
/*XtSetArg(args[n], XtNleftBitmap, toggle_pix); n++; */
XtSetArg(args[n], XtNlabel, NULL); n++;
value_wt=XtCreateManagedWidget(val, toggleWidgetClass,
				      p_wt, args, n);
/*
XtAddCallback(value_wt, XtNcallback, act, arg);
*/

n=0;
if (last_place_widget!=NULL) {
    XtSetArg(args[n], XtNfromVert, last_place_widget); n++;
    }
XtSetArg(args[n], XtNfromHoriz, value_wt); n++;
label_wt=XtCreateManagedWidget(label, labelWidgetClass,
				      p_wt, args, n);

last_place_widget=label_wt;

return (value_wt);
}

#ifdef M_USE_PROTOS
Widget create_control_text  (char *val, Widget p_wt, char *label, XtCallbackProc act, char *arg, char *string, int len)
#else
Widget	create_control_text(val, p_wt, label, act, arg, string, len)
char	*val, *label, *arg, *string;
Widget	p_wt;
XtCallbackProc	(*act)();
int	len;
#endif
{
Widget	label_wt, value_wt;
static Arg	args[10];
int	n;
XtCallbackRec	cb[2];

cb[0].callback=(XtCallbackProc)act;
cb[0].closure=(XtPointer)arg;
cb[1].callback=(XtCallbackProc)NULL;
cb[1].closure=(XtPointer)NULL;

n=0;
if (last_place_widget!=NULL) {
    XtSetArg(args[n], XtNfromVert, last_place_widget); n++;
    }
label_wt=XtCreateManagedWidget(label, labelWidgetClass,
				      p_wt, args, n);

n=0;
if (last_place_widget!=NULL) {
    XtSetArg(args[n], XtNfromVert, last_place_widget); n++;
    }
/*XtSetArg(args[n], XtNfromHoriz, label_wt); n++;*/
XtSetArg(args[n], XtNdataCompression, False); n++;
XtSetArg(args[n], XtNtype, XawAsciiString); n++;
XtSetArg(args[n], XtNuseStringInPlace, True); n++;
XtSetArg(args[n], XtNlength, len); n++;
XtSetArg(args[n], XtNstring, string); n++;
XtSetArg(args[n], XtNcallback, cb); n++;
value_wt=XtCreateManagedWidget(val, asciiTextWidgetClass,
				      p_wt, args, n);

last_place_widget=label_wt;

return(value_wt);
}

/**/
#ifdef M_USE_PROTOS
void curseur_remove  (void)
#else
void curseur_remove()
#endif
{
curseur_on=0;
if (!curseur_delayed) {
  w_update(cur_x,cur_y);
  }
else {
  if (curseur_delayed_Id!=None)
	XtRemoveTimeOut(curseur_delayed_Id);
  }
}

#ifdef M_USE_PROTOS
void curseur_set  (void)
#else
void curseur_set()
#endif
{
curseur_on=1;
if (curseur_delayed_Id!=None)
      XtRemoveTimeOut(curseur_delayed_Id);
curseur_delayed_Id=XtAddTimeOut(50, (XtTimerCallbackProc)curseur_it, NULL);
}

#define MIN(a,b) (a<b?a:b)
#define MAX(a,b) (a>b?a:b)

#ifdef M_USE_PROTOS
void w_update_selection  (int sx, int sy, int ex, int ey)
#else
void w_update_selection(sx, sy, ex, ey)
int	sx, sy, ex, ey;
#endif
{
int	x,y,l,h;

if (sx<0) {
    if (sel_e_x==sel_s_x && sel_e_y==sel_s_y) return;
    if (sel_e_y>sel_s_y) { x=1; l=L_VIDEOTEX; }
    else { x=sel_s_x; l=sel_e_x-sel_s_x; }
    y=sel_s_y; h=sel_e_y-sel_s_y+1;
    sel_s_x=sel_s_y=sel_e_x=sel_e_y=(-1);
    update_zone(ecran_w,x,y,l,h);
    XFlush(dpy);
    return;
    }
	
if (sx<1 || ex>(L_VIDEOTEX+1) || sy<0 || ey>(H_VIDEOTEX-1)) return; /* empty */

if (sel_s_x<0) {	/* nouvelle selection */
    if (ex==sx && ey==sy) return;
    if (ey>sy) { x=1; l=L_VIDEOTEX; }
    else { x=sx; l=ex-sx; }
    y=sy; h=ey-sy+1;
    sel_s_x=sx; sel_s_y=sy; sel_e_x=ex; sel_e_y=ey;
    update_zone(ecran_w,x,y,l,h);
    XFlush(dpy);
    return;
    }

if (sy>sel_s_y)	{			/* reduce to bottom */
    x=1; l=L_VIDEOTEX;
    y=sel_s_y; h=sy-y+1;
    sel_s_x=sx; sel_s_y=sy;
    update_zone(ecran_w,x,y,l,h);
    }
else
if (sy<sel_s_y)	{			/* extend to up */
    x=1; l=L_VIDEOTEX;
    y=sy; h=sel_s_y-sy+1;
    sel_s_x=sx; sel_s_y=sy;
    update_zone(ecran_w,x,y,l,h);
    }
else
if (sy==sel_s_y && sx>sel_s_x) {	/* reduce to right */
    x=sel_s_x; l=sx-sel_s_x;
    y=sel_s_y; h=1;
    sel_s_x=sx; sel_s_y=sy;
    update_zone(ecran_w,x,y,l,h);
    }
else
if (sy==sel_s_y && sx<sel_s_x) {	/* extend to left */
    x=sx; l=sel_s_x-sx;
    y=sel_s_y; h=1;
    sel_s_x=sx; sel_s_y=sy;
    update_zone(ecran_w,x,y,l,h);
    }

if (ey>sel_e_y)	{			/* extend to bottom */
    x=1; l=L_VIDEOTEX;
    y=sel_e_y; h=ey-y+1;
    sel_e_x=ex; sel_e_y=ey;
    update_zone(ecran_w,x,y,l,h);
    }
else
if (ey<sel_e_y)	{			/* reduce to up */
    x=1; l=L_VIDEOTEX;
    y=ey; h=sel_e_y-ey+1;
    sel_e_x=ex; sel_e_y=ey;
    update_zone(ecran_w,x,y,l,h);
    }
else
if (ey==sel_e_y && ex>sel_e_x) {	/* extend to right */
    x=sel_e_x; l=ex-sel_e_x;
    y=sel_e_y; h=1;
    sel_e_x=ex; sel_e_y=ey;
    update_zone(ecran_w,x,y,l,h);
    }
else
if (ey==sel_e_y && ex<sel_e_x) {	/* reduce to left */
    x=ex; l=sel_e_x-ex;
    y=sel_e_y; h=1;
    sel_e_x=ex; sel_e_y=ey;
    update_zone(ecran_w,x,y,l,h);
    }

XFlush(dpy);
}



#ifdef M_USE_PROTOS
void w_update  (int x, int y)
#else
void w_update(x,y)
int	x,y;
#endif
{
update_zone(ecran_w,x,y,1,1);
XFlush(dpy);
}

#ifdef M_USE_PROTOS
void w_update_zone  (int x, int y, int l, int h)
#else
void w_update_zone(x,y,l,h)
int	x,y,l,h;
#endif
{
update_zone(ecran_w,x,y,l,h);
XFlush(dpy);
}

#ifdef M_USE_PROTOS
void update_zone  (Window w, int xx, int yy, int l, int h)
#else
void update_zone(w,xx,yy,l,h)
Window	w;
int	xx,yy,l,h;
#endif
{
t_attribut	att, att_bis;
char		c1, c2;
int		inverse, accent, underline, drcs;
char		txt[3][L_VIDEOTEX+1];
static t_couleurs	fond=Transparent, cara=Transparent;
int		x, y, sub_x;
static Font	font= None;
int		shift_x, shift_y;
int		drcs_x, drcs_y;
int		is_selection;

for (y=yy; y<yy+h; y++) {
  for (x=xx; x<xx+l;) {
    if (y>0 && plan_attrib[x][y].jeu & JEU_JPEG) {
      sub_x=x;
      is_selection=inverse=0;
      XSetClipMask(dpy, ecran_gc, None);
      if (cur_x==x && cur_y==y && curseur_on && !curseur_delayed)
	inverse=clignote_phase?(-1):1;
      if (((y==sel_s_y && x>=sel_s_x) || y>sel_s_y)
	     && ((y==sel_e_y && x<sel_e_x)  || y<sel_e_y ))
	is_selection=1;
      if (inverse || is_selection) {
	XSetForeground(dpy, ecran_gc,
			  SColors[(int)((inverse+is_selection>0)?Blanc:Noir)]);
	XCopyArea(dpy, jpeg_px, ecran_w, ecran_gc,
			 (sub_x-1)*car_larg, y*car_haut,
			 1*car_larg, 1*car_haut,
			 (sub_x-1)*car_larg, y*car_haut);
	XDrawRectangle(dpy, w, ecran_gc, 
		      (sub_x-1)*car_larg, y*car_haut,
		      car_larg-1, car_haut-1);
	x++;
	continue;
	}
      for (x++; x<xx+l && plan_attrib[x][y].jeu & JEU_JPEG; x++) {
	if (  (cur_x==x && cur_y==y && !clignote_phase && curseur_on && !curseur_delayed)
	    ||(((y==sel_s_y && x>=sel_s_x) || y>sel_s_y)
	       && ((y==sel_e_y && x<sel_e_x)  || y<sel_e_y )))
		break;
	}
      XCopyArea(dpy, jpeg_px, ecran_w, ecran_gc, (sub_x-1)*car_larg, y*car_haut,
			 (x-sub_x)*car_larg, 1*car_haut,
			 (sub_x-1)*car_larg, y*car_haut);
      continue;
      }

    if (y==0 && x>=37) {
	c1=status_zone_car[x-37];
	c2=' ';
	att=status_zone_attrib[x-37];
	}
    else {
	att=plan_attrib[x][y];
	c1=plan_car[x][y][0];
	c2=plan_car[x][y][1];
	}
    is_selection=underline=drcs=accent=inverse=0;
	
    shift_x=shift_y=0;
    drcs_x=0;
    drcs_y=(0);

    if (IS_BIS(att.jeu) && (c1==' ' || c1=='\177')) att.jeu=JEU(att.jeu);
    if ((att.status & SET_INVERSION) && JEU(att.jeu)!=1) inverse=!inverse;
    if (att.clignote==Inverse) inverse=!inverse;

    if (screen_mode==MONO_MODE) {
	if (cur_x==x && cur_y==y && !clignote_phase && curseur_on && !curseur_delayed)
	    inverse=!inverse;
	if (   ((y==sel_s_y && x>=sel_s_x) || y>sel_s_y)
	    && ((y==sel_e_y && x<sel_e_x)  || y<sel_e_y)) {
	    is_selection=1;
	    inverse=!inverse;
	    }
	fond=Noir;
	cara=Blanc;
	}
    else {
	fond=att.fond;
	cara=att.caract;
	if (cur_x==x && cur_y==y && !clignote_phase && curseur_on && !curseur_delayed) {
	    fond=Blanc-fond;
	    cara=Blanc-cara;
	    }
	if (   ((y==sel_s_y && x>=sel_s_x) || y>sel_s_y)
	    && ((y==sel_e_y && x<sel_e_x)  || y<sel_e_y)) {
	    fond=Blanc-fond;
	    cara=Blanc-cara;
	    is_selection=1;
	    }
	}

    if ((att.status & SET_MASQUE) && masque_ecran)
	cara=fond;

    if (inverse) {
	t_couleurs c;
	c=fond;
	fond=cara;
	cara=c;
	}
    if (att.clignote==Clignote && !clignote_phase )
	cara=fond;
    if ((c1==' ') && JEU(att.jeu)==0 && (att.mask & SET_DELIMIT)) {
	XSetClipMask(dpy, ecran_gc, None);
	if (screen_mode==DITHER_MODE) {
	    XSetStipple(dpy, ecran_gc, pattern[(int)fond]);
	    XFillRectangle(dpy, w, ecran_gc, 
			      (x-1)*car_larg, y*car_haut,
			      car_larg, car_haut);
	    }
	else {	/* color or mono mode */
	    XSetBackground(dpy, ecran_gc, SColors[(int)fond]);
	    XSetForeground(dpy, ecran_gc, SColors[(int)cara]);
	    if (font!=G02_font) {
		XSetFont(dpy, ecran_gc, G02_font);	/* Lettre */
		font=G02_font;
		}
	    XDrawImageString(dpy, w, ecran_gc,
			     (x-1)*car_larg,
			      y*car_haut+G11_font_info->max_bounds.ascent,
			      &c1, 1);
	    }
	x++;
	continue;
	}
    if (!(IS_BIS(att.jeu) && drcs_flags[JEU(att.jeu)]>0)) {
			/* if not (bis and DRCS already defined) ... 
			   do has a minitel 1B                       */
	if (att.jeu==1) {
	    if (font!=G11_font) {
		XSetFont(dpy, ecran_gc, G11_font);	/* mosaique */
		font=G11_font;
		}
	    }
	else {
	    Font	n_font;

	    if (att.taille==Normale || y<1) n_font=G02_font;
	    else if (att.taille==Double_hauteur) n_font=G02_font12;
	    else if (att.taille==Double_largeur) n_font=G02_font21;
	    else n_font=G02_font22;
	    if (font!=n_font) {
		XSetFont(dpy, ecran_gc, n_font);	/* Lettre */
		font=n_font;
		}
	    }
	}
    else drcs=1;	/* not set if DRCS for this jeu can't be allocate */
    if (y>=1) {
	if (att.partie & PART_HAUT) {
	    shift_y=car_haut;
	    }
	if (att.partie & PART_BAS) {
	    drcs_y=(-1);
	    }
	if (att.partie & PART_DROITE) {
	    shift_x=(-car_larg);
	    drcs_x=(-1);
	    }
	}
    if (!drcs) {	/* touch clip only if not in drcs */
	if (att.taille == Normale || y==0)
	    XSetClipMask(dpy, ecran_gc, None);
	else
	    XSetClipRectangles(dpy, ecran_gc,
				(x-1)*car_larg, y*car_haut,
				clip_rects, 1, YXBanded);
	}
    sub_x=0;
    txt[0][sub_x]=c1;

#ifdef toto
    if (att.jeu==2) {			/* G2 */
	/* txt[0][sub_x]+=0x80; do below */
	if ((att.status & SET_SOULIGNE) && !(att.partie & PART_HAUT)) {
	    underline=1;
	    }
	}
    else
    if (JEU(att.jeu)==1) {		/* G1 */
	}
    else
#endif
    if (att.jeu==0){		/* G0 */
	if (c2!=' ') {			/* lettre + accent */			
	    txt[1][sub_x]=c2+0x80;		/* accent */
	    accent=1;
	    }
	}
	
    if (JEU(att.jeu)==0 || att.jeu==2)		/* G2, G0 ou G0' */
	if ((att.status & SET_SOULIGNE) && !(att.partie & PART_HAUT)) {
	    underline=1;
	}
    if ((att.status & SET_MASQUE) && masque_ecran) {
	underline=accent=drcs=0;	/* rien ne sert de rien marquer !! */
					/* mais il faut marquer le fond !! */
	}
    if (att.clignote==Clignote && !clignote_phase )
	underline=accent=drcs=0;
    do {

	if (underline) {
	    txt[2][sub_x]=(char)0x1f;		/* souligne */
	    }
	else {
	    txt[2][sub_x]=(char)' ';
	    }
	if (att.jeu==1 && (att.status & SET_SEPARE))
	    txt[0][sub_x]+=0x80;
    	else if (att.jeu==2)			/* G2 */
	    txt[0][sub_x]+=0x80;

	sub_x++;
	if (cur_x==x && cur_y==y && curseur_on && !curseur_delayed) {
	    x++;
	    break;
	    }
	x++;
	if (y==0 && x>=37) {
	    c1=status_zone_car[x-37];
	    c2=' ';
	    att_bis=status_zone_attrib[x-37];
	    }
	else {
	    c1=plan_car[x][y][0];
	    c2=plan_car[x][y][1];
	    att_bis=plan_attrib[x][y];
	    }
	if (IS_BIS(att_bis.jeu) && (c1==' ' || c1=='\177'))
	    att_bis.jeu=JEU(att_bis.jeu);
	txt[0][sub_x]=c1;
	/* txt[1][sub_x]=c2; do not concat accentuated charac. */
	if (att_bis.taille!=Normale || att.taille!=Normale) break;
	if (   ((y==sel_s_y && x>=sel_s_x) || y>sel_s_y)
	    && ((y==sel_e_y && x<sel_e_x)  || y<sel_e_y)) {
	    if (!is_selection) break;
	    }
	else if (is_selection) break;
	/* if jpeg zone */
	if (   att.jeu!=att_bis.jeu
	    || c2!=' '
	    || accent
	    || att.fond!=att_bis.fond
	    || att.caract!=att_bis.caract
	    || att.clignote!=att_bis.clignote
	    || (att.status & SET_INVERSION)!=(att_bis.status & SET_INVERSION)
	    || (att.status & SET_SOULIGNE)!=(att_bis.status & SET_SOULIGNE)) {
		break;
		}
      } while (x<xx+l);
    if (screen_mode==DITHER_MODE) {

	if (drcs) XSetClipMask(dpy, ecran_gc, None);
	XSetStipple(dpy, ecran_gc, pattern[(int)fond]);
	XFillRectangle(dpy, w, ecran_gc, 
		      (x-sub_x-1)*car_larg, y*car_haut,
		      car_larg*sub_x, car_haut);
	XSetStipple(dpy, ecran_gc, pattern[(int)cara]);
	if (fond==cara) continue;

	if (drcs) {
	    int	i;
	    for (i=0; i<sub_x; i++) {
		XSetClipMask(dpy, ecran_gc,
			      gbis[att.taille][JEU(att.jeu)][txt[0][i]-'!']);
		XSetClipOrigin(dpy, ecran_gc,
			      (x-sub_x-1-drcs_x+i)*car_larg,
			      (y-drcs_y)*car_haut);
		XFillRectangle(dpy, w, ecran_gc, 
			      (x-sub_x-1+i)*car_larg, y*car_haut,
			      car_larg, car_haut);
		}
	    if (underline) XSetClipMask(dpy, ecran_gc, None);
	    }
	else {
	    XDrawString(dpy, w, ecran_gc,
		  (x-sub_x-1)*car_larg+shift_x,
		  y*car_haut+G11_font_info->max_bounds.ascent+shift_y,
		  &txt[0][0], sub_x);
	    if (accent) {
		XDrawString(dpy, w, ecran_gc,
		      (x-sub_x-1)*car_larg+shift_x,
		      y*car_haut+G11_font_info->max_bounds.ascent+shift_y,
		      &txt[1][0], sub_x);
		}
	    }
	if (underline) {
	    XDrawString(dpy, w, ecran_gc,
		  (x-sub_x-1)*car_larg+shift_x,
		  y*car_haut+G11_font_info->max_bounds.ascent+shift_y,
		  &txt[2][0], sub_x);
	    }
	}
      else {	/* using colors */
	if (drcs) {
	    int	i;
	    XSetClipMask(dpy, ecran_gc, None);
	    XSetForeground(dpy, ecran_gc, SColors[(int)fond]);
	    XFillRectangle(dpy, w, ecran_gc, 
			  (x-sub_x-1)*car_larg, y*car_haut,
			  car_larg*sub_x, car_haut);
	    if (fond==cara) continue;
	    XSetForeground(dpy, ecran_gc, SColors[(int)cara]);
	    for (i=0; i<sub_x; i++) {
		XSetClipMask(dpy, ecran_gc,
			      gbis[att.taille][JEU(att.jeu)][txt[0][i]-'!']);
		XSetClipOrigin(dpy, ecran_gc,
			      (x-sub_x+i-1-drcs_x)*car_larg,
			      (y-drcs_y)*car_haut);
		XFillRectangle(dpy, w, ecran_gc, 
			      (x-sub_x+i-1)*car_larg, y*car_haut,
			      car_larg, car_haut);
		}
	    if (underline) {
		XSetClipMask(dpy, ecran_gc, None);
		XSetBackground(dpy, ecran_gc, SColors[(int)fond]);
		}
	    }
	else {
	    XSetForeground(dpy, ecran_gc, SColors[(int)cara]);
	    XSetBackground(dpy, ecran_gc, SColors[(int)fond]);
	    XDrawImageString(dpy, w, ecran_gc,
			  (x-sub_x-1)*car_larg+shift_x,
			  y*car_haut+G11_font_info->max_bounds.ascent+shift_y,
			  &txt[0][0], sub_x);
	    if (fond==cara) continue;
	    if (accent) {
		XDrawString(dpy, w, ecran_gc,
			      (x-sub_x-1)*car_larg+shift_x,
			      y*car_haut+G11_font_info->max_bounds.ascent+shift_y,
			      &txt[1][0], sub_x);
		}
	    }
	if (underline) {
	    XDrawString(dpy, w, ecran_gc,
			  (x-sub_x-1)*car_larg+shift_x,
			  y*car_haut+G11_font_info->max_bounds.ascent+shift_y,
			  &txt[2][0], sub_x);
	    }
	}	/* else screen_mode */
    } /* end for lignes */
  } /*end for colonnes */
}

#ifdef M_USE_PROTOS
void w_bell  (void)
#else
void w_bell()
#endif
{
XBell(dpy,50);
XFlush(dpy);
}

#ifdef M_USE_PROTOS
void w_clignote  (void)
#else
void w_clignote()
#endif
{
int	x,y,sx;

clignote_phase= !clignote_phase;
for (y=0; y<H_VIDEOTEX;y++)
    for (x=1; x<=L_VIDEOTEX;x++)
	if (plan_attrib[x][y].clignote==Clignote) {
		/* search all same char follow the this one */
	    for(sx=x++; x<=L_VIDEOTEX
		      && plan_attrib[x][y].clignote==Clignote; x++);
	    update_zone(ecran_w, sx, y, x-sx, 1);
	    x--;
	    }
for (x=0; x<4;x++)
    if (status_zone_attrib[x].clignote==Clignote)
	update_zone(ecran_w, x+37, 0, 1, 1);
update_zone(ecran_w, cur_x, cur_y, 1, 1);
(void)XtAddTimeOut(500, (XtTimerCallbackProc)w_clignote, NULL);

if (player_mode!='S')
    set_marker(marker_wt);
XFlush(dpy);
}

#ifdef M_USE_PROTOS
void w_masque  (void)
#else
void	w_masque()
#endif
{
}
#ifdef M_USE_PROTOS
void w_unmasque  (void)
#else
void	w_unmasque()
#endif
{
}

#ifdef M_USE_PROTOS
void w_scroll  (int x, int y, int xx, int yy, int l, int h)
#else
void	w_scroll(x,y, xx,yy, l,h)
int	x,y, xx,yy, l,h;
#endif
{
int	xc,yc, xxc, yyc, lc, hc;

lose_select_proc(ecran_wt, NULL);
xc=(x-1)*car_larg;	yc=y*car_haut;
xxc=(xx-1)*car_larg;	yyc=yy*car_haut;
lc=l*car_larg;		hc=h*car_haut;
XSetClipMask(dpy, ecran_gc, None);
XCopyArea(dpy, ecran_w, ecran_w, ecran_gc, xc,yc, lc,hc, xxc,yyc);
if (may_have_jpeg_flag) {
  XCopyArea(dpy, jpeg_px, jpeg_px, ecran_gc, xc,yc, lc,hc, xxc,yyc);
  }
if (!fast_scroll)
    XSync(dpy, False);
}


#ifdef M_USE_PROTOS
void w_set_mode  (char mode)
#else
void	w_set_mode(mode)
char	mode;
#endif
{
switch  (mode) {
case 'D':
    dither=1;
    XSetFillStyle(dpy, ecran_gc,FillOpaqueStippled);
    screen_mode=DITHER_MODE;
    SColors=NetB;
    XSetForeground(dpy, ecran_gc, Pblack);
    XSetBackground(dpy, ecran_gc, Pwhite);
    break;
case 'C':
    dither=0;
    XSetFillStyle(dpy, ecran_gc,FillSolid);
    screen_mode=COLOR_MODE;
    SColors=Colors;
    break;
case 'G':
    dither=0;
    XSetFillStyle(dpy, ecran_gc,FillSolid);
    screen_mode=GREY_MODE;
    SColors=Greys;
    break;
case 'N':
    dither=0;
    XSetFillStyle(dpy, ecran_gc,FillSolid);
    screen_mode=MONO_MODE;
    SColors=NetB;
    break;
default:
    fprintf(stderr,"Unknow screen mode %c\n",mode);
    }
w_update_zone(1,0, L_VIDEOTEX, L_VIDEOTEX);
}

#ifdef M_USE_PROTOS
void set_input_from_file  (void)
#else
void	set_input_from_file()
#endif
{

if (play_to!=None) {
    XtRemoveTimeOut(play_to);
    play_to=None;
    }
if (file_id!=None) {
    XtRemoveInput(file_id);
    file_id=None;
    }

if (save_file<0 || player_mode!='P') {	/* if no more to read */
    wait_for_play=1;
    return;
    }

if (replay_speed>='9') {
    file_id=XtAddInput(save_file, (XtPointer)XtInputReadMask,
				  (XtInputCallbackProc)out_loop, NULL);
    wait_for_play=1;
    return;
    }

if (wait_for_play) {
    file_id=XtAddInput(save_file, (XtPointer)XtInputReadMask,
				  (XtInputCallbackProc)w_wait_for_play, NULL);
    }
else {
    int	res;
    res='9'-replay_speed;
    play_to=XtAddTimeOut(res, (XtTimerCallbackProc)w_play_flow, NULL);
    }
}

#ifdef M_USE_PROTOS
void w_wait_for_play  (void)
#else
void	w_wait_for_play()
#endif
{
if (replay_speed>='9') {
    set_input_from_file();
    return;
    }
wait_for_play=0;
set_input_from_file();
}

#ifdef M_USE_PROTOS
void w_wait_for_input  (void)
#else
void	w_wait_for_input()
#endif
{
if (in_to!=None) {
    XtRemoveTimeOut(in_to);
    in_to=None;
    }

if (smooth_in && connect_on == VXX_COM) {
    if (externe_id!=None) {
	XtRemoveInput(externe_id);
	externe_id=None;
	}
    wait_for_input=0;
    w_input_flow();
    }
else {
    int	   	  ic;
    unsigned char c;

    wait_for_input=1;
    if (in_fd<0 && externe_id!=None) {
	XtRemoveInput(externe_id);
	externe_id=None;
	return;
	}
    if (in_fd>=0 && externe_id==None)
	externe_id=XtAddInput(in_fd,
			      (XtPointer)(XtInputReadMask|XtInputExceptMask),
			      (XtInputCallbackProc)w_wait_for_input,
			      NULL);

    if ((ic=getinput())>=0) {
	c=(unsigned char)ic;
	getcar(c, 1);
	}


    }
}


#ifdef M_USE_PROTOS
void w_play_flow  (void)
#else
void	w_play_flow()
#endif
{
int	res;
unsigned char c;

play_to=None;
if ((res=read(save_file, &c, 1))<=0) {	/*try file*/
    if (res<0) { 	/* no car read */
	if (errno!=EWOULDBLOCK) {	/* error */
	    w_stop_file();
	    wait_for_play=1;
	    set_input_from_file();
	    return;
	    }
			    /* EWOULDBLOCK */
	}
    else {	/* EOF */
	w_stop_file();
	wait_for_play=1;
	set_input_from_file();
	return;
	}
    }
else {
    posit_in_file++;
    write(loop1200[1], &c, 1);
    }
set_input_from_file();
}

#ifdef M_USE_PROTOS
void w_input_flow  (void)
#else
void	w_input_flow()
#endif
{
int	res;
unsigned char c;

in_to=None;

if (!smooth_in && connect_on == VXX_COM) {
    w_wait_for_input();
    return;
    }

if ((res=getinput())<0) {	/*try file*/
    if (externe_id!=None) {
	XtRemoveInput(externe_id);
	externe_id=None;
	}
    wait_for_input=1;
    if (in_fd>=0)
	externe_id=XtAddInput(in_fd,
			      (XtPointer)(XtInputReadMask|XtInputExceptMask),
				     (XtInputCallbackProc)w_wait_for_input,
				     NULL);
    return;
    }

c=res;
write(loop1200[1], &c, 1);

in_to=XtAddTimeOut(2, (XtTimerCallbackProc)w_input_flow, NULL);
		/* 2 ms is the best on Sparc */
}

#ifdef M_USE_PROTOS
void dispatch_win  (void)
#else
void	dispatch_win()
#endif
{
XtMainLoop();
return;
}

#ifdef M_USE_PROTOS
void evenement_entre_widget  (Widget w, char *client_data, XEvent *pevent)
#else
void evenement_entre_widget (w, client_data, pevent)
Widget w;
char *client_data;
XEvent *pevent;
#endif
{
    XSetInputFocus (XtDisplay (w), XtWindow (w), RevertToParent, CurrentTime);
}

#ifdef M_USE_PROTOS
void refresh_ecran  (Widget wt, char *client_data, XEvent *event, Boolean *ctd)
#else
void	refresh_ecran(wt, client_data, event, ctd)
Widget wt;
char *client_data;
XEvent *event;
Boolean	*ctd;
#endif
{
XExposeEvent *eevent;
XGraphicsExposeEvent *geevent;
XNoExposeEvent *neevent;
int x,y,l,h;


eevent=	(XExposeEvent *)event;
geevent=(XGraphicsExposeEvent *)event;
neevent=(XNoExposeEvent *)event;

switch(event->type) {
case	Expose:
    x=eevent->x/car_larg+1;
    y=eevent->y/car_haut;
    l=eevent->width/car_larg+2;
    h=eevent->height/car_haut+2;
    if (x>L_VIDEOTEX) x=L_VIDEOTEX;
    if (y>=H_VIDEOTEX) y=H_VIDEOTEX-1;
    if (x+l-1>L_VIDEOTEX) l=L_VIDEOTEX-x+1;
    if (y+h-1>=H_VIDEOTEX) h=H_VIDEOTEX-y;

    update_zone(eevent->window, x,y,l,h);
    XFlush(dpy);
    *ctd=False;
    break;
case	NoExpose:
/*
    fprintf(stderr,"No Expose\n");
    */
    *ctd=False;
    break;
case	GraphicsExpose:
    x=geevent->x/car_larg+1;
    y=geevent->y/car_haut;
    l=geevent->width/car_larg+2;
    h=geevent->height/car_haut+2;
    /*fprintf(stderr,"%x V %x graphic expose at %d, %d, %d, %d\n",print_px,geevent->drawable,x,y,l,h);*/
    if (x>L_VIDEOTEX) x=L_VIDEOTEX;
    if (y>=H_VIDEOTEX) y=H_VIDEOTEX-1;
    if (x+l-1>L_VIDEOTEX) l=L_VIDEOTEX-x+1;
    if (y+h-1>=H_VIDEOTEX) h=H_VIDEOTEX-y;

    update_zone(geevent->drawable, x,y,l,h);
    XFlush(dpy);
    *ctd=False;
    break;
default:
/*
    fprintf(stderr,"Event Default 0x%x\n",event->type);
    */
    break;
    }

}

#ifdef M_USE_PROTOS
void w_copie_ecran  (int mode)
#else
void	w_copie_ecran(mode)
int	mode;		/* 0: Francais; 1: Americain */
#endif
{
int	i;
char	cmd[256];
FILE	*fp;
static	t_attribut  att_N_B= {Blanc, Noir, Normale, Fixe,
			0, PART_NORM, 0, 0, SET_COURANT};
static	t_attribut  att_B_N= {Noir, Blanc, Normale, Fixe,
			0, PART_NORM, 0, 0, SET_COURANT};
static unsigned char	sep[3]="\023 ";
int	status;
int	x,y;

status_zone_car[1]='R';
status_zone_attrib[1]=att_N_B;
w_update(38,0);


nbr_imp_en_cours++;


tmpfile_name=tempnam("/tmp", NULL);
if ((fp=fopen(tmpfile_name, "w")) == NULL) {
	perror("can't create print file");
	return;
	}

status=0;

switch (mode) {
case 0:
case 1:
    if (print_px==None) {
      print_px=XCreatePixmap(dpy, ecran_w, ew_width, ew_height, depth);
      if (print_px==None) {
	show_info('4', "Can't allocate Pixmap to print screen. Cancelled");
	break;
	}
      }
    clignote_phase=1;
    update_zone(print_px, 1, 0, L_VIDEOTEX, H_VIDEOTEX);
    status=Window_Dump_From_Pixmap (dpy, screen, ecran_w, print_px, fp);
    sprintf(cmd, commandeImpress, tmpfile_name);
    break;
case 2:
    sprintf(cmd, "date > %s", tmpfile_name);
    putc('\n', fp);
    for (y=0; y<H_VIDEOTEX && !status ;y++) {
	for (x=1; x<=L_VIDEOTEX && !status ;x++) {
	    if (putc(plan_car[x][y][0], fp)==EOF) {
		status=(-1);
		break;
		}
	    }
	putc('\n', fp);
	}
    sprintf(cmd, commandeCopieTexte, tmpfile_name);
    break;
default:
    status=(-1);
    }
fclose(fp);


if (status) {
    unlink(tmpfile_name);
    show_info('5', "Erreur lors de la saisie de l'image\nimpression annulee");
    nbr_imp_en_cours--;
    if (nbr_imp_en_cours<=0) {
	status_zone_car[1]=' ';
	status_zone_attrib[1]=att_B_N;
	w_update(38,0);
	nbr_imp_en_cours=0;
	}
    sep[1]=0x5C;	 /* acquitte */
    write_from(0x53, sep, 2);
    return;
    }

XSync(dpy,0);

if ((i=fork())<0) {
    unlink(tmpfile_name);
    show_error('5', "can't copy screen; fork() error");
    return;
    }

if (i>0) {
    return;
    }

close(XConnectionNumber(dpy));
dup2(2, 1);
execlp("sh", "sh", "-c", cmd, NULL);
quitte(-1);
}

#ifdef M_USE_PROTOS
void w_minitel_status  (int sts)
#else
void	w_minitel_status(sts)
int	sts;
#endif
{
static	t_attribut  att_N_B= {Blanc, Noir, Normale, Fixe,
			0, PART_NORM, 0, 0, SET_COURANT};
static	t_attribut  att_N_B_C= {Blanc, Noir, Normale, Clignote,
			0, PART_NORM, 0, 0, SET_COURANT};
switch (sts) {
    case ST_LOCAL:
	status_zone_car[2]='F';
	status_zone_attrib[2]=att_N_B;
	break;
    case ST_IDENT:
	status_zone_car[2]='T';
	status_zone_attrib[2]=att_N_B_C;
	break;
    case ST_DIST:
	status_zone_car[2]='T';
	status_zone_attrib[2]=att_N_B;
	break;
    case ST_WAIT:
	status_zone_car[2]='W';
	status_zone_attrib[2]=att_N_B_C;
	break;
    case ST_DIAL:
	status_zone_car[2]='C';
	status_zone_attrib[2]=att_N_B_C;
	break;
    case ST_CONNECT:
	status_zone_car[2]='C';
	status_zone_attrib[2]=att_N_B;
	break;
    default:
	status_zone_car[2]='X';
	status_zone_attrib[2]=att_N_B;
	break;
    }
w_update(39,0);

if (sts==ST_CONNECT && timer_it_id==None) {
    int n;
    Arg	args[2];

    timer_value[0]=timer_value[1]=timer_value[2]=0;
    n=0;
    XtSetArg(args[n], XtNlabel, "00:00"); n++;
    XtSetValues(timer_wt, args, n);
    timer_it_id=XtAddTimeOut(1000, (XtTimerCallbackProc)timer_it, NULL);
    }
else if (sts!=ST_CONNECT && timer_it_id!=None) {
    XtRemoveTimeOut(timer_it_id);
    timer_it_id=None;
    }
}

#ifdef M_USE_PROTOS
void *w_set_input  (int fd, void (*fct) (/* ??? */))
#else
void	*w_set_input(fd, fct)
int	fd;
void	(*fct)();
#endif
{
if (fct) 
    return((void *)XtAddInput(fd, (XtPointer)XtInputReadMask,
				  (XtInputCallbackProc)fct, NULL));
else
    return((void *)XtAddInput(fd, (XtPointer)XtInputReadMask,
				  (XtInputCallbackProc)out_loop, NULL));
}

#ifdef M_USE_PROTOS
void w_del_input  (void *id)
#else
void	w_del_input(id)
void	*id;
#endif
{
XtRemoveInput((XtInputId)id);
}

#ifdef M_USE_PROTOS
void w_change_input  (void)
#else
void	w_change_input()
#endif
{
/*error("change_input ctrlf %d, ctrls %d\n", ctrl_flag, ctrl_sock);*/
if (ctrl_flag && (ctrl_sock<0)) {
	XtRemoveInput(ctrl_id);
	ctrl_flag=0;
	}
else if (!ctrl_flag && (ctrl_sock>=0)) {
	/* wait on read and except input because OOB data may arrived */
	/* normaly they all should arrived on read flow because SO_OOBINLINE */
	/* socket option but may have pbm on some systems. In this case the  */
	/* OOB will be processed asynchronously but it better than nothing   */
	/* for now */
	ctrl_id=XtAddInput(ctrl_sock,
			   (XtPointer)(XtInputReadMask|XtInputExceptMask),
			   (XtInputCallbackProc)ctrl_modem, NULL);
	ctrl_flag=1;
	}

if (out_id != None) {
    if (out_fd != out_fd_is) {
	XtRemoveInput(externe_id);
	if (out_fd > (-1))
	    out_id=XtAddInput(out_fd, (XtPointer)XtInputWriteMask,
				      (XtInputCallbackProc)write_buf, NULL);
	else
	    out_id=None;
	out_fd_is=out_fd;
	}
    }
w_wait_for_input();
/*error("change_input_return ctrlf %d, ctrls %d\n", ctrl_flag, ctrl_sock);*/
}

#ifdef M_USE_PROTOS
void out_loop  (void)
#else
void	out_loop()
#endif
{
int		ic;
unsigned char	c;

if ((ic=getnext())>=0) {
    c=ic;
    getcar(c, 1);
    }

}

#ifdef _ANSI_C_
void	show_info(int level, ...)
#else
void	show_info(va_alist)
va_dcl
#endif
{
va_list		args;
static	char	buf[1024];
char	*fmt;
#ifdef _ANSI_C_
va_start(args, level);
#else
char	level='0';

va_start(args);
level=va_arg(args, int);
#endif
fmt=va_arg(args, char *);
vsprintf(buf, fmt, args);
va_end(args);

log_info(level, buf);

if ((level<user_level && level<'4') || level>='@') return;

up_pop_widget(inform_cancel_wt, read_valide_wt, pop_inform_wt, inform_wt,
			   "Information", buf, "*");
XFlush(dpy);
}

#ifdef _ANSI_C_
void show_error  (int level, ...)
#else
void	show_error(va_alist)
va_dcl
#endif
{
va_list		args;
static	char	buf[1024];
char	*fmt;
#ifdef _ANSI_C_
va_start(args, level);


#else
char	level='0';

va_start(args);
level=va_arg(args, int);
#endif

fmt=va_arg(args, char *);
vsprintf(buf, fmt, args);
va_end(args);

if (errno<sys_nerr) {
    strcat(buf, " : ");
    strcat(buf, sys_errlist[errno]);
    }

log_info(level, buf);

if ((level<user_level && level<'4') || level>='@') return;
up_pop_widget(inform_cancel_wt, read_valide_wt, pop_inform_wt, inform_wt,
			   "Erreur", buf, "!");
XFlush(dpy);
}


#ifdef M_USE_PROTOS
RETSIGTYPE fin_impression  (void)
#else
RETSIGTYPE	fin_impression()
#endif
{
static unsigned char	sep[3]="\023 ";
static	t_attribut  att_B_N= {Noir, Blanc, Normale, Fixe,
			0, PART_NORM, 0, 0, SET_COURANT};
int	foo;

if (wait(&foo)==teleinfo_pid) {
    end_of_teleinfo(teleinfo_pid);
    return;
    }

unlink(tmpfile_name);

nbr_imp_en_cours--;
if (nbr_imp_en_cours<=0) {
    status_zone_car[1]=' ';
    status_zone_attrib[1]=att_B_N;
    {					/* no X command in signal handler !! */
	unsigned char   ms[2];
	ms[0]=ASN_REFRESH_STATUS;
	write(to_fd, ms, 1);
    }
    nbr_imp_en_cours=0;
    }

sep[1]=0x5C;	 /* acquitte */
write_from(0x53, sep, 2);

}


#ifdef M_USE_PROTOS
int check_attrib  (t_attribut *src, int x, int y, int flag)
#else
int	check_attrib(src, x, y, flag)
t_attribut	*src;
int	x,y;
int	flag;
#endif
{
t_attribut	atr;

atr=plan_attrib[x][y];
if (atr.jeu==1
    || (atr.jeu==2 && plan_car[x][y][1]==' ')
    || (atr.mask & SET_DELIMIT)
    || (!isalpha(plan_car[x][y][0]) && !(isdigit(plan_car[x][y][0]) && flag))
    || (atr.caract!=src->caract)
    || (atr.taille!=src->taille)
    || (atr.clignote!=src->clignote)
    || ((atr.status & SET_INVERSION)!=(src->status & SET_INVERSION)))
	return(0);
return(1);
}


#ifdef M_USE_PROTOS
void drcs_define  (int c, int jeu, unsigned char *bitm, int quick)
#else
void	drcs_define(c, jeu, bitm, quick)
int	c;
int	jeu;
unsigned char	*bitm;
int	quick;
#endif
{
XImage	*img;
int	i, l, h, ml, mh;
int	x,y;
int	sx;

if (c<=' ' || c>='\177') return;

if (drcs_flags[jeu]<0) return;	/* Bitmap had not couldn't been allocate */
if (drcs_flags[jeu]==0) {	/* Bitmap not already defined */
    int	taille;
    int	 c, l, h;

    drcs_flags[jeu]=1;	/* Say bitmap created */
    XSetForeground(dpy, drcs_gc, 0);
    for (taille=0; taille<((jeu==0)?4:1); taille++) {
	l=((taille>=Double_largeur)?2:1)*car_larg;
	h=((taille==Double_hauteur || taille==Double_taille)?2:1)*car_haut;
	for (c=0; c<94; c++) {
	    if  ((gbis[taille][jeu][c]= XCreatePixmap(dpy, ecran_w,
						    l, h, 1L))==None) {
		fprintf(stderr, "Can't create bitmap for DRCS %d,%d,%d\n",
				taille, jeu, c);
		show_info('5',"Can't create bitmap for DRCS jeu %d\n\
Minitel will ignore it", jeu);
		drcs_flags[jeu]=(-1);	/* Say impossible to create bitmaps */
		XSetForeground(dpy, drcs_gc, 1);
		return;				/* abort*/
		}
	    else
		XFillRectangle(dpy, gbis[taille][jeu][c], drcs_gc, 0,0, l, h);
	    }
	}
    XSetForeground(dpy, drcs_gc, 1);
    }

/*for (i=0; i<10; i++) error("%x\n", bitm[i]);*/
bcopy((char *)bitm, (char *)&gbis_c[jeu][c-'!'][0], 10*sizeof(char));
for (i=0; i<((jeu==0)?4:1); i++) {

    l=((i>=Double_largeur)?2:1)*car_larg;
    ml=l/8;
    h=((i==Double_hauteur|| i==Double_taille)?2:1)*car_haut;
    mh=h/10;

    error("drcs define %d car %x jeu %d %dx%d\n", i, c, jeu, l, h);
    if ((img=XGetImage(dpy, gbis[i][jeu][c-'!'], 0,0, l,h, 1L, XYPixmap))
								    ==NULL) {
	fprintf(stderr,"Can't allocate image to redefine %d,%d,%d\n",i,jeu,c);
	return;
	}
    for (y=0; y<h; y++)	{ /* define caractere */
	for (x=0; x<l; x++) {
	    XPutPixel(img, x, y, (bitm[y/mh] & (0x80>>(x/ml)))?1:0);
	    /*error("%1d", (bitm[y/mh] & (0x80>>(x/ml)))?1:0);*/
	    }
	/*error("\n");*/
	}

    XPutImage(dpy, gbis[i][jeu][c-'!'], drcs_gc, img, 0,0, 0,0, l, h);
    XDestroyImage(img); 
    }
if (!quick) {
  for (y=0; y<H_VIDEOTEX;y++)	/* refresh all part of caractere */
      for (x=1; x<=L_VIDEOTEX;x++)
	  if (plan_car[x][y][0]==c
	      && plan_attrib[x][y].jeu==(jeu | JEU_BIS_MSK)) {
		  /* search all same char follow the this one */
	      for(sx=x++; x<=L_VIDEOTEX && plan_car[x][y][0]==c
			&& plan_attrib[x][y].jeu==(jeu | JEU_BIS_MSK);x++);
	      update_zone(ecran_w, sx, y, x-sx, 1);
	      x--;
	      }
  XFlush(dpy);
  }
}

#ifdef M_USE_PROTOS
void timer_it  (void)
#else
void	timer_it()
#endif
{
int n;
Arg	args[2];
char	buf[10];

timer_it_id=XtAddTimeOut(1000, (XtTimerCallbackProc)timer_it, NULL);
if ((++timer_value[0])>59) {
    timer_value[0]=0;
    if ((++timer_value[1])>59) {
	timer_value[1]=0;
	if ((++timer_value[2])>24) {
	    timer_value[2]=0;
	    }
	}
    }
if (timer_value[2]>0)
    sprintf(buf,"%02d:%02d:%02d", timer_value[2],
				  timer_value[1], timer_value[0]);
else
    sprintf(buf,"%02d:%02d", timer_value[1], timer_value[0]);
n=0;
XtSetArg(args[n], XtNlabel, buf); n++;
XtSetValues(timer_wt, args, n);
}

#ifdef M_USE_PROTOS
void delete_window_hdl  (Widget wt, XtPointer pt, XClientMessageEvent *event, Boolean *flag)
#else
void	delete_window_hdl(wt, pt, event, flag)
Widget		wt;
XtPointer	pt;
XClientMessageEvent	*event;
Boolean		*flag;
#endif
{
if (event->type!=ClientMessage) return;
if ((event->message_type == wm_protocols)
    && (event->data.l[0] == wm_delete_window)) {
    if (wt==toplevel) w_quitte(0);	/* main window quitte */
					/* else popup window unpost */
    if (wt==pop_read_wt || wt==pop_confirm_wt || wt==pop_pass_wt
			|| wt==pop_inform_wt) {	/* ialog widget */
	read_cancel(wt, wt, NULL);
	return;
	}
    if (wt==pop_control_wt || wt==pop_service_wt || wt==pop_player_wt 
#ifdef	ClientX25
			   || wt==pop_x25_wt
#endif
			) {
	XtPopdown(wt);
	return;
	}
    w_quitte(0);		/* else quit anyway */

    }
}

#ifdef M_USE_PROTOS
void configure_popup  (Widget wt, int t_f)
#else
void	configure_popup(wt, t_f)
Widget	wt;
int	t_f;		/* transient_for ? obselete */
#endif
{
/*
XWMHints	*xwmh;
*/
Window		wt_w;

wt_w=XtWindow(wt);

if (had_d_w) {
    (void)XSetWMProtocols(dpy, wt_w, &wm_delete_window, 1);
    XtAddEventHandler(wt, NoEventMask, True, (XtEventHandler)delete_window_hdl,
			  NULL);
    }
}

#ifdef _ANSI_C_
void log_info  (int level, ...)
#else
void	log_info(va_alist)
va_dcl
#endif
{
va_list		args;
static	char	buf[1024];
char	*fmt;
int	n, res;
Arg	xargs[2];
XawTextBlock	txt;
Widget	tmp_wt;
XawTextPosition	last;
#ifdef _ANSI_C_
va_start(args, level);
#else
char	level='0';

va_start(args);
level=va_arg(args, int);
#endif
fmt=va_arg(args, char *);
vsprintf(buf, fmt, args);
strcat(buf, "\n");
va_end(args);

if (level!='5' && (user_level<level || level<'5')
    && !(level>='@' && user_level>=(level-0x10))) return;

txt.firstPos=0;
txt.length=strlen(buf);
txt.ptr=buf;
txt.format=FMT8BIT;

if (!(tmp_wt=XtNameToWidget(log_wt, "value"))) return;
last=32000;		/* set max length to 32000 */
if ((res=XawTextReplace(tmp_wt, last, last, &txt)) == XawPositionError) {
    n=0;		/* if last is no away the end of buffer, set buf as
		       new text in buffer 
		    */
    XtSetArg(xargs[n], XtNstring, buf); n++;
    XtSetValues (tmp_wt, xargs, n);
    }
else if (res== XawEditError) return;
XawTextSetInsertionPoint(tmp_wt, (XawTextPosition)last);
if (log_popup){
    XtPopup (pop_log_wt, XtGrabNone);
    configure_popup(pop_log_wt, 1);
    }

XFlush(dpy);
}

#ifdef _ANSI_C_
void log_error  (int level, ...)
#else
void	log_error(va_alist)
va_dcl
#endif
{
va_list		args;
static	char	buf[1024];
char	*fmt;
#ifdef _ANSI_C_
va_start(args, level);
#else
char	level='0';

va_start(args);
level=va_arg(args, int);
#endif
fmt=va_arg(args, char *);
vsprintf(buf, fmt, args);
va_end(args);

if ((user_level<level || level<'5')
    && !(level>='@' && user_level>=(level-0x10))) return;

if (errno<sys_nerr) {
    strcat(buf, " : ");
    strcat(buf, sys_errlist[errno]);
    }
log_info(level, buf);
}


#ifdef M_USE_PROTOS
void add_font_path_fct  (void)
#else
void	add_font_path_fct()
#endif
{
int	n;
int	i;
char	**fp;
char	**fps;

error("Add font path\n");
fp=XGetFontPath(dpy, &n);
for (i=0; i<n; i++) {
    if (!strcmp(fp[i], add_font_path))
	break;
    }
if (i==n) {
    if (!(fps=(char **)malloc(sizeof(char *)*n+1))) {
	perror("add font path malloc ");
	exit(-1);
	}
    for (i=0; i<n; i++)
	fps[i]=fp[i];
    fps[i++]=add_font_path;
    XSetFontPath(dpy, fps, i);
    XSync(dpy,False);
    free(fps);
    }
}


#ifdef M_USE_PROTOS
int buf_write_out  (int fd, char *buf, int len)
#else
int	buf_write_out(fd, buf, len)
int	fd;
char	*buf;
int	len;
#endif
{
t_write_buf	*elm;

if (out_fd<0) return (0);

if (!(elm = (t_write_buf *)malloc( sizeof(*elm)		/* struct */
				  + sizeof(char)*len	/* +buffer len */
				   -sizeof(elm->data)))) { /* -data in struct */
    perror("buf_write_out buffer allocation error");
    return (0);
    }
elm->next=NULL;
elm->len=len;
bcopy((char *)buf, (char *)elm->data, len);

if (!(root_write_buf))
    root_write_buf=elm;
else
    last_write_buf->next=elm;
last_write_buf=elm;

if (out_id==None) {
    out_id=XtAddInput(out_fd, (XtPointer)XtInputWriteMask,
			      (XtInputCallbackProc)write_buf, NULL);
    out_fd_is=out_fd;
    }

return (len);
}

/* write the buffer struct pointed by 'root_write_buf' if there is place in 
   output filedescriptor. If out is pipe write what pipe is able to contain
   without block
*/
#ifdef M_USE_PROTOS
void write_buf  (void)
#else
void	write_buf()
#endif
{
if (root_write_buf) {
    int	len;
    int	err;
    long	 max;

#if defined ( _PC_PIPE_BUF ) && defined ( FIONREAD )
    if (out_fd==loop[1]) {	/* si pipe */
	long	current;

	if ((max=fpathconf(loop[1],_PC_PIPE_BUF))<0) {	/* taille du pipe */
	    perror ("Get _PC_PIPE_BUF");
	    return;
	    }
	if (ioctl(loop[1], FIONREAD, &current)<0) {	/* combien il y a dans
							   le pipe */
	    perror("Read FIONREAD");
	    return;
	    }
	max-=current;		/* taille moins contenu du pipe */
	if (max<32 && root_write_buf->len>32) return;
	if (max>root_write_buf->len) max=root_write_buf->len;
	}
    else
#endif
	max=root_write_buf->len;
    fcntl(out_fd, F_SETFL, O_NDELAY);
    len=write(out_fd, root_write_buf->data, max);
    err=errno;
    fcntl(out_fd, F_SETFL, 0L);

    if (len<=0) {
	t_write_buf 	*p;

	if (err == EWOULDBLOCK) return;
	errno=err;
	perror("write buffered");
	for (p=root_write_buf; p; p=root_write_buf->next) free(p);
	root_write_buf=last_write_buf=NULL;
	}

    else {
	/*fprintf (stderr, "Write %d bytes\n", len);*/
	if ((root_write_buf->len-=len)>0)
	    bcopy((char *)&root_write_buf->data[len],
		  (char *)root_write_buf->data,
		  root_write_buf->len);
	else {
	    t_write_buf	*tmp=root_write_buf->next;

	    free(root_write_buf);
	    root_write_buf=tmp;
	    }
	}
    }

if (!root_write_buf) {	/* could be NULL by previous lines */
    XtRemoveInput(out_id);
    out_id=None;
    out_fd_is=(-1);
    }
}


void	popup_control M_DEC_PROTO((void))
{
if (pop_control_wt==NULL) {
  Arg	args[10];
  int 	n;

  if(!(toggle_pix=XCreateBitmapFromData(dpy, root_w, icon_bits,
				     icon_width, icon_height))) {
      fprintf(stderr,"Can not create toggle bitmap\n");
      }

  n=0; 
  XtSetArg(args[n], XtNiconPixmap,
	  XCreateBitmapFromData(dpy, root_w, control_bits,
				     control_width, control_height)); n++;
  pop_control_wt=XtCreatePopupShell ("pop_control", transientShellWidgetClass,
						  toplevel, args, n);
  n=0;
  control_wt=XtCreateManagedWidget("control_panel", formWidgetClass,
					    pop_control_wt, args, n);
  n=0;
  control_load_wt=XtCreateManagedWidget("load_control", commandWidgetClass,
						control_wt, args, n);
  XtAddCallback(control_load_wt, XtNcallback, (XtCallbackProc)load_config, "L");
  XtInstallAllAccelerators(control_wt, control_load_wt);

  n=0;
  control_save_wt=XtCreateManagedWidget("save_control", commandWidgetClass,
						control_wt, args, n);
  XtAddCallback(control_save_wt, XtNcallback, (XtCallbackProc)save_config, "S");
  XtInstallAllAccelerators(control_wt, control_save_wt);

  n=0;
  control_quit_wt=XtCreateManagedWidget("quit_control", commandWidgetClass,
						control_wt, args, n);
  XtAddCallback(control_quit_wt, XtNcallback, (XtCallbackProc)read_cancel,
				 (caddr_t)pop_control_wt);
  XtInstallAllAccelerators(control_wt, control_quit_wt);

  HELP_WIDGET(control_wt, "* 12 *");

  last_place_widget = NULL;
  /* Toggle value widgets  */
  clav_etend_value_wt=create_control_toggle("clav_etend_val", control_wt,
					  "clav_etend_label",
					  (XtCallbackProc)control_act, "c");
  c0_value_wt=create_control_toggle("c0_val", control_wt,
					  "c0_label",
					  (XtCallbackProc)control_act, "0");
  min_maj_value_wt=create_control_toggle("min_maj_val", control_wt,
					  "min_maj_label",
					  (XtCallbackProc)control_act, "m");
  masque_value_wt=create_control_toggle("masque_val", control_wt,"masque_label",
					  (XtCallbackProc)control_act, "M");
  rouleau_value_wt=create_control_toggle("rouleau_val", control_wt,
					  "rouleau_label",
					  (XtCallbackProc)control_act, "r");
  pad_x3_value_wt=create_control_toggle("pad_x3_val", control_wt,"pad_x3_label",
					  (XtCallbackProc)control_act, "x");
  scroll_value_wt=create_control_toggle("scroll_val", control_wt,"scroll_label",
					  (XtCallbackProc)control_act, "l");
  annexe_value_wt=create_control_toggle("annexe_val", control_wt,"annexe_label",
					  (XtCallbackProc)control_act, "a");
  smooth_value_wt=create_control_toggle("smooth_val", control_wt,"smooth_label",
					  (XtCallbackProc)control_act, "h");
  log_value_wt=create_control_toggle("log_val", control_wt, "log_label",
					  (XtCallbackProc)control_act, "L");
  /* Text value widgets */
  replay_speed_value_wt=create_control_text("replay_speed_val", control_wt,
					"replay_speed_label",
					(XtCallbackProc)control_act, "p",
					  (char *)&replay_speed, 1);
  rom_value_wt=create_control_text("rom_val", control_wt, "rom_label",
					      (XtCallbackProc)control_act, "o",
					      idrom, 3);
  ram1_value_wt=create_control_text("ram1_val", control_wt, "ram1_label",
						(XtCallbackProc)control_act,
						"1", idram1, 20);
  ram2_value_wt=create_control_text("ram2_val", control_wt, "ram2_label",
						(XtCallbackProc)control_act,
						"2", idram2, 20);
  server_value_wt=create_control_text("server_val", control_wt,
						  "servername_label",
						  (XtCallbackProc)control_act,
						  "s", server_name, 256);
  user_level_value_wt=create_control_text("user_val", control_wt, "user_label",
						  (XtCallbackProc)control_act,
						  "u", (char *)&user_level, 1);
  init_str_value_wt=create_control_text("init_str_val", control_wt,
						  "init_str_label",
						  (XtCallbackProc)control_act,
						  "i", init_string, 255);
  w_update_control(UPD_CTL_ALL);
  }
XtPopup (pop_control_wt, XtGrabNone);
}

void	popup_player M_DEC_PROTO((void))
{
if (pop_player_wt==NULL) {
  Arg	args[10];
  int 	n;

  /**/
  n=0; 
  XtSetArg(args[n], XtNiconPixmap,
	  XCreateBitmapFromData(dpy, root_w, player_bits,
				     player_width, player_height)); n++;
  pop_player_wt=XtCreatePopupShell ("pop_player", transientShellWidgetClass,
						  toplevel, args, n);
  n=0;
  player_wt=XtCreateManagedWidget("player", formWidgetClass,
					    pop_player_wt, args, n);
  n=0;
  load_wt=XtCreateManagedWidget("load_player", commandWidgetClass,
						player_wt, args, n);
  XtAddCallback(load_wt, XtNcallback, (XtCallbackProc)fichier_act, "L");
  XtInstallAllAccelerators(player_wt, load_wt);

  n=0;
  new_wt=XtCreateManagedWidget("new_player", commandWidgetClass,
						player_wt, args, n);
  XtAddCallback(new_wt, XtNcallback, (XtCallbackProc)fichier_act, "N");
  XtInstallAllAccelerators(player_wt, new_wt);

  n=0;
  close_wt=XtCreateManagedWidget("close_player", commandWidgetClass,
						player_wt, args, n);
  XtAddCallback(close_wt, XtNcallback, (XtCallbackProc)fichier_act, "S");
  XtInstallAllAccelerators(player_wt, close_wt);

  n=0;
  quit_wt=XtCreateManagedWidget("quit_player", commandWidgetClass,
						player_wt, args, n);
  XtAddCallback(quit_wt, XtNcallback, (XtCallbackProc)read_cancel,
			 (caddr_t)pop_player_wt);
  XtInstallAllAccelerators(player_wt, quit_wt);

  HELP_WIDGET(player_wt, "* 11 *");

  n=0;
  XtSetArg(args[n], XtNlabel, ""); n++;
  file_name_wt=XtCreateManagedWidget("file_name", labelWidgetClass,
						    player_wt, args, n);

  n=0;
  page_stop_wt=XtCreateManagedWidget("stop_at_page", toggleWidgetClass,
						    player_wt, args, n);
  XtAddCallback(page_stop_wt, XtNcallback, (XtCallbackProc)player_button, "s");
  XtInstallAllAccelerators(player_wt, page_stop_wt);

  n=0;
  XtSetArg(args[n], XtNlabel, ""); n++;
  counter_wt=XtCreateManagedWidget("counter_player", labelWidgetClass,
						    player_wt, args, n);
  n=0;
  XtSetArg(args[n], XtNsensitive, False); n++;
  marker_wt=XtCreateManagedWidget("marker_player", scrollbarWidgetClass,
						   player_wt, args, n);
  XtAddCallback(marker_wt, XtNjumpProc, (XtCallbackProc)scrollbar_proc, "j");
  XtAddCallback(marker_wt, XtNscrollProc, (XtCallbackProc)scrollbar_proc, "s");

  n=0;
  XtSetArg(args[n], XtNsensitive, False); n++;
  XtSetArg(args[n], XtNbitmap,
	  XCreateBitmapFromData(dpy, root_w, fullrew_bits,
				     fullrew_width, fullrew_height)); n++;
  fullrew_wt=XtCreateManagedWidget("fullrew", commandWidgetClass,
					      player_wt, args, n);
  XtAddCallback(fullrew_wt, XtNcallback, (XtCallbackProc)player_button, "D");
  XtInstallAllAccelerators(player_wt, fullrew_wt);


  n=0;
  XtSetArg(args[n], XtNsensitive, False); n++;
  XtSetArg(args[n], XtNbitmap,
	  XCreateBitmapFromData(dpy, root_w, rew_bits,
				     rew_width, rew_height)); n++;
#ifdef _X11R5
  rew_wt=XtCreateManagedWidget("rew", repeaterWidgetClass, player_wt, args, n);
#else
  rew_wt=XtCreateManagedWidget("rew", commandWidgetClass, player_wt, args, n);
#endif
  XtAddCallback(rew_wt, XtNcallback, (XtCallbackProc)player_button, "r");
  XtInstallAllAccelerators(player_wt, rew_wt);

  n=0;
  XtSetArg(args[n], XtNradioData, player_switch[PLAYER_PLAY]); n++;
  XtSetArg(args[n], XtNbitmap,
	  XCreateBitmapFromData(dpy, root_w, play_bits,
				     play_width, play_height)); n++;
  play_wt=XtCreateManagedWidget("play", toggleWidgetClass, player_wt, args, n);
  XtAddCallback(play_wt, XtNcallback, (XtCallbackProc)player_button, "P");
  XtInstallAllAccelerators(player_wt, play_wt);

  n=0;
  XtSetArg(args[n], XtNradioGroup, play_wt); n++;
  XtSetArg(args[n], XtNradioData, player_switch[PLAYER_REC]); n++;
  XtSetArg(args[n], XtNbitmap,
	  XCreateBitmapFromData(dpy, root_w, rec_bits,
				     rec_width, rec_height)); n++;
  rec_wt=XtCreateManagedWidget("rec", toggleWidgetClass, player_wt, args, n);
  XtAddCallback(rec_wt, XtNcallback, (XtCallbackProc)player_button, "R");
  XtInstallAllAccelerators(player_wt, rec_wt);

  n=0;
  XtSetArg(args[n], XtNradioGroup, play_wt); n++;
  XtSetArg(args[n], XtNradioData, player_switch[PLAYER_STOP]); n++;
  XtSetArg(args[n], XtNbitmap,
	  XCreateBitmapFromData(dpy, root_w, stop_bits,
				     stop_width, stop_height)); n++;
  stop_wt=XtCreateManagedWidget("stop", toggleWidgetClass, player_wt, args, n);
  XtAddCallback(stop_wt, XtNcallback, (XtCallbackProc)player_button, "S");
  XtInstallAllAccelerators(player_wt, stop_wt);

  n=0;
  XtSetArg(args[n], XtNsensitive, False); n++;
  XtSetArg(args[n], XtNbitmap,
	  XCreateBitmapFromData(dpy, root_w, ff_bits,
				     ff_width, ff_height)); n++;
#ifdef _X11R5
  ff_wt=XtCreateManagedWidget("ff", repeaterWidgetClass, player_wt, args, n);
#else
  ff_wt=XtCreateManagedWidget("ff", commandWidgetClass, player_wt, args, n);
#endif
  XtAddCallback(ff_wt, XtNcallback, (XtCallbackProc)player_button, "f");
  XtInstallAllAccelerators(player_wt, ff_wt);

  n=0;
  XtSetArg(args[n], XtNsensitive, False); n++;
  XtSetArg(args[n], XtNbitmap,
	  XCreateBitmapFromData(dpy, root_w, fullff_bits,
				     fullff_width, fullff_height)); n++;
  fullff_wt=XtCreateManagedWidget("fullff", commandWidgetClass,
					      player_wt, args, n);
  XtAddCallback(fullff_wt, XtNcallback, (XtCallbackProc)player_button, "F");
  XtInstallAllAccelerators(player_wt, fullff_wt);

  n=0;
  XtSetArg(args[n], XtNsensitive, False); n++;
  XtSetArg(args[n], XtNbitmap,
	  XCreateBitmapFromData(dpy, root_w, step_bits,
				     step_width, step_height)); n++;
#ifdef _X11R5
  step_wt=XtCreateManagedWidget("step", repeaterWidgetClass, player_wt, args, n);
#else
  step_wt=XtCreateManagedWidget("step", commandWidgetClass, player_wt, args, n);
#endif
  XtAddCallback(step_wt, XtNcallback, (XtCallbackProc)player_button, "p");
  XtInstallAllAccelerators(player_wt, step_wt);

  n=0;
  XtSetArg(args[n], XtNsensitive, False); n++;
  clear_end_of_file_wt=XtCreateManagedWidget("clear_end_of_file",
					     commandWidgetClass,
					     player_wt, args, n);
  XtAddCallback(clear_end_of_file_wt, XtNcallback,
				      (XtCallbackProc)player_button, "C");
  XtInstallAllAccelerators(player_wt, clear_end_of_file_wt);


  n=0;
  speed_legend_wt=XtCreateManagedWidget("speed_legend", labelWidgetClass,
						    player_wt, args, n);
  n=0;
  speed_index_wt=XtCreateManagedWidget("speed_index", scrollbarWidgetClass,
						   player_wt, args, n);
  XtAddCallback(speed_index_wt, XtNjumpProc, (XtCallbackProc)scrollbar_proc, "m");
  XtAddCallback(speed_index_wt, XtNscrollProc, (XtCallbackProc)scrollbar_proc, "c");

  get_file_stat(save_file);
  set_marker(marker_wt);
  if (save_file>0)
    change_sensitive(True);
  w_update_control(UPD_CTL_RPLSPD);
  }
XtPopup (pop_player_wt, XtGrabNone);
}


#ifdef M_USE_PROTOS
void curseur_it (void)
#else
void	curseur_it ()
#endif
{
curseur_delayed=0;
curseur_delayed_Id=None;

w_update(cur_x, cur_y);
}
