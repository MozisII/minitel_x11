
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

#define	NBRSVRTYP	3
#define	ISVRONE		(-2)
#define	ISVRNO		(-1)
#define	ISVRSVC		0
#define	ISVRV23		1
#define	ISVRX25		2
#define	ISVRNEXTONE	3

#define	SVRSVC		0x1
#define	SVRV23		0x2	/* 1 << VXX_COM */
#define	SVRX25		0x4	/* 1 << X25_COM */
#define	SVRNEXTONE	0x8
#define	SVRANDSO	0x10
#define	SVRALL		(0xffff)

#define ECRAN	0
#define CLAVIER	1
#define	MODEM	2
#define	PRISE	3
#define TELEPH  4
#define NBR_MODULES	5

#define	LG_MSG	10
#define NBR_KEY	14
#define	LG_CLA	10

#define	L_VIDEOTEX	40	/* nbr de colonnes	videotex */
#define	H_VIDEOTEX	25	/* nbr de lignes	 //	 */
#define	R_VIDEOTEX	1	/* nbr de ligne reservee //	 */

#define	PLEIN_ECRAN	0
#define	PLEINE_LIGNE	1
#define	SERIE		2
#define	PARALLELE	3
#define	COURENT		4

enum e_couleurs {
	Noir=0,
	Rouge,
	Vert,
	Jaune,
	Bleu,
	Cyan,
	Magenta,
	Blanc,
	Transparent
	} ;
typedef unsigned char t_couleurs;

typedef unsigned char t_taille;
#define Normale		(0)
#define	Double_hauteur	(1<<0)
#define	Double_largeur	(1<<1)
#define Double_taille	(Double_hauteur|Double_largeur)

enum e_clignote {
	Fixe=0,
	Clignote,
	Inverse,
	I_reduite
	} ;
typedef unsigned char	t_clignote;

typedef	unsigned char	t_partie;
#define	PART_NORM	(0)
#define	PART_HAUT	(1<<0)
#define	PART_BAS	(1<<1)
#define	PART_DROITE	(1<<2)
#define	PART_GAUCHE	(1<<3)
#define PART_ORG	(1<<4)
#define PART_ALL	(PART_HAUT|PART_BAS|PART_DROITE|PART_GAUCHE)

#define	JEU_JPEG	0x20
#define	JEU_BIS_MSK	0x10
#define	JEU_MSK		0x0F

#define JEU(jeu)	(jeu & JEU_MSK)
#define IS_BIS(jeu)	(jeu & JEU_BIS_MSK)

typedef	unsigned char	t_status_char;
typedef struct s_attribut {
	t_couleurs	fond;
	t_couleurs	caract;
	t_taille	taille;
	t_clignote	clignote;
	t_status_char	status;
	t_partie	partie;		
	unsigned char	jeu;
	unsigned char	padding;
	unsigned long	mask;
	} t_attribut;

#define SET_MASQUE	(unsigned long)(1<<0)	/* 0x0001 */
#define SET_INVERSION	(unsigned long)(1<<1)	/* 0x0002 */
#define SET_SEPARE	(unsigned long)(1<<2)	/* 0x0004 */
#define SET_MARQUE	(unsigned long)(1<<3)	/* 0x0008 */
#define SET_PROTECT	(unsigned long)(1<<4)	/* 0x0010 */
#define SET_SOULIGNE	(unsigned long)(1<<5)	/* 0x0020 */
#define SET_FOND	(unsigned long)(1<<6)	/* 0x0040 */
#define SET_CARACT	(unsigned long)(1<<7)	/* 0x0080 */
#define SET_TAILLE	(unsigned long)(1<<8)	/* 0x0100 */
#define SET_CLIGNOTE	(unsigned long)(1<<9)	/* 0x0200 */
#define SET_JEU		(unsigned long)(1<<10)	/* 0x0400 */
#define SET_COURANT	(SET_CARACT|SET_TAILLE|SET_CLIGNOTE|SET_INVERSION|SET_MARQUE|SET_PROTECT)				/* 0x? */
#define SET_COURANT1	(SET_CARACT|SET_CLIGNOTE|SET_FOND|SET_SEPARE|SET_SOULIGNE)
						/* 0x0? */
