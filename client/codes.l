%{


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
#include "minitel.h"

int	atoni M_DEC_PROTO((char *, int ));

unsigned char	buf_rep;

#ifdef ECHO
#undef ECHO
#endif
#define ECHO
/*
#define ECHO do {int i; for (i=0;i<yyleng;i++) fprintf(stderr,"<0x%02x>",yytext[i]);fflush(stderr); }while (0)

*/
/*
#ifdef YY_USER_ACTION
#undef YY_USER_ACTION
#endif
#define YY_USER_ACTION do {if (yy_act<(YY_END_OF_BUFFER-1) && yy_act) {int i; for (i=0;i<yyleng && yytext[i];i++) fprintf(stderr,"0x%02x:",yytext[i]);if (i) fprintf(stderr,"\n");(stderr);} }while (0)
*/



%}

SOH	\1
EOT	\4
ENQ	\5
BEL	\7
BS	\10
HT	\11

LF	\12
VT	\13
FF	\14
CR	\15
S0	\16
S1	\17
DLE	\20
Con	\21
Rep	\22
Sep	\23
Coff	\24
NACK	\25
SYN	\26
CAN	\30
SS2	\31
SUB	\32
ESC	\33
SS3	\35
RS	\36
US	\37
SPA	\40
DEL	\177
CSI	\33\[
Pn	[0-9]*
START	\151
STOP	\152

%%

[\200-\377]	;
{SS2}[ABCH][aeiouy]	jeu_G2(yytext[1], yytext[2]);
{SS2}[@D-GIJL-O][^\001-\037]	ecrire(buf_rep=yytext[2]);
{SS2}Kc			jeu_G2(yytext[1], yytext[2]);
{SS2}[-#$&',./018<=>jz{]	jeu_G2(yytext[1], yytext[1]);
{SS2}[ABCHK][^\001-\037aeiouyc]	ecrire(buf_rep=yytext[2]);
{SS2}[^\001-\037\-#$&',./018<=>jz{ABCHK]	ecrire(buf_rep='_');
{SS2}			;
{SYN}[aeiouy][ABCH]	jeu_G2(yytext[1], yytext[2]);	/* compatibilite */
	/*{SYN}[^\001-\037][@D-GIJL-O]	ecrire(buf_rep=yytext[1]);*/
{SYN}cK			jeu_G2(yytext[1], yytext[2]);	/* compatibilite */
	/*{SYN}[^\001-\037aeiouyc][ABCHK]	ecrire(buf_rep=yytext[1]);*/
{SYN}[ABCH][aeiouy]	jeu_G2(yytext[1], yytext[2]);	/* compatibilite */
{SYN}[@D-GIJL-O][^\001-\037]	ecrire(buf_rep=yytext[2]);
{SYN}Kc			jeu_G2(yytext[1], yytext[2]);	/* compatibilite */
{SYN}[-#$&',./018<=>jz{]  jeu_G2(yytext[1], yytext[1]);	/* compatibilite */
{SYN}[ABCHK][^\001-\037aeiouyc]	ecrire(buf_rep=yytext[2]);
{SYN}[^\001-\037\-#$&',./018<=>jz{ABCHK]	ecrire(buf_rep='_');
{SYN}			;
{BS}		g_mv();
{HT}		d_mv(0);
{LF}		line_feed(0);
{VT}		h_mv();
{CR}		carr_ret();
{CSI}{Pn}A	vers_haut(atoni(&yytext[2], yyleng-3));
{CSI}{Pn}B	vers_bas(atoni(&yytext[2], yyleng-3));
{CSI}{Pn}C	vers_droite(atoni(&yytext[2], yyleng-3));
{CSI}{Pn}D	vers_gauche(atoni(&yytext[2], yyleng-3));
{CSI}{Pn};?{Pn}H	move_csi(&yytext[2]);
{RS}		home();
{FF}		home_clear();
{US}[\100-\177][\100-\177]	move(yytext[1], yytext[2]);
{US}[0-2][0-9]			move(yytext[1], yytext[2]);
{CAN}		clear_end_line();
{CSI}0?J	clr_c_b();
{CSI}1J		clr_h_c();
{CSI}2J		clr_scr();
{CSI}0?K	clr_c_d();
{CSI}1K		clr_g_c();
{CSI}2K		clr_line();
{CSI}{Pn}P	supress_c(atoni(&yytext[2], yyleng-3));
{CSI}{Pn}@	insert_c(atoni(&yytext[2], yyleng-3));
{CSI}4h		mode_insert(1);
{CSI}4l		mode_insert(0);
{CSI}\<1h	curseur_mode(0);
{CSI}\<1l	curseur_mode(1);
{CSI}6n		dem_pos_csi();
{CSI}{Pn}M	supress_l(atoni(&yytext[2], yyleng-3));
{CSI}{Pn}L	insert_l(atoni(&yytext[2], yyleng-3));
{CSI}\?\{	error("Mode Teletel Videotex\n"); /* passage mode Teletel videotex */
{ESC}#{SPA}[@A-Z\\-_]	effectue(yytext[3], PLEIN_ECRAN);
{ESC}#\![@A-Z\\-_]	effectue(yytext[3], PLEINE_LIGNE);
{ESC}[@A-Z\\-_]	{effectue(yytext[1], PARALLELE);}
{SPA}		{
		buf_rep= *yytext;
		ecrire(*yytext);
		}
{DEL}		{
		buf_rep= *yytext;
		ecrire(*yytext);
		}
{Rep}[\40-\177]	car_rep(yytext[1], buf_rep);
{BEL}		bell();
{ESC}a		dem_pos();
{S0}		sel_jeu(1);
{S1}		sel_jeu(0);
{Con}		curseur_mode(1);
{Coff}		curseur_mode(0);
{ESC}[567][\40-\177]	disp_aux(yytext);
{ESC}\(@	associer_g0(0);
{ESC}\({SPA}B	associer_g0(1);
{ESC}\)c	associer_g1(0);
{ESC}\){SPA}C	associer_g1(1);
{ESC}{SPA}@	(void)write_from(0x50, "\037 Da~~U1AR2E3D@", 15); /* id gene */
{US}#{SPA}{SPA}{SPA}BI	entete_tele(0);	/* telechargement DRCS G0 */
{US}#{SPA}{SPA}{SPA}CI	entete_tele(1);	/* telechargement DRCS G1 */
{US}#[\41-\176]	debut_tele((int)yytext[2]);	/* debut telechargement DRCS */
%{
/*
{US}[\100-\177][\1-\77]		move(yytext[1], yytext[2]);
{US}[\100-\177][^\000-\037\100-\177] |
{US}[^\001-\037\100-\177][\100-\177] |
{US}[0-2][^\000-\0370-9] |
{US}[^\100-\1770-2\000][0-9] |
{US}[3-9\040-\057][[^\001-\037] |
{US}[^\001-\037][[\040-\057]	;
*/
%}
{US}[^\001-\037][^\001-\037]	;
{ESC}{SPA}[\040-\057]0		error("IAN >%s<\n", &yytext[1]);      /* IAN */
{ESC}\![\040-\057][\040-\057]0	error("Num accepte\n");	/* connexion effective */
{ESC}\"0			error("Error to connect from pavi\n"); /* Echec a la connexion */
{Sep}[\40-\177]		error("Ignore SEP<%x>\n",yytext[1]);
{SS3}[\40-\177]	;
{ESC}[\40-\57]+[\60-\177]{CR}?	{
		int i;
		error("unknow ESC");
		for (i=1; i<yyleng; i++)
		    error("<%x>", yytext[i]);
		error("\n");
		}
{CSI}([0-9]*;)*[0-9]*[\40-\57]*[^ABCDHJKP@hllML?\001-\037]	{
		int i;
		error("Discov `ESC[' sequ." );
		for (i=1; i<yyleng; i++)
		    error("<%x>", yytext[i]);
		error("\n");
		}
{ESC}[\40-\177]	error("unknow seq <%x><%x>\n",yytext[0],yytext[1]);
[\41-\176]	{
		buf_rep=yytext[0];
		ecrire(yytext[0]);
		}

%%


/*
extern int	atoi M_DEC_PROTO((char *));
*/

#ifdef M_USE_PROTOS
int	atoni(char *str, int n)
#else
int	atoni(str, n)
char	*str;
int	n;
#endif
{
char	buf[10];
static int	res;

if (!n) return (1);
n=n>9?9:n;
(void)strncpy(buf, str, n);
buf[n+1]='\0';
res=(atoi(buf));
return (res);
}

