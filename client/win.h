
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

extern int	get_file_perm M_DEC_PROTO((char *fp));
extern void	ask_for_dial M_DEC_PROTO((void));
extern void	player_button M_DEC_PROTO((Widget w, char *code, caddr_t call_data));
extern void	read_cancel M_DEC_PROTO((Widget w, Widget pop, caddr_t call_data));
extern void	read_valide M_DEC_PROTO((Widget w, char *code, caddr_t data));
extern void	refresh_ecran M_DEC_PROTO((Widget wt, char *client_data, XEvent *event, Boolean *ctd));
extern void	actionne M_DEC_PROTO((Widget w, char *code, caddr_t call_data));
extern void	fonctions M_DEC_PROTO((Widget w, char *code, caddr_t call_data));
extern void	telephone M_DEC_PROTO((Widget w, char *code, caddr_t call_data));
extern void	plus_act M_DEC_PROTO((Widget w, char *code, caddr_t call_data));
extern void	fichier_act M_DEC_PROTO((Widget w, char *code, caddr_t call_data));
extern void	pages_dump M_DEC_PROTO((Widget w, char *code, caddr_t call_data));
extern void	press_touche M_DEC_PROTO((Widget w, XKeyEvent *evt, String *parms, Cardinal nparams));
extern void	press_button M_DEC_PROTO((Widget w, char *seq, caddr_t call_data));
extern void	press_button_accel M_DEC_PROTO((Widget w, XEvent *event, String *seq, Cardinal *len));
extern void	up_pop_widget  M_DEC_PROTO((Widget from, Widget ok, Widget popup, Widget dialog, char *label, char *value, char * code));
extern void	up_pop_read  M_DEC_PROTO((Widget from, char *label, char *value, char * code, char * help_id, int icon));
extern void	set_widget_pos  M_DEC_PROTO((Widget ref, Widget which));
extern void	evenement_entre_widget M_DEC_PROTO((Widget w, char *client_data, XEvent *pevent));
extern void	change_sensitive M_DEC_PROTO((int flag));
extern void	set_marker M_DEC_PROTO((Widget w));
extern void	get_file_stat M_DEC_PROTO((int fd));
extern void	set_posit_in_file M_DEC_PROTO((int fd, off_t offs, int whence));
extern void	scrollbar_proc M_DEC_PROTO((Widget w, char *code, XtPointer data));
extern int	check_attrib M_DEC_PROTO((t_attribut *src, int x, int y, int flag));
extern void	click_word M_DEC_PROTO((Widget w, XButtonEvent *event, String *seq, Cardinal *len_of_seq));
extern void 	update_zone M_DEC_PROTO((Window w, int xx, int yy, int l, int h));
extern void	w_select_service M_DEC_PROTO((Widget w, t_service_elm *code));
extern void	w_select_service_nom M_DEC_PROTO((Widget w, XButtonEvent *event, String *seq, Cardinal *len_of_seq));
extern void	control_act M_DEC_PROTO((Widget w, char *code, caddr_t call_data));
extern void	control_notify M_DEC_PROTO((Widget w, XButtonEvent *event, String *code, Cardinal *len_of_seq));
extern void	annexe_button M_DEC_PROTO((Widget w, XEvent *event, String *seq, Cardinal *len));
extern Boolean	exit_proc M_DEC_PROTO(());
extern void	set_input_from_file M_DEC_PROTO((void));
extern void	configure_popup M_DEC_PROTO((Widget wt, int t_f));
extern void	a_telephone M_DEC_PROTO((Widget w, XEvent *event, String *code, Cardinal *len));
extern void	a_actionne M_DEC_PROTO((Widget w, XEvent *event, String *code, Cardinal *len));
extern void	a_pages_dump M_DEC_PROTO((Widget w, XEvent *event, String *code, Cardinal *len));
extern void	a_fonctions M_DEC_PROTO((Widget w, XEvent *event, String *code, Cardinal *len));
extern void	a_plus_act M_DEC_PROTO((Widget w, XEvent *event, String *code, Cardinal *len));
extern void	a_control_act M_DEC_PROTO((Widget w, XEvent *event, String *code, Cardinal *len));
extern void	get_focus M_DEC_PROTO((Widget w, XEvent *event, String *code, Cardinal *len));
extern void	call_callback M_DEC_PROTO((Widget w, XEvent *event, String *code, Cardinal *len));
#ifdef	ClientX25
extern void	x25_act M_DEC_PROTO((Widget w, char *code, caddr_t call_data));
#endif
extern void	w_play_flow M_DEC_PROTO((void));
extern void	w_wait_for_input M_DEC_PROTO((void));
extern void	w_input_flow M_DEC_PROTO((void));
extern void	w_wait_for_play M_DEC_PROTO((void));