#define	SET_DELIMIT	(SET_FOND|SET_MASQUE|SET_SOULIGNE)	/* 0x? */
#define	SET_DELIMIT_G	(SET_FOND)				/* 0x? */
#define SET_ALL		(unsigned long)(0xFFFFFFFF)
#define SET_NONE	(unsigned long)(0x0)

extern unsigned char	multi_status;
#define COL80	0x01
#define	ROLL	0x02
#define PCE	0x04
#define MAJMIN	0x08

#define	ST_LOCAL	0	/* status modem minitel */
#define ST_IDENT	1
#define	ST_DIST		2
#define	ST_WAIT		3
#define	ST_DIAL		4
#define ST_CONNECT	5

typedef struct s_touche {
	char	resName[32];
	char	nom[32];
	char	seq[10];
	} t_touche;

#define	AIGU_NONE_MSK	(1<<6)
#define	ECRAN_MSK	(1<<0)
#define CLAVIER_MSK	(1<<1)
#define MODEM_MSK	(1<<2)
#define PRISE_MSK	(1<<3)
#define TELEPH_MSK	(1<<4)
#define AIGU_ALL_MSK	(AIGU_ALL_MSK|ECRAN_MSK|CLAVIER_MSK|MODEM_MSK|PRISE_MSK\
			 |TELEPH_MSK)
extern unsigned char	aiguillage[NBR_MODULES][2]; /*[*][0]:emis;[*][1]:recep*/
extern unsigned char	aiguillage_L[NBR_MODULES][2];  /* standard local */
extern unsigned char	aiguillage_C[NBR_MODULES][2];  /* standard connecte */

#define ACQU_NONE_MSK		(1<<6)
#define NON_DIFF_MODEM_MSK	(1<<0)
#define NON_DIFF_PRISE_MSK	(1<<1)
#define NON_ACQU_MODEM_MSK	(1<<2)
#define NON_ACQU_PRISE_MSK	(1<<3)
#define PADX3_MSK		(1<<4)
#define ACQU_ALL_MSK		(NON_DIFF_MODEM_MSK|NON_DIFF_PRISE_MSK\
				 |NON_ACQU_MODEM_MSK|NON_ACQU_PRISE_MSK\
				 |PADX3_MSK|ACQU_NONE_MSK)
extern unsigned char	acquittement;

#define	CLA_NONE	(1<<6)
#define	CLA_ETEN	(1<<0)
#define	CLA_C0		(1<<2)
#define	CLA_ALL		(CLA_NONE|CLA_ETEN|CLA_C0)
extern unsigned	char	clavier_status;

#define ECRAN_NONE	(1<<6)
#define ECRAN_VEILLE	(1<<0)
				/* off <=> en veille */
#define ECRAN_ALL	(ECRAN_NONE|ECRAN_VEILLE)
extern unsigned char	ecran_status;

#define MODEM_NONE	(1<<6)
#define MODEM_PCE	(1<<0)
#define MODEM_FLUX	(1<<1)
#define MODEM_AA	(1<<2)
#define MODEM_ALL	(MODEM_NONE|MODEM_AA|MODEM_PCE|MODEM_FLUX)
extern unsigned char	modem_status;

/* Messages asynchrones interne a minitel */
#define ASN_UPDATE_STATUS	(unsigned char)(0x1|0x80)
#define ASN_REFRESH_STATUS	(unsigned char)(0x2|0x80)

#define ANNUAIRE_RANG_SIZE	5
#define ANNUAIRE_DESCR_SIZE	80

#define TAILLE_ANNUAIRE 14

typedef	struct s_numero {
	char	rang[ANNUAIRE_RANG_SIZE];
	char	description[ANNUAIRE_DESCR_SIZE];
	char	numero[NUMBER_LEN];
	} t_numero;
extern t_numero	annuaire[TAILLE_ANNUAIRE];

extern char	server_name[256];
extern char	server_host[65];
/*extern struct in_addr	server_host_addr;*/

