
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

#include "minitel.h"


/******************************************************************************/

int	s_cur_x, s_cur_y;	/* position sauvee du curseur */
int	curseur;		/* visibilite du curseur */
t_attribut attrib_c0={Noir, Blanc, Normale, Fixe,
		      0, PART_NORM, 0, 0, SET_COURANT};
			/* attribut courtant 0 */
t_attribut attrib_s0={Noir, Blanc, Normale, Fixe,
		      0, PART_NORM, 0, 0, SET_DELIMIT};
			/* attribut serie 0 */
t_attribut attrib_c;	/* attribut courant */
t_attribut attrib_s;	/* attribut serie */
t_attribut attrib_sv;	/* attribut sauve */
int	g0bis_sv, g1bis_sv;

unsigned char	last_seq[LG_MSG];
int	jeu;
int	g0bis;
int	g1bis;
int	insert_mode;
t_couleurs	last_fond;
int	largeur_caract, hauteur_caract;
int	largeur_caract_sv, hauteur_caract_sv;
int	curseur_sv;

#ifndef TRUE
#define TRUE	1
#endif
#ifndef FALSE
#define FALSE	0
#endif
#define	ALLFALSE -1

void change_attrib M_DEC_PROTO((t_attribut *dst, t_attribut attrib_n, int update));
void reset_attrib M_DEC_PROTO((void));
void change_until M_DEC_PROTO((int x, int y, t_attribut attribut, int flag));
void scroll M_DEC_PROTO((int x, int y, int l, int h, int xx, int yy, int flag));
void clear_zone M_DEC_PROTO((int x, int y, int l, int h));
void vers_cur M_DEC_PROTO((int x, int y));
static void change_flag M_DEC_PROTO((unsigned char *dst, unsigned char flag, unsigned char src));

/******************************************************************************/

#ifdef M_USE_PROTOS
int init_ecran  (void)
#else
int	init_ecran()
#endif
{
int	i,j;
t_attribut	s0,c0,atr;

insert_mode=FALSE;
cur_x=s_cur_x=1;
cur_y=s_cur_y=R_VIDEOTEX;
curseur_sv=0;
g1bis_sv=g0bis_sv=0;

jeu=0;
g1bis=g0bis=0;
masque_ecran=1;
s0=attrib_s0;
c0=attrib_c0;
c0.mask=SET_COURANT|SET_COURANT1;
change_attrib(&atr,s0,TRUE);
change_attrib(&atr,c0,TRUE);
atr.partie=PART_NORM;
atr.jeu=jeu;
for (j=0; j<H_VIDEOTEX; j++) {
	plan_attrib[0][j]=atr;
	}
reset_attrib();
curseur=0;
last_fond=Noir;

for (i=1; i<(L_VIDEOTEX+1); i++) {
    for (j=0; j<H_VIDEOTEX; j++) {
	plan_car[i][j][0]=' ';
	plan_car[i][j][1]=' ';
	plan_attrib[i][j]=plan_attrib[0][j];
	plan_attrib[i][j].caract=Noir;
	plan_attrib[i][j].mask=SET_COURANT1;
	plan_attrib[i][j].jeu=1;
	}
    }
/*
curseur_mode(0);
w_update_zone(1, 0, L_VIDEOTEX, H_VIDEOTEX);
*/
return 0;
}

#ifdef M_USE_PROTOS
void reset_ecran  (void)
#else
void	reset_ecran()
#endif
{
last_fond=Noir;
insert_mode=FALSE;
cur_x=s_cur_x=1;
curseur_sv=0;
g0bis_sv=g1bis_sv=0;
cur_y=s_cur_y=R_VIDEOTEX;
jeu=0;
g0bis=g1bis=0;
reset_attrib();
masque_ecran=1;
curseur_mode(0);
w_update_zone(1, 0, L_VIDEOTEX, H_VIDEOTEX);
w_update_control(UPD_CTL_ALL);
}

#ifdef M_USE_PROTOS
void disp_aux  (unsigned char *car)
#else
void	disp_aux(car)
unsigned char	car[1];
#endif
{
/*UPDATE*/
}

#ifdef M_USE_PROTOS
void check_taille  (void)
#else
void	check_taille()
#endif
{
if ((cur_y<2 && (attrib_c.taille==Double_hauteur ||
		attrib_c.taille==Double_taille))
    || (cur_y<1)) {
	attrib_c.taille=Normale;
	largeur_caract=1;
	hauteur_caract=1;
	}
}
#ifdef M_USE_PROTOS
void car_rep  (unsigned char nbr, unsigned char c)
#else
void	car_rep(nbr, c)
unsigned char	nbr, c;
#endif
{
int	i;

nbr-='@';
for (i=1; i<=nbr; i++)
	ecrire(c);
}

#ifdef M_USE_PROTOS
void sel_jeu  (int code)
#else
void	sel_jeu(code)
int	code;
#endif
{

attrib_c.taille=Normale;
largeur_caract=hauteur_caract=1;
attrib_c.status &= ~(SET_INVERSION | SET_SEPARE | SET_SOULIGNE);

if (code==0 && JEU(jeu)==1) {
    attrib_c.mask=SET_COURANT;
    }
if (code==1 && JEU(jeu)==0) {
    attrib_c.fond=last_fond;
    if (JEU(jeu)==1 && (attrib_s.mask & SET_DELIMIT_G)) {	/* DEL.FOND */
	unsigned long	mask;

	mask= attrib_s.mask;
	attrib_s.mask=SET_DELIMIT_G;
	change_attrib(&attrib_c, attrib_s, TRUE);
	attrib_s.mask= mask & (~SET_DELIMIT_G);
	}
    attrib_c.mask=SET_COURANT1;
    }
jeu=code | ((code==0)?g0bis:g1bis)*JEU_BIS_MSK;
if (cur_y==0) {
    g0bis_sv=g1bis_sv=0;
    attrib_sv.jeu=JEU(attrib_sv.jeu);
    }
}

