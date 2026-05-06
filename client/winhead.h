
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

/* start_of_extern */
t_touche	touches[] = {
	"envoi",	"ENVOI",	"\023A",
	"correction",	"CORRECTION",	"\023G",
	"annulation",	"ANNULATION",	"\023E",
	"retour",	"RETOUR",	"\023B",
	"suite",	"SUITE",	"\023H",
	"guide",	"GUIDE",	"\023D",
	"sommaire",	"SOMMAIRE",	"\023F",
	"repetition",	"REPETITION",	"\023C",
	"",		"",		"",
	"connexFin",    "CONNEX/FIN",   "\023I",
	};

t_touche	cmd_actions[] = {
	"lectEnregistr","Lecteur/Enregistreur",	"L",
	"aboutMinitel",	"A propos de minitel",	"P",
	"",		"",		"",
	"quitte",	"Quitte",	"Q",
	};

t_touche	cmd_clavier[] = {
	"keyPad",	"KeyPad",		"\1K",
	"clavierEtendu","Clavier etendu",	"E",
	"minusMajus",	"Minus/Majus",		"M",
	"clavierVideot","Clavier videotex",	"V",
	"clavierC0",	"Clavier CSI/C0",	"0",
	"",		"",			"",
	"masquageDem",	"Masquage/Demasquage",	"D",
	"modePage",	"Mode page",		"P",
	"modeRouleau",	"Mode rouleau",		"R",
	"copieEcranUS",	"Copie ecran US",	"\1CU",
	"copieEcranFR",	"Copie ecran FR",	"CF",
	"",		"",			"",
	"correctErreur","Correction erreurs",	"\nc",
	"opposabilite",	"Opposabilite",		"\1\nO",
	"",		"",			"\1",
	"inhibPrise",	"Inhibition prise",	"\1\nI",
	"vitesse1200",	"Vitesse 1200",		"\1\nv1",
	"vitesse300",	"Vitesse 300",		"\1\nv3",
	"vitesse4800",	"Vitesse 4800",		"\1\nv4",
	"",		"",			"",
	"teleinfoUS",	"Teleinformatique US",	"TU",
	"teleinfoFR",	"Teleinformatique FR",	"\1TF",
	"videotex",	"Videotex",		"X",
	"mixte",	"Mixte",		"m",
	"padX3",	"PAD-X3",		"x",
	"echo",		"Echo local",		"\1e",
	};

t_touche	cmd_telephone[] = {
#ifdef	WithVXX
	"numerManuel",	"Numerotation telephonique",	"M",
#endif
#ifdef	ClientX25
	"numerX25",	"Numerotation X25",	"X",
#endif
	"racroche",	"Racrocher",		"R",
	"",		"",			"",
	"appelService",	"Appeler un service",	"S",
	"",		"",			"",
#ifdef	WithVXX
	"visuTelech",	"Visualiser telechargement",	"V",
	"numerTelech",	"Numeroter telechargement",	"T",
	"",		"",			"",
#endif
#ifdef	A_VOIR
	"numerRepertoire","Numeroter repertoire",	"\nA",
#endif
	};

t_touche	cmd_pages[] = {
	"readPage","Lire une page",	"r",
	"writePage","Sauve une page",	"w",
	"copiePage","Copie ecran",	"c",
	"copieTexte","Copie ecran en texte",	"t",
	};

t_touche	cmd_plus[] = {
	"controlPanel",	"Panneau de control",	"c",
	"",		"",			"",
	"fastScroll",	"Scrolling rapide",	"S",
	"annexeButton",	"Boutons annexes",	"a",
	"",		"",			"",
	"dithering",	"Dithering",		"D",
	"niveauxGris",	"Niveaux de gris",	"G",
	"couleur",	"Couleur",		"C",
	"noirEtBlanc",	"Noir et blanc",	"N"
	};

t_touche	transcode_lst[] = {
	"transcTransp",	"Sans transcodage",	"A",
	"transcISO2022","Transcodage ISO 2022",	"B",
	"transcVdx",	"Transcodage Videotex",	"C",
	};