extern unsigned char	idrom[];
extern unsigned char	idram1[];
extern unsigned char	idram2[];

extern unsigned char	init_string[];
extern int		fast_scroll;

extern int loop1200[2];

extern int	save_file;
extern char	player_mode;
extern int	stop_at_page;
extern int	should_ff_at_play;
extern int	total_file_length;
extern int	posit_in_file;

extern unsigned char	plan_car[L_VIDEOTEX+2][H_VIDEOTEX][2];
extern t_attribut	plan_attrib[L_VIDEOTEX+2][H_VIDEOTEX];

extern int	cur_x, cur_y;	/* position du curseur */
extern int	in_fd, out_fd, always_fd, to_fd, null_fd;
extern int	slave_fd, prot_out_fd;
extern int	ctrl_sock;
extern int	masque_ecran;

extern int	teleinfo_pid;

extern int	nbr_service;

extern char	user_level;
extern int	view_annexe;
extern int	log_popup;

extern char	replay_speed;
extern int	smooth_in;

extern int	connect_on;
extern int	server_has_change;

extern int	loop[2];

extern int	may_have_jpeg_flag;

#define	UPD_CTL_NONE	(0L)
#define	UPD_CTL_ROM	(1<<0)
#define	UPD_CTL_RAM1	(1<<1)
#define	UPD_CTL_RAM2	(1<<2)
#define	UPD_CTL_SVRNM	(1<<3)
#define	UPD_CTL_USRLVL	(1<<4)
#define	UPD_CTL_INISTR	(1<<5)
#define	UPD_CTL_RPLSPD	(1<<6)
#define	UPD_CTL_SMOOTH	(1<<7)
#define	UPD_CTL_CLAETD	(1<<8)
#define	UPD_CTL_CLAC0	(1<<9)
#define	UPD_CTL_MAJMIN	(1<<10)
#define	UPD_CTL_MSK	(1<<11)
#define	UPD_CTL_ROLL	(1<<12)
#define	UPD_CTL_PADX3	(1<<13)
#define	UPD_CTL_FSCROL	(1<<14)
#define	UPD_CTL_ANNEXE	(1<<15)
#define	UPD_CTL_LOGUP	(1<<16)
#define UPD_CTL_ALL	(UPD_CTL_NONE|UPD_CTL_ROM|UPD_CTL_RAM1|UPD_CTL_RAM2|UPD_CTL_SVRNM|UPD_CTL_USRLVL|UPD_CTL_INISTR|UPD_CTL_RPLSPD|UPD_CTL_SMOOTH|UPD_CTL_CLAETD|UPD_CTL_CLAC0|UPD_CTL_MAJMIN|UPD_CTL_MSK|UPD_CTL_ROLL|UPD_CTL_PADX3|UPD_CTL_FSCROL|UPD_CTL_ANNEXE|UPD_CTL_LOGUP)


/* minitel.c functions */
extern int	getinput M_DEC_PROTO((void));
extern void	getcar M_DEC_PROTO((unsigned char c, int flag));
extern void	quitte M_DEC_PROTO((int sts));
extern void	insert_videotex M_DEC_PROTO((unsigned char *s));
extern void	protocol M_DEC_PROTO((unsigned char *seq, int len));
extern void	reset_protocole M_DEC_PROTO((void));
extern void	status_aiguillage M_DEC_PROTO((unsigned char apropos, int sts));
extern void	status_acquittement M_DEC_PROTO((int sts));
extern void	status_terminal M_DEC_PROTO((int sts));
extern void	status_modem M_DEC_PROTO((int sts));
extern void	status_clavier M_DEC_PROTO((int sts));
extern int	write_prot M_DEC_PROTO((char *buf, int len, int sts));
extern int	write_from M_DEC_PROTO((unsigned char from, char *buf, int len));
extern void	end_of_teleinfo M_DEC_PROTO((int pid));
extern void	stop_teleinfo M_DEC_PROTO((int pid));
extern void	entete_tele M_DEC_PROTO((int j));
extern void	debut_tele M_DEC_PROTO((int c));
extern void	asynch_cmd M_DEC_PROTO((unsigned char c));
extern int	 getnext M_DEC_PROTO((void));