#ifdef M_USE_PROTOS
void associer_g0  (int f)
#else
void	associer_g0(f)
int	f;
#endif
{
error("Association G0=%s\n", f?"G0'":"G0");
g0bis=f;
jeu=JEU(jeu) | ((JEU(jeu)==0)?g0bis:g1bis)*JEU_BIS_MSK;
}

#ifdef M_USE_PROTOS
void associer_g1  (int f)
#else
void	associer_g1(f)
int	f;
#endif
{
error("Association G1=%s\n", f?"G1'":"G1");
g1bis=f;
jeu=JEU(jeu) | ((JEU(jeu)==0)?g0bis:g1bis)*JEU_BIS_MSK;
}

#ifdef M_USE_PROTOS
void set_attrib  (int x, int y, int i, int j)
#else
void	set_attrib(x, y, i, j)
int	x, y;
int	i, j;
#endif
{
/*t_attribut	c;*/

change_attrib(&plan_attrib[x][y], attrib_c, TRUE);
plan_attrib[x][y].jeu=jeu;
if (JEU(jeu)==1) {
	plan_attrib[x][y].taille=Normale;
	plan_attrib[x][y].partie=PART_NORM;
	}
else {
    plan_attrib[cur_x+i][cur_y-j].partie=
			((attrib_c.taille&Double_largeur)?
			  (i?PART_DROITE:PART_GAUCHE):PART_NORM)
			| ((attrib_c.taille&Double_hauteur)?
			    (j?PART_HAUT:PART_BAS):PART_NORM);
    }
}


#ifdef M_USE_PROTOS
void jeu_G2  (unsigned char c1, unsigned char c2)
#else
void	jeu_G2(c1,c2)
unsigned char	c1,c2;
#endif
{
int	i,j, jeu_l;
t_attribut	atr;

if (JEU(jeu)==1) return;

if (c1=='a' || c1=='c' || c1=='e' || c1=='i' || c1=='o' || c1=='u' || c1=='y') {
    jeu_l=0;
    }
else if ( c1=='A' || c1=='B' || c1=='C' || c1=='H' || c1=='K') {
    unsigned char c;

    c=c1;
    c1=c2;
    c2=c;
    jeu_l=0;
    }
else if (c1>=' ') {
    c2=' ';
    jeu_l=2;
    }
else {
    return;
    }

if (IS_BIS(jeu) && jeu_l==0) {
    c2=' ';
    jeu_l=0 | JEU_BIS_MSK;
    }

if (insert_mode) {
    int ssy, j;
    ssy=cur_y;

    for (j=0; j<hauteur_caract; j++) {
	insert_c(largeur_caract);
	cur_y--;
	}
    cur_y=ssy;
    }

for (i=largeur_caract-1; i>=0; i--) {
    for (j=0; j<hauteur_caract; j++) {
	if (plan_attrib[cur_x+i][cur_y-j].mask & SET_DELIMIT) {	
	    atr=plan_attrib[cur_x-1][cur_y-j];
	    atr.mask=plan_attrib[cur_x+i][cur_y-j].mask & SET_DELIMIT;
	    plan_attrib[cur_x+i][cur_y-j].mask=SET_NONE;
	    change_until(cur_x+i, cur_y-j, atr, FALSE);
	    }
	set_attrib(cur_x+i,cur_y-j,i,j);
	plan_car[cur_x+i][cur_y-j][0]=c1;
	plan_car[cur_x+i][cur_y-j][1]=c2;
	plan_attrib[cur_x+i][cur_y-j].jeu=jeu_l;
	}
    }

w_update_zone(cur_x, cur_y+1-hauteur_caract, largeur_caract, hauteur_caract);
d_mv(1);
}

#ifdef M_USE_PROTOS
void depl_cur  (int x, int y, int step)
#else
void	depl_cur(x,y,step)
int	x,y,step;
#endif
{
int	flag;

flag=0;
if (curseur) {
    curseur_remove();
    flag=1;
    }

do {
    if (x>L_VIDEOTEX) {
	if (y>=R_VIDEOTEX) {
	    y+=step;
	    x=1;
	    }
	else {
	    x=L_VIDEOTEX;
	    break;
	    }
	}
    else if (x<1) {
	if (y>=R_VIDEOTEX) {
	    x=L_VIDEOTEX;
	    y--;
	    }
	else {
	    x=1;
	    break;
	    }
	}
    if (cur_y==0) break;
    if (y>=H_VIDEOTEX) {
	if (multi_status & ROLL) {
	    scroll( 1, (R_VIDEOTEX+1+(y-H_VIDEOTEX)),
		    L_VIDEOTEX, H_VIDEOTEX-R_VIDEOTEX-1-(y-H_VIDEOTEX), 
		    1,  R_VIDEOTEX, TRUE);
	    y=H_VIDEOTEX-1;
	    }
	else {
	    y=1;
	    }
	}
    else if (y<R_VIDEOTEX) {
	if (multi_status & ROLL) {
	    scroll( 1,  R_VIDEOTEX,
		    L_VIDEOTEX, H_VIDEOTEX-R_VIDEOTEX-1+(y-R_VIDEOTEX+1), 
		    1, (R_VIDEOTEX+1-(y-R_VIDEOTEX+1)), TRUE);
	    y=R_VIDEOTEX;
	    }
	else {
	    y=H_VIDEOTEX-1;
	    }
	}
    } while(0);
cur_x=x; cur_y=y;
check_taille();
if (flag) curseur_set();
}