extern void	select_word M_DEC_PROTO((Widget w, XButtonEvent *event, String *seq, Cardinal *len_of_seq));
extern void	select_line M_DEC_PROTO((Widget w, XButtonEvent *event, String *seq, Cardinal *len_of_seq));
extern void	select_all M_DEC_PROTO((Widget w, XButtonEvent *event, String *seq, Cardinal *len_of_seq));
extern void	select_start M_DEC_PROTO((Widget w, XButtonEvent *event, String *seq, Cardinal *len_of_seq));
extern void	select_adjust M_DEC_PROTO((Widget w, XButtonEvent *event, String *seq, Cardinal *len_of_seq));
extern void	select_end M_DEC_PROTO((Widget w, XButtonEvent *event, String *seq, Cardinal *len_of_seq));
extern void	extend_start M_DEC_PROTO((Widget w, XButtonEvent *event, String *seq, Cardinal *len_of_seq));
extern void	extend_adjust M_DEC_PROTO((Widget w, XButtonEvent *event, String *seq, Cardinal *len_of_seq));
extern void	extend_end M_DEC_PROTO((Widget w, XButtonEvent *event, String *seq, Cardinal *len_of_seq));
extern void	insert_selection M_DEC_PROTO((Widget w, XButtonEvent *event, String *seq, Cardinal *len_of_seq));
extern void	lose_select_proc M_DEC_PROTO((Widget w, Atom *which));

extern void	rescan_servers M_DEC_PROTO((void));

extern void	aide_act M_DEC_PROTO((Widget w, char *code, caddr_t data));
extern int	Window_Dump_From_Pixmap M_DEC_PROTO((Display *dpy, int screen_n, Window window, Drawable pixmap, FILE *out));
extern void	set_marker M_DEC_PROTO((Widget w));

extern int	alloc_jpeg_ctx M_DEC_PROTO((void));

extern void	popup_control M_DEC_PROTO(());
extern void	popup_player M_DEC_PROTO(());

extern t_touche	touches[];

extern t_touche	cmd_actions[];

extern t_touche	cmd_clavier[];

extern t_touche	cmd_telephone[];
#ifdef	WithVXX
#endif
#ifdef	ClientX25
#endif
#ifdef	WithVXX
#endif
#ifdef	A_VOIR
#endif

extern t_touche	cmd_pages[];

extern t_touche	cmd_plus[];

extern t_touche	transcode_lst[];

extern t_touche	profile_lst[];


extern int	number_of_touches;

extern int	externe_input, ctrl_flag;
extern XtInputId	externe_id, ctrl_id, file_id;
extern XtIntervalId	play_to;
extern XtIntervalId	in_to;
extern int	out_flag;
extern char	*tmpfile_name;
extern int	nbr_imp_en_cours;

extern XtInputId	out_id;
extern int	out_fd_is;

extern Pixel		fg_pixel;
extern Pixel		bg_pixel;               /* color of lines and such */
extern Pixel		key_pixel, envoi_pixel;
extern Font		G02_font, G11_font;
extern Font		G02_font21, G02_font22, G02_font12;
extern String		G02_font_name, G11_font_name;
extern String		G02_font21_name, G02_font22_name, G02_font12_name;
extern Pixel		Colors[8];
extern Pixel		Greys[8];
extern Pixel		NetB[8];
extern Pixel		*SColors;
extern Pixel		Pwhite, Pblack;
extern Pixmap	jpeg_px;
extern Pixmap		void_jpeg_px;
extern Pixmap		entree_px, min_file_px, interoge_px;
extern Pixmap		toggle_pix, pop_menu_px;
extern Pixmap		pattern[8];
extern Pixmap		gbis[4][2][94];
extern unsigned char	gbis_c[2][94][10];
extern Boolean	def_trans_for;
extern Boolean		trans_for;

extern XFontStruct	*keyFont_info, *G02_font_info, *G11_font_info;

extern int	dither;
extern int	def_dither;

extern int	pad_X3;
extern int	def_pad_X3;

extern String	commandeImpress;
extern String	commandeCopieTexte;

extern Boolean	def_fast_scroll;
extern Boolean	t_fast_scroll;
extern int	fast_scroll;




extern String	fichier_rsc;
extern String	add_font_path;
extern String	rserver_name;



extern XtTranslations	C0_trans;
extern XtTranslations	nC0_trans;
extern XtTranslations	nEtend_trans;


extern Display		*dpy;
extern int		screen;
extern unsigned int	depth;

extern Window	ecran_w;
extern Window	root_w, toplevel_w;
extern Pixmap	print_px;
extern Pixmap	masque_px, unmasque_px;
extern GC	ecran_gc;
extern GC	drcs_gc;
extern GC	jpeg_gc;

extern int	drcs_flags[2];

extern unsigned int	ew_width;
extern unsigned int	ew_height;

extern XtAppContext	app_ctx;

extern int	clignote_phase;
extern int	curseur_on;
extern int	curseur_delayed;
extern XtIntervalId	curseur_delayed_Id;
extern int	car_larg, car_haut;
extern int	cla_width, cla_height;
extern XRectangle	clip_rects[1];

extern void	out_loop M_DEC_PROTO((void));