/* win.c & control.c functions */
extern int	init_win M_DEC_PROTO((int *argc, char **argv));
extern void	w_quitte M_DEC_PROTO((int sts));
extern void	dispatch_win M_DEC_PROTO((void));
extern void	w_update M_DEC_PROTO((int x, int y));
extern void	w_update_zone M_DEC_PROTO((int x, int y, int l, int h));
extern void	w_bell M_DEC_PROTO((void));
extern void	w_clignote M_DEC_PROTO((void));
extern void	curseur_remove M_DEC_PROTO((void));
extern void	curseur_set M_DEC_PROTO((void));
extern void	w_copie_ecran M_DEC_PROTO((int mode));
extern void	w_minitel_status M_DEC_PROTO((int sts));
extern void	w_change_input M_DEC_PROTO((void));
extern void	*w_set_input M_DEC_PROTO((int fd, void (*fct) ()));
extern void	w_del_input M_DEC_PROTO((void *id));
extern void	w_stop_file M_DEC_PROTO((void));
extern void	w_scroll M_DEC_PROTO((int x, int y, int xx, int yy, int l, int h));
extern void	w_masque M_DEC_PROTO((void));
extern void	w_unmasque M_DEC_PROTO((void));
extern void	w_set_mode M_DEC_PROTO((char mode));
extern void	w_ask_pass M_DEC_PROTO((char *prompt));
extern void	w_set_service M_DEC_PROTO((int which));
extern void	w_del_service M_DEC_PROTO((int which));
extern void	drcs_define M_DEC_PROTO((int c, int jeu, unsigned char *bitm, int quick));
extern void	w_update_control M_DEC_PROTO((long unsigned int what));
extern void	w_update_c0 M_DEC_PROTO((void));
#ifdef _ANSI_C_
extern void	w_status_line M_DEC_PROTO((void (*cancel)(), ...));
extern void	w_status_error M_DEC_PROTO((void (*cancel)(), ...));
extern void	log_info M_DEC_PROTO((int, ...));
extern void	log_error M_DEC_PROTO((int, ...));
#else
extern void	w_status_line M_DEC_PROTO(());
extern void	w_status_error M_DEC_PROTO(());
extern void	log_info M_DEC_PROTO(());
extern void	log_error M_DEC_PROTO(());
#endif
extern void	w_update_selection M_DEC_PROTO((int sx, int sy, int ex, int ey));
extern int	buf_write_out M_DEC_PROTO((int fd, char *buf, int len));
extern void	w_deiconify_raised M_DEC_PROTO((void));


/* codes.c functions */
extern int	myylex M_DEC_PROTO((char *yytobuf, int howmanyc));

