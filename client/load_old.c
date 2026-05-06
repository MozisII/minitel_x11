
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

#include "minitel.h"
#include "modem.h"
#include "version.h"
#include "win.h"
#include "mfcntl.h"

typedef enum e_o_couleurs {
	o_Noir=0,
	o_Rouge,
	o_Vert,
	o_Jaune,
	o_Bleu,
	o_Cyan,
	o_Magenta,
	o_Blanc,
	o_Transparent
	} t_o_couleurs;

typedef short t_o_taille;
#define o_Normale		(0)
#define	o_Double_hauteur	(1<<0)
#define	o_Double_largeur	(1<<1)
#define o_Double_taille	(o_Double_hauteur|o_Double_largeur)

typedef enum e_o_clignote {
	o_Fixe=0,
	o_Clignote,
	o_Inverse,
	o_I_reduite
	} t_o_clignote;

typedef	short	t_o_partie;
#define	o_PART_NORM	(0)
#define	o_PART_HAUT	(1<<0)
#define	o_PART_BAS	(1<<1)
#define	o_PART_DROITE	(1<<2)
#define	o_PART_GAUCHE	(1<<3)
#define o_PART_ORG	(1<<4)
#define o_PART_ALL	(o_PART_HAUT|o_PART_BAS|o_PART_DROITE|o_PART_GAUCHE)

#define	o_JEU_BIS_MSK	0x10
#define	o_JEU_MSK	0x0F

#define o_JEU(jeu)	(jeu & o_JEU_MSK)
#define o_IS_BIS(jeu)	(jeu & o_JEU_BIS_MSK)

typedef struct s_o_attribut {
	t_o_couleurs	fond, caract;
	t_o_taille	taille;
	t_o_clignote	clignote;
	unsigned char	masque, inversion, separe, marque, protect, souligne;
	t_o_partie	partie;		
	unsigned char	jeu;
	unsigned long	mask;
	} t_o_attribut;

#define o_SET_FOND	(unsigned long)(1<<0)	/* 0x0001 */
#define o_SET_CARACT	(unsigned long)(1<<1)	/* 0x0002 */
#define o_SET_TAILLE	(unsigned long)(1<<2)	/* 0x0004 */
#define o_SET_CLIGNOTE	(unsigned long)(1<<3)	/* 0x0008 */
#define o_SET_MASQUE	(unsigned long)(1<<4)	/* 0x0010 */
#define o_SET_INVERSION	(unsigned long)(1<<5)	/* 0x0020 */
#define o_SET_SEPARE	(unsigned long)(1<<6)	/* 0x0040 */
#define o_SET_MARQUE	(unsigned long)(1<<7)	/* 0x0080 */
#define o_SET_PROTECT	(unsigned long)(1<<8)	/* 0x0100 */
#define o_SET_SOULIGNE	(unsigned long)(1<<9)	/* 0x0200 */
#define o_SET_JEU	(unsigned long)(1<<10)	/* 0x0400 */
#define o_SET_COURANT	(o_SET_CARACT|o_SET_TAILLE|o_SET_CLIGNOTE|o_SET_INVERSION|o_SET_MARQUE|o_SET_PROTECT)				/* 0x01AE */
#define o_SET_COURANT1	(o_SET_CARACT|o_SET_CLIGNOTE|o_SET_FOND|o_SET_SEPARE|o_SET_SOULIGNE)
						/* 0x024B */
#define	o_SET_DELIMIT	(o_SET_FOND|o_SET_MASQUE|o_SET_SOULIGNE) /* 0x0211 */
#define	o_SET_DELIMIT_G	(o_SET_FOND)				/* 0x0001 */
#define o_SET_ALL		(unsigned long)(0xFFFFFFFF)
#define o_SET_NONE	(unsigned long)(0x0)


#ifdef M_USE_PROTOS
int load_old(char *head, int page, char  *pages_name)
#else
int load_old(head, page, pages_name)
char *head;
int page;
char	*pages_name;
#endif
{
t_o_attribut	attrib[L_VIDEOTEX+2][H_VIDEOTEX];
int	res;
int	i, j;
unsigned long	mask, src;

if (strncmp("@*%_1s", head, 6)) return (1);

res=read(page, plan_car, sizeof(plan_car));
if (res<0) {
  show_error('4', "erreur lors de la lecture du fichier `page' %s",
		  pages_name);
  return (-1);
  }
if (res!=sizeof(plan_car)) {
  show_info('4', "Le fichier `page' %s est endommage\n", pages_name);
  return (-1);
  }
      
res=read(page, attrib,sizeof(attrib));
if (res<0) {
  show_error('4', "erreur lors de la lecture du fichier `page' %s",
		  pages_name);
  return (-1);
  }
if (res!=sizeof(attrib)) {
  show_info('4', "Le fichier `page' %s est endommage\n", pages_name);
  return (-1);
  }
if (head[6] == 'd') {

  res=read(page, gbis_c, sizeof(gbis_c));
  if (res<0) {
    show_error('4', "erreur lors de la lecture du fichier `page' %s",
		    pages_name);
    return (-1);
    }
  if (res!=sizeof(gbis_c)) {
    show_info('4', "Le fichier `page' %s est endommage\n",
		    pages_name);
    return (-1);
    }
  }

/* convert attribut */
for (i=1; i<=L_VIDEOTEX; i++) {
    for (j=0; j<H_VIDEOTEX; j++) {
	plan_attrib[i][j].jeu=attrib[i][j].jeu;
	plan_attrib[i][j].fond=attrib[i][j].fond;
	plan_attrib[i][j].caract=attrib[i][j].caract;
	plan_attrib[i][j].taille=attrib[i][j].taille;
	plan_attrib[i][j].clignote=attrib[i][j].clignote;
	plan_attrib[i][j].partie=attrib[i][j].partie;
	src=attrib[i][j].mask;
	mask =  (src & o_SET_MASQUE)?SET_MASQUE:0
	      | (src & o_SET_INVERSION)?SET_MASQUE:0
	      | (src & o_SET_SEPARE)?SET_SEPARE:0
	      | (src & o_SET_MARQUE)?SET_MARQUE:0
	      | (src & o_SET_PROTECT)?SET_PROTECT:0
	      | (src & o_SET_SOULIGNE)?SET_SOULIGNE:0
	      | (src & o_SET_FOND)?SET_FOND:0
	      | (src & o_SET_CARACT)?SET_CARACT:0
	      | (src & o_SET_TAILLE)?SET_TAILLE:0
	      | (src & o_SET_CLIGNOTE)?SET_CLIGNOTE:0
	      | (src & o_SET_JEU)?SET_JEU:0;
	plan_attrib[i][j].mask=mask;
	plan_attrib[i][j].status = 0
		| attrib[i][j].masque?SET_MASQUE:0
		| attrib[i][j].inversion?SET_INVERSION:0
		| attrib[i][j].separe?SET_SEPARE:0
		| attrib[i][j].marque?SET_MARQUE:0
		| attrib[i][j].protect?SET_PROTECT:0
		| attrib[i][j].souligne?SET_SOULIGNE:0;
	}
    }

if (head[6] == 'd') {
  int	j, c;

  for (j=0; j<2; j++) for(c=0; c<94; c++)
      drcs_define(c+'!', j, &gbis_c[j][c][0], 1);
  }

return 0;
}