#ifdef M_USE_PROTOS
void move  (unsigned char c1, unsigned char c2)
#else
void	move(c1,c2)
unsigned char	c1,c2;
#endif
{
static unsigned char	str[3]="  ";
int	x,y;
int	flag;


if (c1>='0' && c1<='2' && c2>='0' && c2<='9') {
	str[0]=c1;
	str[1]=c2;
	x=1;
	y=atoi(str);
	}
else if (c1>='@' && c1<=('@'+24)) {
	if (c2<='@') {
	    x=c2 / 0x10;
	    y=c2 % 0x10;
	    }
	else if (c2>='A' && c2<=('@'+79)) {
	    x=(int)(c2-'@');
	    y=(int)(c1-'@');
	    }
	else {
	    error("Bad curseur position %x,%x\n",(int)c1,(int)c2);
	    return;
	    }
	}
else {
	error("Bad curseur position %x,%x\n",(int)c1,(int)c2);
	return;
	}

flag=0;
if (curseur) {
    curseur_remove();
    flag=1;
    }
if (y>=H_VIDEOTEX) y=H_VIDEOTEX-1;
else if (y<0) y=0;
if (x>L_VIDEOTEX) x=L_VIDEOTEX;
else if (x<1) x=1;

if (cur_y!=0 && y==0) {
	s_cur_y=cur_y;
	s_cur_x=cur_x;
	attrib_sv=attrib_c;
	attrib_sv.jeu=jeu;
/*	attrib_sv.jeu=JEU(jeu);	 not sure about JEU */
	g0bis_sv=g0bis;
	g1bis_sv=g1bis;
	g1bis=g0bis=0;		 /* and this also */
	attrib_sv.jeu=jeu;
	largeur_caract_sv=largeur_caract;
	hauteur_caract_sv= hauteur_caract;
	curseur_sv=curseur;
	jeu=JEU(jeu);
	}
cur_x=x; cur_y=y;
reset_attrib();

check_taille();
if (flag) curseur_set();
}

#ifdef M_USE_PROTOS
void home  (void)
#else
void	home()
#endif
{
depl_cur(1,1,1);
reset_attrib();
}

#ifdef M_USE_PROTOS
void carr_ret  (void)
#else
void	carr_ret()
#endif
{
depl_cur(1,cur_y,1);
}

#ifdef M_USE_PROTOS
void g_mv  (void)
#else
void	g_mv()
#endif
{

depl_cur(cur_x-1, cur_y,1);
}

#ifdef M_USE_PROTOS
void line_feed  (int fl)
#else
void	line_feed(fl)
int	fl;
#endif
{
if (cur_y==0) {
    attrib_c=attrib_sv;
    g0bis=g0bis_sv;
    g1bis=g1bis_sv;
    jeu=attrib_sv.jeu;
    depl_cur(s_cur_x, s_cur_y,1);
    largeur_caract=largeur_caract_sv;
    hauteur_caract=hauteur_caract_sv;
    curseur_mode(curseur=curseur_sv);
    s_cur_y=1;
    }
else
    depl_cur(cur_x, cur_y+(fl?hauteur_caract:1),(fl?hauteur_caract:1));
}

#ifdef M_USE_PROTOS
void d_mv  (int fl)
#else
void	d_mv(fl)
int	fl;
#endif
{
depl_cur(cur_x+(fl?largeur_caract:1), cur_y,(fl?hauteur_caract:1));
}

#ifdef M_USE_PROTOS
void h_mv  (void)
#else
void	h_mv()
#endif
{
depl_cur(cur_x, cur_y-1,1);
}