extern RETSIGTYPE	fin_impression M_DEC_PROTO((void));
extern Widget	create_menu M_DEC_PROTO((Widget on, char *menu_name, char *button_name, t_touche *menu, int size, XtCallbackProc fct));
extern Widget	create_control_toggle M_DEC_PROTO((char *val, Widget p_wt, char *label, XtCallbackProc act, char *arg));
extern Widget	create_control_text M_DEC_PROTO((char *val, Widget p_wt, char *label, XtCallbackProc act, char *arg, char *string, int len));
extern void	add_font_path_fct M_DEC_PROTO((void));

extern void	timer_it M_DEC_PROTO((void));

extern void	write_buf M_DEC_PROTO((void));

extern void	curseur_it M_DEC_PROTO((void));

extern Widget		xtw, toplevel, tmp_wt;
extern Widget	ecran_wt;
extern Widget		cmd_pop_wt;
extern Widget		fctn_pop_wt;
extern Widget		teleph_pop_wt;
extern Widget		plus_pop_wt;
extern Widget	aide_pop_wt;
#ifdef	ClientX25
extern Widget		pop_x25_wt;
#endif
extern Widget		clavier_wt;
extern Widget		pop_read_wt, read_wt, read_valide_wt;
extern Widget		pop_pass_wt, pass_wt, pass_valide_wt;
extern Widget		pop_inform_wt, inform_wt, inform_cancel_wt;
extern Widget	pop_log_wt;
extern Widget	log_wt;
extern Widget	pop_aide_wt;
extern Widget	aide_wt;
extern Widget		pop_confirm_wt, confirm_wt, confirm_valide_wt;
extern Widget		fullrew_wt, fullff_wt,	rew_wt, ff_wt,
		play_wt, rec_wt, stop_wt, step_wt;
extern Widget	counter_wt;
extern Widget	speed_legend_wt;
extern Widget	speed_index_wt;
extern Widget	pop_player_wt;
extern Widget		player_wt;
extern Widget		service_wt, pop_service_wt, quit_serv_wt, service_view;
extern Widget		empty_svc_wt;
extern Widget	file_name_wt;
extern Widget		page_stop_wt;
extern Widget	marker_wt;
extern Widget		clear_end_of_file_wt;
extern Widget		close_wt, load_wt, new_wt, quit_wt;
extern Widget		page_pop_wt;

extern Widget		menu_bar;

extern Widget		status_bar_wt, status_line_wt, status_btn_wt;

extern Widget		control_wt, pop_control_wt;
extern Widget		control_save_wt, control_load_wt, control_quit_wt;
extern Widget	rom_value_wt;
extern Widget	ram1_value_wt;
extern Widget	ram2_value_wt;
extern Widget	server_value_wt;
extern Widget	user_level_value_wt;
extern Widget	clav_etend_value_wt;
extern Widget	c0_value_wt;
extern Widget	min_maj_value_wt;
extern Widget	masque_value_wt;
extern Widget	rouleau_value_wt;
extern Widget	pad_x3_value_wt;
extern Widget	scroll_value_wt;
extern Widget	log_value_wt;
extern Widget	annexe_value_wt;
extern Widget	replay_speed_value_wt;
extern Widget	smooth_value_wt;
extern Widget	init_str_value_wt;

#ifdef	ClientX25
extern Widget		x25_wt, x121_value_wt, data_value_wt, passwd_value_wt;
extern Widget		profile_pop_wt, profile_wt[3];
extern Widget		transcode_pop_wt, transcode_wt[3];
extern Widget		possibl_wt, fast_select_wt;
extern Widget		x25_ok_wt, x25_cancel_wt;
#endif

extern Widget	last_place_widget;

extern Widget		annexe_wt;
extern Widget		timer_wt;

extern XtIntervalId	timer_it_id;

extern int		timer_value[3];

extern int	nbr_service;
extern t_service	service_root[NBRMAXSVC];

extern char	pages_name[256];
extern char	numero[NUMBER_LEN];
extern char	fichier[256];
extern int	save_file;
extern mode_t	how_file_mode;
extern char	how_file_open;
#ifdef	ClientX25
extern char	adresseX121[X121_LEN];
extern char	x25_data[15];
extern char	x25_passwd[15];
extern char	transcode, profile;
#endif

extern char	user_pass[32];



/* insert_extern */

#define 	PLAYER_STOP	0
#define 	PLAYER_PLAY	1
#define 	PLAYER_REC	2

/* end_extern */
extern char	*player_switch[];

extern int	wait_for_input;
extern int	wait_for_play;

extern Atom	wm_delete_window;
extern Atom	wm_protocols;
extern int	had_d_w;

extern char	recherhe_msg[];
extern char	pas_de_service[];
/* insert_extern */
#define		RECHERCHE_SVC	recherhe_msg
#define		PAS_SVC		pas_de_service
/* end_extern */

extern char	read_aide_value[64];

extern int	sel_s_x, sel_s_y, sel_e_x, sel_e_y;

extern unsigned long	jpeg_pixels[256];