/* ecran.c functions */
extern void	jeu_G2 M_DEC_PROTO((unsigned char c1, unsigned char c2));
extern void	g_mv M_DEC_PROTO((void));
extern void	d_mv M_DEC_PROTO((int fl));
extern void	h_mv M_DEC_PROTO((void));
extern void	carr_ret M_DEC_PROTO((void));
extern void	line_feed M_DEC_PROTO((int fl));
extern void	home M_DEC_PROTO((void));
extern void	home_clear M_DEC_PROTO((void));
extern void	move M_DEC_PROTO((unsigned char c1, unsigned char c2));
extern void	clear_end_line M_DEC_PROTO((void));
extern void	ecrire M_DEC_PROTO((unsigned char car));
extern void	car_rep M_DEC_PROTO((unsigned char nbr, unsigned char c));
extern void	bell M_DEC_PROTO((void));
extern void	sel_jeu M_DEC_PROTO((int code));
extern void	disp_aux M_DEC_PROTO((unsigned char *car));
extern void	reset_ecran M_DEC_PROTO((void));
extern int	init_ecran M_DEC_PROTO((void));
extern void	insert_l M_DEC_PROTO((int nbr));
extern void	dem_pos M_DEC_PROTO((void));
extern void	dem_pos_csi M_DEC_PROTO((void));
extern void	clr_g_c M_DEC_PROTO((void));
extern void	clr_h_c M_DEC_PROTO((void));
extern void	vers_bas M_DEC_PROTO((int nbr));
extern void	clr_scr M_DEC_PROTO((void));
extern void	vers_haut M_DEC_PROTO((int nbr));
extern void	vers_droite M_DEC_PROTO((int nbr));
extern void	clr_c_b M_DEC_PROTO((void));
extern void	clr_c_d M_DEC_PROTO((void));
extern void	supress_l M_DEC_PROTO((int nbr));
extern void	supress_c M_DEC_PROTO((int nbr));
extern void	insert_c M_DEC_PROTO((int nbr));
extern void	insert_l M_DEC_PROTO((int nbr));
extern void	clr_line M_DEC_PROTO((void));
extern void	move_csi M_DEC_PROTO((unsigned char *str));
extern void	vers_gauche M_DEC_PROTO((int nbr));
extern void	mode_insert M_DEC_PROTO((int value));
extern void	curseur_mode M_DEC_PROTO((int mode));
extern void	effectue M_DEC_PROTO((unsigned char code, int zone));
extern void	associer_g0 M_DEC_PROTO((int f));
extern void	associer_g1 M_DEC_PROTO((int f));



/* general function */
#ifdef _ANSI_C_
extern void	show_info M_DEC_PROTO((int, ...));
extern void	show_error M_DEC_PROTO((int, ...));
extern void	error M_DEC_PROTO((char *, ...));
#else
extern void	show_info M_DEC_PROTO(());
extern void	show_error M_DEC_PROTO(());
extern void	error M_DEC_PROTO(());
#endif

/* modem.c functions */
extern void	init_modem M_DEC_PROTO((int *argc, char **argv));
extern void	quitte_modem M_DEC_PROTO((void));
extern int	connection M_DEC_PROTO((int dev));
extern int	deconnexion M_DEC_PROTO((void));
extern int	deconnection M_DEC_PROTO(());
extern void	dial_modem M_DEC_PROTO((char *tmp_nbr));
extern void	dial_x25 M_DEC_PROTO((char *nbrd, char *data, char *passwd, int prof, int transc, int poss, int fast));
extern int	hang_modem M_DEC_PROTO((void));
extern void	close_modem M_DEC_PROTO((void));
extern int	open_file M_DEC_PROTO((char *name, int flags, int mode));
extern void	ctrl_modem M_DEC_PROTO((void));
extern void	int_modem M_DEC_PROTO((int sock, unsigned char *buf, int i));
extern int	status_minitel M_DEC_PROTO((void));
extern void	send_passwd M_DEC_PROTO((char *pass));
extern void	ask_list_service M_DEC_PROTO((void));
#ifdef _ANSI_C_
extern int	do_when_ready M_DEC_PROTO((int, ... ));
#else
extern int	do_when_ready M_DEC_PROTO(());
#endif
extern void	add_servers M_DEC_PROTO((long unsigned int msk, char *str));
extern void	bad_servers M_DEC_PROTO((long unsigned int msk, char *str));
extern void	del_servers M_DEC_PROTO((long unsigned int msk, char *str));
extern void	free_servers M_DEC_PROTO((long unsigned int msk));
extern void	cancel_connex M_DEC_PROTO((void));
extern void	when_ready_done M_DEC_PROTO((void));

/* teleinfo functions */
extern int	teleinfo M_DEC_PROTO((void));
extern int	mixte M_DEC_PROTO((void));

/* config file */
extern int	save_config M_DEC_PROTO((void));
extern int	load_config M_DEC_PROTO((void));
extern void	init_config M_DEC_PROTO((void));

/* jpeg extraction */
extern int	ext_jpeg M_DEC_PROTO((unsigned char));
extern void	reset_jpeg M_DEC_PROTO((void));
extern void	quitte_jpeg M_DEC_PROTO((void));

/*  old format extraction */
extern int	load_old M_DEC_PROTO((char *head, int page, char  *pages_name));