t_touche	profile_lst[] = {
	"profilePad1",	"Profile PAD 1 ASCII Echo",	"1",
	"profilePad2",	"Profile PAD 2 ASCII Direct",	"2",
	"profileTeletel","Profile Teletel",		"3",
	};


int	number_of_touches;

#define	APP_CLASS	"Minitel"
char 	*pgm_name;
int	externe_input, ctrl_flag;
XtInputId	externe_id, ctrl_id, file_id;
XtIntervalId	play_to =None;
XtIntervalId	in_to =None;
int	out_flag;
char	*tmpfile_name;
int	nbr_imp_en_cours;

XtInputId	out_id = None;
int		out_fd_is = (-1);

Pixel		fg_pixel;
Pixel		bg_pixel;               /* color of lines and such */
Pixel		key_pixel, envoi_pixel;
Font		G02_font, G11_font;
Font		G02_font21, G02_font22, G02_font12;
String		G02_font_name, G11_font_name;
String		G02_font21_name, G02_font22_name, G02_font12_name;
Pixel		Colors[8];
Pixel		Greys[8];
Pixel		NetB[8];
Pixel		*SColors;
Pixel		Pwhite, Pblack;
Pixmap		jpeg_px = None;
Pixmap		void_jpeg_px;
Pixmap		entree_px, min_file_px, interoge_px;
Pixmap		toggle_pix, pop_menu_px;
Pixmap		pattern[8];
Pixmap		gbis[4][2][94];
unsigned char	gbis_c[2][94][10];
Boolean		def_trans_for =False;
Boolean		trans_for;

XFontStruct	*keyFont_info, *G02_font_info, *G11_font_info;

int	dither;
int	def_dither =0;

int	pad_X3;
int	def_pad_X3 =0;

String	commandeImpress;
String	commandeCopieTexte;

#define DEFAULT_FONT "8x13bold"

#define G02_FONT "g02_16x20"
#define G02_FONT21 "g02_32x20"
#define G02_FONT22 "g02_32x40"
#define G02_FONT12 "g02_16x40"
#define G11_FONT "videotex_g11_16x20"

Boolean	def_fast_scroll =False;
Boolean	t_fast_scroll;
int	fast_scroll;


static XrmOptionDescRec opTable[] = {
{"-white",	"*white",	XrmoptionSepArg,	(caddr_t) "white"},
{"-red",	"*red",		XrmoptionSepArg,	(caddr_t) "red"},
{"-green",	"*green",	XrmoptionSepArg,	(caddr_t) "green"},
{"-yellow",	"*yellow",	XrmoptionSepArg,	(caddr_t) "yellow"},
{"-blue",	"*blue",	XrmoptionSepArg,	(caddr_t) "blue"},
{"-magenta",	"*magenta",	XrmoptionSepArg,	(caddr_t) "magenta"},
{"-cyan",	"*cyan",	XrmoptionSepArg,	(caddr_t) "cyan"},
{"-black",	"*black",	XrmoptionSepArg,	(caddr_t) "black"},
{"-dither",	"*dither",	XrmoptionNoArg,		(caddr_t) "1"},
{"-fastscroll",	"*fastScroll",	XrmoptionNoArg,		(caddr_t) "True"},
{"-servername",	"*serverName",	XrmoptionSepArg,	(caddr_t) D_SERVER_NAME},
{"-padX3",	"*padX3",	XrmoptionNoArg,		(caddr_t) "True"},
{"-transfor",	"*transFor",	XrmoptionNoArg,		(caddr_t) "True"},
{"-addfontpath","*addFontPath",	XrmoptionSepArg,	(caddr_t) ADD_FONT_PATH},
{"-file",	"*playerFile",	XrmoptionSepArg,	(caddr_t) "sans_nom.log"},
};

#define	XNwhite		"white"
#define	XNred		"red"
#define	XNgreen		"green"
#define	XNyellow	"yellow"
#define	XNblue		"blue"
#define	XNmagenta	"magenta"
#define	XNcyan		"cyan"
#define	XNblack		"black"

