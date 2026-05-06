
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