#ifdef M_USE_PROTOS
void effectue  (unsigned char code, int zone)
#else
void	effectue(code, zone)
unsigned char	code;
int		zone;
#endif
{
int	status;
#define SANS_ERREUR	0
#define AVEC_ERREUR	1
#define EN_SERIE	1

status=SANS_ERREUR;


switch(code) {
case 0x40:
case 0x41:
case 0x42:
case 0x43:
case 0x44:
case 0x45:
case 0x46:
case 0x47:
	attrib_c.caract = Noir + code - 0x40;	
	attrib_c.mask|=SET_CARACT;
	break;
case 0x50:
case 0x51:
case 0x52:
case 0x53:
case 0x54:
case 0x55:
case 0x56:
case 0x57:
    last_fond=attrib_s.fond = Noir + code - 0x50;	
    if (JEU(jeu)==1) {	/* DEL.FOND */
	attrib_c.fond= attrib_s.fond;
	}
    else {
	attrib_s.mask|=SET_FOND;
	}
    status=EN_SERIE;
    break;
case 0x5E:
	if (JEU(jeu)==1) {
	    attrib_s.fond = Transparent;
	    attrib_s.mask&=~SET_FOND;
	    }
	status=EN_SERIE;
	break;
case 0x5A:
case 0x59:
	if (JEU(jeu)==1) {
	    change_flag(&attrib_c.status, SET_SEPARE,
					  (code - 0x59)?SET_SEPARE:0);
	    attrib_c.mask|=SET_SEPARE;
	    }
	else {
	    change_flag(&attrib_s.status,
			SET_SOULIGNE, (code - 0x59)?SET_SOULIGNE:0);
	    attrib_s.mask|=SET_SOULIGNE;
	    status=EN_SERIE;
	    }
	break;
case 0x4C:
case 0x4D:
case 0x4E:
case 0x4F:
    {
	static t_taille translat[4]=
	{Normale, Double_hauteur, Double_largeur, Double_taille};

	if (JEU(jeu)==1) break;
	attrib_c.taille=translat[code - 0x4C];
	attrib_c.mask|=SET_TAILLE;
	check_taille();

	if (attrib_c.taille&Double_largeur)
		largeur_caract=2;
	else
		largeur_caract=1;
	if (attrib_c.taille&Double_hauteur)
		hauteur_caract=2;
	else
		hauteur_caract=1;
    }
	break;
case 0x48:
case 0x49:
	attrib_c.clignote=0x49-code;
	attrib_c.mask|=SET_CLIGNOTE;
	break;
case 0x80+0x30:
	attrib_c.clignote=Inverse;
	attrib_c.mask|=SET_CLIGNOTE;
	break;
case 0x80+0x21:
	attrib_c.clignote=I_reduite;
	attrib_c.mask|=SET_CLIGNOTE;
	break;
case 0x58:
	if (zone==PLEIN_ECRAN) {
	    if (!masque_ecran) {
		masque_ecran=1;
		w_update_control(UPD_CTL_MSK);
		}
	    }
	else {
	    attrib_s.status|=SET_MASQUE;
	    attrib_s.mask|=SET_MASQUE;
	    status=EN_SERIE;
	    }
	break;
case 0x5F:
	if (zone==PLEIN_ECRAN) {
	    if (masque_ecran) {
		masque_ecran=0;
		w_update_control(UPD_CTL_MSK);
		}
	    }
	else {
	    attrib_s.status|=SET_MASQUE;
	    attrib_s.mask|=SET_MASQUE;
	    status=EN_SERIE;
	    }
	break;
case 0x5C:
case 0x5D:
	if (JEU(jeu)!=1) {
	    change_flag(&attrib_c.status, SET_INVERSION,
					  (code-0x5C)?SET_INVERSION:0);
	    attrib_c.mask|=SET_INVERSION;
	    }
	break;
case 0x4B:
	break;
case 0x4A:
	break;
case 0x80+0x53:
case 0x80+0x54:
	change_flag(&attrib_c.status, SET_MARQUE, (0x54-code)?SET_MARQUE:0);
	attrib_c.mask|=SET_MARQUE;
	break;
default:
	error("can't understand <ESC>..<%x>\n",code);
	status=AVEC_ERREUR;
	break;
    }
/*
if (status==SANS_ERREUR)
    change_attrib(&plan_attrib[cur_x][cur_y], attrib_c, TRUE);

w_update(cur_x, cur_y);
*/
}

#ifdef M_USE_PROTOS
long unsigned int cmp_serie  (t_attribut src, t_attribut dst)
#else
unsigned long	cmp_serie(src, dst)
t_attribut	dst,src;
#endif
{
unsigned long	res;

res=SET_NONE;
if ((src.fond != dst.fond) && (src.mask & SET_FOND))
	res|=SET_FOND;
if (((src.status & SET_MASQUE) != (dst.status & SET_MASQUE))
    && (src.mask & SET_MASQUE))
	res|=SET_MASQUE;
if (((src.status & SET_SOULIGNE)!= (dst.status & SET_SOULIGNE))
    && (src.mask & SET_SOULIGNE))
	res|=SET_SOULIGNE;
return res;
}

#ifdef M_USE_PROTOS
void change_attrib  (t_attribut *dst, t_attribut attrib_n, int update)
#else
void	change_attrib(dst, attrib_n, update)
t_attribut	*dst,attrib_n;
int		update;
#endif
{
t_attribut	attrib;

attrib= *dst;

if (attrib_n.mask & SET_FOND)
	attrib.fond=attrib_n.fond;
if (attrib_n.mask & SET_CARACT)
	attrib.caract=attrib_n.caract;
if (attrib_n.mask & SET_TAILLE)
	attrib.taille=attrib_n.taille;
if (attrib_n.mask & SET_CLIGNOTE)
	attrib.clignote=attrib_n.clignote;
if (attrib_n.mask & SET_MASQUE)
	change_flag(&attrib.status, SET_MASQUE, attrib_n.status);
if (attrib_n.mask & SET_INVERSION)
	change_flag(&attrib.status, SET_INVERSION, attrib_n.status);
if (attrib_n.mask & SET_MARQUE)
	change_flag(&attrib.status, SET_MARQUE, attrib_n.status);
if (attrib_n.mask & SET_SEPARE)
	change_flag(&attrib.status, SET_SEPARE, attrib_n.status);
if (attrib_n.mask & SET_PROTECT)
	change_flag(&attrib.status, SET_PROTECT, attrib_n.status);
if (attrib_n.mask & SET_SOULIGNE)
	change_flag(&attrib.status, SET_SOULIGNE, attrib_n.status);
if (update)
	attrib.mask|=attrib_n.mask;

*dst=attrib;
}