#define	XCMonoBlack	"MonoBlack"
#define	XCMonoWhite	"MonoWhite"

#define	XNdither	"dither"
#define	XCDither	"Dither"

#define XNpadX3		"padX3"
#define XCPadX3		"PadX3"

#define XNfontG02	"fontG02"
#define XNfontG0212	"fontG02_1x2"
#define XNfontG0222	"fontG02_2x2"
#define XNfontG0221	"fontG02_2x1"
#define XNfontG11	"fontG11"

#define XNcommandeImpression	"commandeImpression"
#define XCCommandeImpression	"CommandeImpression"

#define XNcommandeCopieTexte	"commandeCopieTexte"
#define XCCommandeCopieTexte	"CommandeCopieTexte"

#define XNserverName	"serverName"
#define XCServerName	"ServerName"

#define XNfastScroll	"fastScroll"
#define XCFastScroll	"FastScroll"

#define	XNaddFontPath	"addFontPath"
#define	XCAddFontPath	"AddFontPath"

#define XNplayerFile	"playerFile"


String	fichier_rsc;
String	add_font_path;
String	rserver_name;

#define def_C0_trans  "#override\n\
	None<Key>Up:		press_button(\"\013\") \n\
	!Shift<Key>Up:		\n\
	None<Key>Down:		press_button(\"\012\") \n\
	!Shift<Key>Down:	\n\
	None<Key>Right:	press_button(\"\011\") \n\
	!Shift<Key>Right:	\n\
	!Ctrl<Key>Right:	\n\
	None<Key>Left:		press_button(\"\010\") \n\
	!Shift<Key>Left:	\n\
	!Ctrl<Key>Left:		press_button(\177) \n\
	None<Key>KP_Enter:	press_button(\015) \n\
	!Shift<Key>KP_Enter:	press_button(\036) \n\
	!Ctrl<Key>KP_Enter:	press_button(\014) \
"
#define def_nC0_trans  "#override\n\
	None<Key>Up:		press_button(\033[A) \n\
	!Shift<Key>Up:		press_button(\033[M) \n\
	None<Key>Down:		press_button(\033[B) \n\
	!Shift<Key>Down:	press_button(\033[L) \n\
	None<Key>Right:	press_button(\033[C) \n\
	!Shift<Key>Right:	press_button(\033[4h) \n\
	!Ctrl<Key>Right:	press_button(\033[4l) \n\
	None<Key>Left:		press_button(\033[D) \n\
	!Shift<Key>Left:	press_button(\033[P) \n\
	!Ctrl<Key>Left:		press_button(\177) \n\
	None<Key>KP_Enter:	press_button(\015) \n\
	!Shift<Key>KP_Enter:	press_button(\033[H) \n\
	!Ctrl<Key>KP_Enter:	press_button(\033[2J) \
"

#define def_nEtend     "#override\n\
	None<Key>Up:		\n\
	!Shift<Key>Up:		\n\
	None<Key>Down:		\n\
	!Shift<Key>Down:	\n\
	None<Key>Right:	\n\
	!Shift<Key>Right:	\n\
	None<Key>Left:		\n\
	!Shift<Key>Left:	\n\
	!Ctrl<Key>Left:		\n\
	None<Key>KP_Enter:	press_button(\015) \n\
	!Shift<Key>KP_Enter:	press_button(\036) \n\
	!Ctrl<Key>KP_Enter:	press_button(\014) \
"

XtTranslations	C0_trans =NULL;
XtTranslations	nC0_trans =NULL;
XtTranslations	nEtend_trans =NULL;

static XtResource resources[] = {
	{XNplayerFile, XtCFile, XtRString, sizeof(String),
	 (Cardinal)&fichier_rsc, XtRString, ""},
	{XNaddFontPath, XCAddFontPath, XtRString, sizeof(String),
	 (Cardinal)&add_font_path, XtRString, ADD_FONT_PATH},
	{"gBlack", "GBlack", XtRPixel, sizeof(Pixel),
	 (Cardinal)&Greys[0], XtRString, "#000000"},
	{"gRed", "GRed", XtRPixel, sizeof(Pixel),
	 (Cardinal)&Greys[1], XtRString, "#7f7f7f"},
	{"gGreen", "GGreen", XtRPixel, sizeof(Pixel),
	 (Cardinal)&Greys[2], XtRString, "#b3b3b3"},
	{"gYellow", "GYellow", XtRPixel, sizeof(Pixel),
	 (Cardinal)&Greys[3], XtRString, "#e6e6e6"},
	{"gBlue", "GBlue", XtRPixel, sizeof(Pixel),
	 (Cardinal)&Greys[4], XtRString, "#666666"},
	{"gMagenta", "GMagenta", XtRPixel, sizeof(Pixel),
	 (Cardinal)&Greys[5], XtRString, "#999999"},
	{"gCyan", "GCyan", XtRPixel, sizeof(Pixel),
	 (Cardinal)&Greys[6], XtRString, "#cccccc"},
	{"gWhite", "GWhite", XtRPixel, sizeof(Pixel),
	 (Cardinal)&Greys[7], XtRString, "#ffffff"},
	{XNblack, XCMonoBlack, XtRPixel, sizeof(Pixel),
	 (Cardinal)&Colors[0], XtRString, "black"},
	{XNred, XCMonoWhite, XtRPixel, sizeof(Pixel),
	 (Cardinal)&Colors[1], XtRString, "red"},
	{XNgreen, XCMonoWhite, XtRPixel, sizeof(Pixel),
	 (Cardinal)&Colors[2], XtRString, "green"},
	{XNyellow, XCMonoWhite, XtRPixel, sizeof(Pixel),
	 (Cardinal)&Colors[3], XtRString, "yellow"},
	{XNblue, XCMonoWhite, XtRPixel, sizeof(Pixel),
	 (Cardinal)&Colors[4], XtRString, "blue"},
	{XNmagenta, XCMonoWhite, XtRPixel, sizeof(Pixel),
	 (Cardinal)&Colors[5], XtRString, "magenta"},
	{XNcyan, XCMonoWhite, XtRPixel, sizeof(Pixel),
	 (Cardinal)&Colors[6], XtRString, "cyan"},
	{XNwhite, XCMonoWhite, XtRPixel, sizeof(Pixel),
	 (Cardinal)&Colors[7], XtRString, "white"},
	{XNfontG02, XtCString, XtRString, sizeof(String),
	 (Cardinal)&G02_font_name, XtRString, G02_FONT}, 
	{XNfontG0221, XtCString, XtRString, sizeof(String),
	 (Cardinal)&G02_font21_name, XtRString, G02_FONT21}, 
	{XNfontG0222, XtCString, XtRString, sizeof(String),
	 (Cardinal)&G02_font22_name, XtRString, G02_FONT22}, 
	{XNfontG0212, XtCString, XtRString, sizeof(String),
	 (Cardinal)&G02_font12_name, XtRString, G02_FONT12}, 
	{XNfontG11, XtCString, XtRString, sizeof(String),
	 (Cardinal)&G11_font_name, XtRString, G11_FONT}, 
	{XNdither, XCDither, XtRInt, sizeof(int),
	 (Cardinal)&dither, XtRInt, (caddr_t) &def_dither},
	{XNfastScroll, XCFastScroll, XtRBoolean, sizeof(Boolean),
	 (Cardinal)&t_fast_scroll, XtRBoolean, (caddr_t) &def_fast_scroll},
	{XNcommandeImpression, XCCommandeImpression, XtRString,sizeof(String),
	 (Cardinal)&commandeImpress, XtRString, "lpr %s"},
	{XNcommandeCopieTexte, XCCommandeCopieTexte, XtRString,sizeof(String),
	 (Cardinal)&commandeCopieTexte, XtRString, "lpr %s"},
	{XNserverName, XCServerName, XtRString, sizeof(String),
	 (Cardinal)&rserver_name, XtRString, D_SERVER_NAME},
	{XNpadX3, XCPadX3, XtRBoolean, sizeof(Boolean),
	 (Cardinal)&pad_X3, XtRBoolean, (caddr_t) &def_pad_X3},
	{"kbdC0", "KbdC0", XtRTranslationTable, sizeof(XtTranslations),
	 (Cardinal)&C0_trans, XtRString, (caddr_t) def_C0_trans},
	{"kbdNoC0", "KbdNoC0", XtRTranslationTable, sizeof(XtTranslations),
	 (Cardinal)&nC0_trans, XtRString, (caddr_t) def_nC0_trans},
	{"kbdNoEtend", "KbdNoEtend", XtRTranslationTable,sizeof(XtTranslations),
	 (Cardinal)&nEtend_trans, XtRString, (caddr_t) def_nEtend},
	{"transFor", "TransFor", XtRBoolean, sizeof(Boolean),
	 (Cardinal)&trans_for, XtRBoolean, (caddr_t) &def_trans_for},

};

Display		*dpy;
int		screen;
unsigned int	depth;

Window	ecran_w =None;
Window	root_w, toplevel_w;
Pixmap	print_px = None;
Pixmap	masque_px, unmasque_px;
GC	ecran_gc;
GC	drcs_gc = None;
GC	jpeg_gc = None;

int	drcs_flags[2];

unsigned int	ew_width =650;
unsigned int	ew_height =500;

XtAppContext	app_ctx;

int	clignote_phase =0;
int	curseur_on =0;
int	curseur_delayed =0;
XtIntervalId	curseur_delayed_Id =None;
int	car_larg, car_haut;
int	cla_width, cla_height;
#define	COLOR_MODE	0
#define	MONO_MODE	1
#define	DITHER_MODE	2
#define	GREY_MODE	3
int	screen_mode =MONO_MODE;
XRectangle	clip_rects[1];

void	out_loop M_DEC_PROTO((void));

RETSIGTYPE	fin_impression M_DEC_PROTO((void));
Widget	create_menu M_DEC_PROTO((Widget on, char *menu_name, char *button_name, t_touche *menu, int size, XtCallbackProc fct));
Widget	create_control_toggle M_DEC_PROTO((char *val, Widget p_wt, char *label, XtCallbackProc act, char *arg));
Widget	create_control_text M_DEC_PROTO((char *val, Widget p_wt, char *label, XtCallbackProc act, char *arg, char *string, int len));
void	add_font_path_fct M_DEC_PROTO((void));

void	timer_it M_DEC_PROTO((void));

void	write_buf M_DEC_PROTO((void));

void	curseur_it M_DEC_PROTO((void));

Widget		xtw, toplevel, tmp_wt;
Widget		ecran_wt =NULL;
Widget		cmd_pop_wt;
Widget		fctn_pop_wt;
Widget		teleph_pop_wt;
Widget		plus_pop_wt;
Widget		aide_pop_wt =NULL;
#ifdef	ClientX25
Widget		pop_x25_wt;
#endif
Widget		clavier_wt;
Widget		pop_read_wt, read_wt, read_valide_wt;
Widget		pop_pass_wt, pass_wt, pass_valide_wt;
Widget		pop_inform_wt, inform_wt, inform_cancel_wt;
Widget		pop_log_wt =NULL;
Widget		log_wt =NULL;
Widget		pop_aide_wt =NULL;
Widget		aide_wt =NULL;
Widget		pop_confirm_wt, confirm_wt, confirm_valide_wt;
Widget		fullrew_wt, fullff_wt,	rew_wt, ff_wt,
		play_wt, rec_wt, stop_wt, step_wt;
Widget		counter_wt =NULL;
Widget		speed_legend_wt =NULL;
Widget		speed_index_wt =NULL;
Widget		pop_player_wt = NULL;
Widget		player_wt;
Widget		service_wt, pop_service_wt, quit_serv_wt, service_view;
Widget		empty_svc_wt;
Widget		file_name_wt =NULL;
Widget		page_stop_wt;
Widget		marker_wt =NULL;
Widget		clear_end_of_file_wt;
Widget		close_wt, load_wt, new_wt, quit_wt;
Widget		page_pop_wt;

Widget		menu_bar;

Widget		status_bar_wt, status_line_wt, status_btn_wt;

Widget		control_wt, pop_control_wt;
Widget		control_save_wt, control_load_wt, control_quit_wt;
Widget		rom_value_wt =NULL;
Widget		ram1_value_wt =NULL;
Widget		ram2_value_wt =NULL;
Widget		server_value_wt =NULL;
Widget		user_level_value_wt =NULL;
Widget		clav_etend_value_wt =NULL;
Widget		c0_value_wt =NULL;
Widget		min_maj_value_wt =NULL;
Widget		masque_value_wt =NULL;
Widget		rouleau_value_wt =NULL;
Widget		pad_x3_value_wt =NULL;
Widget		scroll_value_wt =NULL;
Widget		log_value_wt =NULL;
Widget		annexe_value_wt =NULL;
Widget		replay_speed_value_wt =NULL;
Widget		smooth_value_wt =NULL;
Widget		init_str_value_wt =NULL;

#ifdef	ClientX25
Widget		x25_wt, x121_value_wt, data_value_wt, passwd_value_wt;
Widget		profile_pop_wt, profile_wt[3];
Widget		transcode_pop_wt, transcode_wt[3];
Widget		possibl_wt, fast_select_wt;
Widget		x25_ok_wt, x25_cancel_wt;
#endif

Widget		last_place_widget = NULL;

Widget		annexe_wt;
Widget		timer_wt;

XtIntervalId	timer_it_id =None;

int		timer_value[3];

int	nbr_service;
t_service	service_root[NBRMAXSVC];

char	pages_name[256];
char	numero[NUMBER_LEN];
char	fichier[256];
int	save_file;
mode_t	how_file_mode;
char	how_file_open;
#ifdef	ClientX25
char	adresseX121[X121_LEN];
char	x25_data[15];
char	x25_passwd[15];
char	transcode, profile;
#endif

char	user_pass[32];

static unsigned char	status_zone_car[4];
static t_attribut	status_zone_attrib[4];

static XtActionsRec	actions_touches[] = {
	{"press_button", 	(XtActionProc)press_button_accel},
	{"press_touche", 	(XtActionProc)press_touche},
	{"click_word",	 	(XtActionProc)click_word},
	{"select_service",	(XtActionProc)w_select_service_nom},
	{"control_notify",	(XtActionProc)control_notify},
	{"annexe_button",	annexe_button},
	{"telephone",		a_telephone},
	{"actionne",		a_actionne},
	{"pages_dump",		a_pages_dump},
	{"fonctions",		a_fonctions},
	{"plus_act",		a_plus_act},
	{"control_act",		a_control_act},
	{"get_focus",		get_focus},
	{"call_callback",	call_callback},
	{"select-word",		(XtActionProc)select_word},
	{"select-line",		(XtActionProc)select_line},
	{"select-all",		(XtActionProc)select_all},
	{"select-start",	(XtActionProc)select_start},
	{"select-adjust",	(XtActionProc)select_adjust},
	{"select-end",		(XtActionProc)select_end},
	{"extend-start",	(XtActionProc)extend_start},
	{"extend-adjust",	(XtActionProc)extend_adjust},
	{"extend-end",		(XtActionProc)extend_end},
	{"insert-selection",	(XtActionProc)insert_selection},
	};

/* insert_extern */

#define 	PLAYER_STOP	0
#define 	PLAYER_PLAY	1
#define 	PLAYER_REC	2

/* end_extern */
char	*player_switch[] = {"S", "P", "R" };

int	wait_for_input;
int	wait_for_play;

Atom	wm_delete_window;
Atom	wm_protocols;
int	had_d_w;

char	recherhe_msg[] = "recheche_en_cours";
char	pas_de_service[] = "pas_de_service";
/* insert_extern */
#define		RECHERCHE_SVC	recherhe_msg
#define		PAS_SVC		pas_de_service
/* end_extern */

char	read_aide_value[64] = "* 0 *";

int	sel_s_x, sel_s_y, sel_e_x, sel_e_y;

unsigned long	jpeg_pixels[256];

/* end_of_extern */