#ifdef M_USE_PROTOS
void ecrire  (unsigned char car)
#else
void	ecrire(car)
unsigned char car;
#endif
{
int	i,j;
t_attribut	atr;

if (car<' ' && car>0x7f) {
    error("Unknown caracter: %x\n",(int)car);
    return;
    }

if (insert_mode) {
    int ssy, j;
    ssy=cur_y;

    for (j=0; j<hauteur_caract; j++) {
	insert_c(largeur_caract);
	cur_y--;
	}
    cur_y=ssy;
    }

if ((car==' ' ) && (attrib_s.mask & SET_DELIMIT)) {	/* DELIMITEUR */
    atr=attrib_s;
    atr.mask=SET_DELIMIT;
    for (j=0; j<hauteur_caract; j++) {
	change_until(cur_x+largeur_caract, cur_y-j, atr, TRUE);
	for (i=0; i<largeur_caract; i++) {
	    change_attrib(&plan_attrib[cur_x+i][cur_y-j],atr,TRUE);
	    set_attrib(cur_x+i,cur_y-j,i,j);
	    plan_attrib[cur_x+i][cur_y-j].partie=PART_NORM;
	    plan_car[cur_x+i][cur_y-j][0]=' ';
	    plan_car[cur_x+i][cur_y-j][1]=' ';
	    }
	}
    attrib_s.mask=SET_NONE;
    }
else if (JEU(jeu)==1) {	/* Del fond */
    if (plan_attrib[cur_x][cur_y].mask
	& SET_DELIMIT & ~SET_DELIMIT_G) {	/*Ecrase DEL. non G */
	atr=plan_attrib[cur_x-1][cur_y];
	atr.mask=SET_DELIMIT & ~SET_DELIMIT_G;
	plan_attrib[cur_x][cur_y].mask=SET_NONE;
	change_until(cur_x, cur_y, atr, FALSE);
	}
    atr=attrib_c;
    atr.mask=SET_DELIMIT_G;
    change_until(cur_x+1, cur_y, atr, TRUE);
    set_attrib(cur_x,cur_y,0,0);
    plan_attrib[cur_x][cur_y].partie=PART_NORM;
    plan_car[cur_x][cur_y][0]=car;
    plan_car[cur_x][cur_y][1]=' ';
    }
else {	/* simple caract */
    for (i=largeur_caract-1; i>=0; i--) {
	for (j=0; j<hauteur_caract; j++) {
	    if (plan_attrib[cur_x+i][cur_y-j].mask & SET_DELIMIT) {	
		atr=plan_attrib[cur_x-1][cur_y-j];
		atr.mask=plan_attrib[cur_x+i][cur_y-j].mask & SET_DELIMIT;
		plan_attrib[cur_x+i][cur_y-j].mask=SET_NONE;
		change_until(cur_x+i, cur_y-j, atr, FALSE);
		}
	    set_attrib(cur_x+i,cur_y-j,i,j);
	    plan_car[cur_x+i][cur_y-j][0]=car;
	    plan_car[cur_x+i][cur_y-j][1]=' ';
	    }
	}
    }
w_update_zone(cur_x, cur_y+1-hauteur_caract, largeur_caract, hauteur_caract);
d_mv(1);
}

/*
met a jour les attribut d'une ligne a partir de la position x,y avec
attribut. L'update depend de flag.
flag<0: pas de d'update
flag=0: update toute position ou l'attribut a change sauf a x,y
flag>0:  // ....................................//   plus a x,y
*/
   
#ifdef M_USE_PROTOS
void change_until  (int x, int y, t_attribut attribut, int flag)
#else
void	change_until(x, y, attribut, flag)
int	x,y, flag;
t_attribut	attribut;
#endif
{
int	i;
t_attribut	atr;

atr=attribut;
for (i=x; i<=L_VIDEOTEX; i++) {
    atr.mask&=~(plan_attrib[i][y].mask & SET_DELIMIT);
    if (!(atr.mask & SET_DELIMIT))
	break;
    if (!cmp_serie(atr, plan_attrib[i][y])) 
	break;
    change_attrib(&plan_attrib[i][y], atr, FALSE);
    }
/* should be an error (Cf. bug record videotex from fichieux)
if (i>L_VIDEOTEX)
    i=L_VIDEOTEX;
*/
if (flag<0) return;
if (flag>0)
    w_update_zone(x, y, i-x, 1);
else if ((i-x)>1)
    w_update_zone(x+1, y, i-x-1, 1);
}

#ifdef M_USE_PROTOS
void update_serie  (int x, int y)
#else
void	update_serie(x, y)
int	x,y;
#endif
{
/*
int i;
unsigned long	mask;

mask=SET_NONE;
for (i=0;i<=x;i++)
    if (plan_attrib[i][y].mask & SET_DELIMIT)
	change_attrib(&attrib_s, plan_attrib[i][y], FALSE);
*/
attrib_s=plan_attrib[cur_x-1][cur_y];
attrib_s.mask=SET_NONE;
}

#ifdef M_USE_PROTOS
void reset_attrib  (void)
#else
void	reset_attrib()
#endif
{
last_fond=Noir;
change_attrib(&attrib_c,plan_attrib[0][cur_y],FALSE);
attrib_c.mask=SET_COURANT;
change_attrib(&attrib_s,plan_attrib[0][cur_y],FALSE);
attrib_s.mask=SET_NONE;
/*attrib_sv=attrib_c0;*/
jeu=0 | (g0bis*JEU_BIS_MSK);
largeur_caract=hauteur_caract=1;
}

#ifdef M_USE_PROTOS
void home_clear  (void)
#else
void	home_clear()
#endif
{
int	i,j;
/*
char buf[256];
error("Press <Return>\n");
read(0,buf,256);
*/
for (i=1; i<=L_VIDEOTEX; i++) {
    for (j=R_VIDEOTEX; j<H_VIDEOTEX; j++) {
	plan_car[i][j][0]=' ';	/* bloque graphique */
	plan_car[i][j][1]=' ';
	plan_attrib[i][j]=plan_attrib[0][j];
	plan_attrib[i][j].jeu=1;
	plan_attrib[i][j].caract=Noir;
	plan_attrib[i][j].mask=SET_COURANT1;
	}
    }
reset_attrib();
may_have_jpeg_flag=0;
w_update_zone(1, 0, L_VIDEOTEX, H_VIDEOTEX);
depl_cur(1,R_VIDEOTEX,1);
}

#ifdef M_USE_PROTOS
void clear_end_line  (void)
#else
void	clear_end_line()
#endif
{
int	i,j;
t_attribut	atr;

atr.mask=SET_DELIMIT|SET_DELIMIT_G;
for (j=cur_y-hauteur_caract+1; j<=cur_y; j++) {
    atr=plan_attrib[cur_x-1][j];
    for (i=cur_x; i<=L_VIDEOTEX; i++) {
	    plan_car[i][j][0]=' ';
	    plan_car[i][j][1]=' ';
	    plan_attrib[i][j].mask=attrib_c.mask;
	    change_attrib(&plan_attrib[i][j], atr, FALSE);
	    set_attrib(i,j,0,0);
	    plan_attrib[i][j].partie=PART_NORM;
	    plan_attrib[i][j].taille=Normale;
	    }
    }
w_update_zone(cur_x, cur_y-hauteur_caract+1, L_VIDEOTEX-cur_x+1,hauteur_caract);
}

#ifdef M_USE_PROTOS
void curseur_mode  (int mode)
#else
void	curseur_mode(mode)
int	mode;
#endif
{
if (curseur && !mode) {
	curseur_remove();
	}
else if (!curseur && mode) {
	curseur_set();
	}
curseur=mode;
}

#ifdef M_USE_PROTOS
void bell  (void)
#else
void	bell()
#endif
{
w_bell();
}

#ifdef M_USE_PROTOS
void dem_pos  (void)
#else
void	dem_pos()
#endif
{
static 	unsigned char	tmp[4]="\037@@";

tmp[1]=cur_y+'@';
tmp[2]=cur_x+'@';
write_prot(tmp,3, TRUE);
}

#ifdef M_USE_PROTOS
void dem_pos_csi  (void)
#else
void	dem_pos_csi()
#endif
{
unsigned char	tmp[10];	/* CSIrr;ccH */

sprintf(tmp,"\033[%d;%dH", cur_y, cur_x);
(void)write_from(0x50, tmp, strlen(tmp));
}

#ifdef M_USE_PROTOS
void clr_g_c  (void)
#else
void	clr_g_c()
#endif
{
clear_zone   (1, cur_y, cur_x, 1);
w_update_zone(1, cur_y, cur_x, 1);
}

#ifdef M_USE_PROTOS
void clr_h_c  (void)
#else
void	clr_h_c()
#endif
{
clear_zone   (1, 1, L_VIDEOTEX, cur_y-1);
clear_zone   (1, cur_y, cur_x, 1);
w_update_zone(1, 1, L_VIDEOTEX, cur_y);
}

#ifdef M_USE_PROTOS
void vers_bas  (int nbr)
#else
void	vers_bas(nbr)
int	nbr;
#endif
{
vers_cur(cur_x, cur_y+nbr);
}

#ifdef M_USE_PROTOS
void clr_scr  (void)
#else
void	clr_scr()
#endif
{
clear_zone   (1, 1, L_VIDEOTEX, H_VIDEOTEX-1);
may_have_jpeg_flag=0;
w_update_zone(1, 1, L_VIDEOTEX, H_VIDEOTEX-1);
}

#ifdef M_USE_PROTOS
void vers_haut  (int nbr)
#else
void	vers_haut(nbr)
int	nbr;
#endif
{
vers_cur(cur_x, cur_y-nbr);
}

#ifdef M_USE_PROTOS
void vers_droite  (int nbr)
#else
void	vers_droite(nbr)
int	nbr;
#endif
{
vers_cur(cur_x+nbr, cur_y);
}

#ifdef M_USE_PROTOS
void clr_c_b  (void)
#else
void	clr_c_b()
#endif
{
clear_zone   (1, cur_y+1, L_VIDEOTEX, H_VIDEOTEX-(cur_y+1));
clear_zone   (cur_x, cur_y, L_VIDEOTEX-cur_x+1, 1);
w_update_zone(1, cur_y, L_VIDEOTEX, H_VIDEOTEX-cur_y);
}

#ifdef M_USE_PROTOS
void clr_c_d  (void)
#else
void	clr_c_d()
#endif
{
clear_zone   (cur_x, cur_y, L_VIDEOTEX-cur_x+1, 1);
w_update_zone(cur_x, cur_y, L_VIDEOTEX-cur_x+1, 1);
}

#ifdef M_USE_PROTOS
void supress_l  (int nbr)
#else
void	supress_l(nbr)
int	nbr;
#endif
{
if (nbr>(H_VIDEOTEX-cur_y)) nbr=(H_VIDEOTEX-cur_y);
scroll(1, cur_y+nbr, L_VIDEOTEX, H_VIDEOTEX-(cur_y+nbr), 1, cur_y, TRUE);
}

#ifdef M_USE_PROTOS
void supress_c  (int nbr)
#else
void	supress_c(nbr)
int	nbr;
#endif
{
if (nbr>(L_VIDEOTEX-cur_x+1)) nbr=L_VIDEOTEX-cur_x+1;
scroll(cur_x+nbr, cur_y, L_VIDEOTEX-(cur_x+nbr-1), 1, cur_x, cur_y, TRUE);
}

#ifdef M_USE_PROTOS
void insert_c  (int nbr)
#else
void	insert_c(nbr)
int	nbr;
#endif
{
int	i;
if (nbr>(L_VIDEOTEX-cur_x+1)) nbr=L_VIDEOTEX-cur_x+1;
scroll(cur_x, cur_y, L_VIDEOTEX-(cur_x+nbr-1), 1, cur_x+nbr, cur_y, FALSE);

for (i=0; i<nbr; i++) {
    plan_car[cur_x+i][cur_y][0]=' ';
    plan_car[cur_x+i][cur_y][1]=' ';
    if (JEU(plan_attrib[cur_x+i][cur_y].jeu)!=1)
	plan_attrib[cur_x+i][cur_y].jeu=0;
    }
w_update(cur_x, cur_y);
}

#ifdef M_USE_PROTOS
void insert_l  (int nbr)
#else
void	insert_l(nbr)
int	nbr;
#endif
{
if (nbr>(H_VIDEOTEX-cur_y)) nbr=(H_VIDEOTEX-cur_y);
scroll(1, cur_y, L_VIDEOTEX, H_VIDEOTEX-(cur_y+nbr), 1, cur_y+nbr, TRUE);
}

#ifdef M_USE_PROTOS
void clr_line  (void)
#else
void	clr_line()
#endif
{
clear_zone(1, cur_y, L_VIDEOTEX, 1);
w_update_zone(1, cur_y, L_VIDEOTEX,1);
}

#ifdef M_USE_PROTOS
void move_csi  (unsigned char *str)
#else
void	move_csi(str)
unsigned char	*str;
#endif
{
int	x,y;
int	i, j;
char	buf[9];
int	flag;

if (cur_y==0) return;

flag=0;
if (curseur) {
    curseur_remove();
    flag=1;
    }

for (i=0; str[i]!=';' && str[i]!='H';i++) buf[i]=str[i];
buf[i]='\0';
y=atoi(buf);
if (str[i++]==';') {
    for (j=0; str[i]!='H';j++,i++) buf[j]=str[i];
    buf[j]='\0';
    x=atoi(buf);
    }
else x=1;
if (x>L_VIDEOTEX) x=L_VIDEOTEX;
else if (x<1) x=1;
if (y>=H_VIDEOTEX) y=(H_VIDEOTEX-1); else
if (y<R_VIDEOTEX) y=R_VIDEOTEX;

cur_x=x; cur_y=y;
check_taille();

if (flag) curseur_set();
}

#ifdef M_USE_PROTOS
void vers_gauche  (int nbr)
#else
void	vers_gauche(nbr)
int	nbr;
#endif
{
vers_cur(cur_x-nbr, cur_y);
}

#ifdef M_USE_PROTOS
void mode_insert  (int value)
#else
void	mode_insert(value)
int	value;
#endif
{
insert_mode=value;
}

#ifdef M_USE_PROTOS
void vers_cur  (int x, int y)
#else
void	vers_cur(x,y)
int	x,y;
#endif
{
int	flag;

flag=0;
if (curseur) {
    curseur_remove();
    flag=1;
    }
if (cur_y==0 && y!=0) return;

if (x>L_VIDEOTEX) x=L_VIDEOTEX;
else if (x<1) x=1;
if (y>=H_VIDEOTEX) y=(H_VIDEOTEX-1); else
if (y<1) y=1;

cur_x=x; cur_y=y;

if (flag) curseur_set();
}

#ifdef M_USE_PROTOS
void h_scroll  (int x, int y, int l, int h, int xx, int flag)
#else
void	h_scroll(x, y, l, h, xx, flag)
int	x, y, l, h, xx, flag;
#endif
{
int i, j;
int dx, fx, fy, ll;
static	unsigned char	p_car[L_VIDEOTEX+2][H_VIDEOTEX][2];
static	t_attribut	p_attrib[L_VIDEOTEX+2][H_VIDEOTEX];
int	curs;

if (xx==x) return;
dx=xx-x;
fy=y+h;
ll=l;

for (j=y; j<(y+h); j++)
    for (i=x; i<(x+l); i++) {
	p_car[i][j][0]=plan_car[i][j][0];
	p_car[i][j][1]=plan_car[i][j][1];
	p_attrib[i][j]=plan_attrib[i][j];
	}
if (x<xx && (xx+l)>L_VIDEOTEX+1)
	l=L_VIDEOTEX-xx+1;

curs=0;
if (curseur) {
    curseur_remove();
    curs=1;
    }
fx=x+l;
for (j=y; j!=fy; j+=1)
    for(i=x; i!=fx; i+=1) {
	plan_car[i+dx][j][0]=p_car[i][j][0];
	plan_car[i+dx][j][1]=p_car[i][j][1];
	plan_attrib[i+dx][j]=p_attrib[i][j];
	}
w_scroll(x,y, xx, y, ll,h);

if (x<xx) {		/* scroll text vers la droite */
    if (flag) {
	clear_zone(x,y,xx-x,h);
	w_update_zone(x, y, xx-x, h);
	}

    if (l==0) {
	w_update_zone(x,y,ll,h);
	if (curs) curseur_set();
	return;
	}
    }
else {			/* scroll text vers la gauche */
    if (flag) {
	clear_zone(xx+l,y,x-xx,h);
	w_update_zone(xx+l,y,x-xx,h);
	}
    }
if (curs) curseur_set();
}

#ifdef M_USE_PROTOS
void v_scroll  (int x, int y, int l, int h, int yy, int flag)
#else
void	v_scroll(x, y, l, h, yy, flag)
int	x, y, l, h, yy, flag;
#endif
{
int i, j;
int fy, fx, dy;
static	unsigned char	p_car[L_VIDEOTEX+2][H_VIDEOTEX][2];
static	t_attribut	p_attrib[L_VIDEOTEX+2][H_VIDEOTEX];
int	curs;

if (yy==y) return;
fx=x+l;
fy=y+h;
dy=yy-y;
for (i=x; i<(x+l); i++)
    for (j=y; j<(y+h); j++) {
	p_car[i][j][0]=plan_car[i][j][0];
	p_car[i][j][1]=plan_car[i][j][1];
	p_attrib[i][j]=plan_attrib[i][j];
	}

curs=0;
if (curseur) {
    curseur_remove();
    curs=1;
    }
for(i=x; i!=fx; i+=1)
    for (j=y; j!=fy; j+=1) {
	plan_car[i][j+dy][0]=p_car[i][j][0];
	plan_car[i][j+dy][1]=p_car[i][j][1];
	plan_attrib[i][j+dy]=p_attrib[i][j];
	}
w_scroll(x,y, x, yy, l,h);

if (y<yy) {		/* scroll du text vers le bas */
    if (flag) {
	clear_zone(x,y,l,yy-y);
	w_update_zone(x,y,l,yy-y);
	}
    }
else {			/* scroll du text vers le haut */
    if (flag) {
	clear_zone(x,yy+h,l,y-yy);
	w_update_zone(x,yy+h,l,y-yy);
	}
    }
if (curs) curseur_set();
}

#ifdef M_USE_PROTOS
void clear_zone  (int x, int y, int l, int h)
#else
void	clear_zone(x,y,l,h)
int	x,y,l,h;
#endif
{
int	i,j;

for (i=x; i<(x+l); i++)
    for (j=y; j<(y+h); j++) {
	plan_car[i][j][0]=' ';	/* bloque graphique */
	plan_car[i][j][1]=' ';
	plan_attrib[i][j]=plan_attrib[0][j];
	plan_attrib[i][j].jeu=1;
	plan_attrib[i][j].caract=Noir;
	plan_attrib[i][j].mask=SET_COURANT1;
	}
}

#ifdef M_USE_PROTOS
void scroll  (int x, int y, int l, int h, int xx, int yy, int flag)
#else
void	scroll(x, y, l, h, xx, yy, flag)
int	x, y, l, h, xx, yy, flag;
#endif
{
int i, j;
int sx,sy, fx,fy, dx,dy, ll, hh;
static	unsigned char	p_car[L_VIDEOTEX+2][H_VIDEOTEX][2];
static	t_attribut	p_attrib[L_VIDEOTEX+2][H_VIDEOTEX];
int	curs;

if (x>L_VIDEOTEX)
	x=L_VIDEOTEX;
else if (x<1)
	x=1;
if (xx>L_VIDEOTEX)
	xx=L_VIDEOTEX;
else if (xx<1)
	xx=1;
if (y>=H_VIDEOTEX)
	y=H_VIDEOTEX-1;
else if (y<1)
	y=1;
if (yy>=H_VIDEOTEX)
	yy=H_VIDEOTEX-1;
else if (yy<1)
	yy=1;
if (x+l>L_VIDEOTEX+1)
	l=L_VIDEOTEX-x+1;
if (y+h>H_VIDEOTEX)
    h=H_VIDEOTEX-y;
if (x-xx==0 && y-yy==0) return;

if (xx==x) { v_scroll(x, y, l, h, yy, flag); return; }
else if (y==yy) { h_scroll(x,y,l,h,xx,flag); return; }

curs=0;
if (curseur) {
    curseur_remove();
    curs=1;
    }

for (i=x; i<(x+l); i++)
    for (j=y; j<(y+h); j++) {
	p_car[i][j][0]=plan_car[i][j][0];
	p_car[i][j][1]=plan_car[i][j][1];
	p_attrib[i][j]=plan_attrib[i][j];
	}
if (flag) {
	clear_zone(x,y,l,h);
	}

ll=l; hh=h;
if (xx+l>L_VIDEOTEX+1)
	l=L_VIDEOTEX-x+1;
if (yy+h>=H_VIDEOTEX)
	h=H_VIDEOTEX-yy-1;
if (l==0 || h==0) {
	w_update_zone(x,y,ll,hh);
	if (curs) curseur_set();
	return;
	}
fx=x+l;
fy=y+h;
dx=xx-x;
dy=yy-y;
for(i=x; i!=fx; i+=1)
    for (j=y; j!=fy; j+=1) {
	plan_car[i+dx][j+dy][0]=p_car[i][j][0];
	plan_car[i+dx][j+dy][1]=p_car[i][j][1];
	plan_attrib[i+dx][j+dy]=p_attrib[i][j];
	}
sx=x<xx?x:xx;
sy=y<yy?y:yy;
dx=(x<xx?xx:x)+ll-sx;
dy=(y<yy?yy:y)+hh-sy;
w_update_zone(sx, sy, dx, dy);
if (curs) curseur_set();
}

static
#ifdef M_USE_PROTOS
void change_flag (unsigned char *dst, unsigned char flag, unsigned char src)
#else
void change_flag (dst, flag, src)
unsigned char *dst;
unsigned char flag;
unsigned char src;
#endif
{
*dst &= ~flag;		/* reset flag */
*dst |= (flag & src);	/* set if neccesary */
}
