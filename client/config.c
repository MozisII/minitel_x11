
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
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>

#include "minitel.h"
#include "mfcntl.h"

extern int get_file_perm();

typedef	struct	s_config {
	char	*nom;
	char	*formatrd;
	void	*adrrd;
	char	*formatwr;
	void	**adrwr;
	} t_config;

unsigned char   idrom[4];
unsigned char   idram2[21];
unsigned char   idram1[21];
unsigned char   *iidrom=idrom;
unsigned char   *iidram2=idram2;
unsigned char   *iidram1=idram1;
int		cla_etend;
int		cla_c0;
char		user_level;
char		*iuser_level=&user_level;
char		*ireplay_speed=&replay_speed;
unsigned char   init_string[256];
unsigned char   *iinit_string=init_string;
char		server_name[256];
char   		*iserver_name=server_name;
int	majmin, masque_e, roll, padx3;
int		view_annexe;
int		log_popup;

static t_config		config[] = {
	{"init_string",	",%255[^\n]",	(void *)init_string,
			",%s",	(void **)&iinit_string},
	{"idrom",	",%3s",		(void *)idrom,
			",%s",	(void **)&iidrom},
	{"idram1",	",%20[^\n]",	(void *)idram1,
			",%s",	(void **)&iidram1},
	{"idram2",	",%20[^\n]",	(void *)idram2,
			",%s",	(void **)&iidram2},
	{"server_name",	",%256[^\n]",	(void *)server_name,
			",%s",	(void **)&iserver_name},
	{"user_level",	"%c",		(void *)&user_level,
			"%1s",	(void **)&iuser_level},
	{"replay_speed","%c",		(void *)&replay_speed,
			"%1s",	(void **)&ireplay_speed},
	{"smooth",	"%d", 		(void *)&smooth_in,
			"%d", 	(void **)&smooth_in},
	{"clavier_etendu","%d", 	(void *)&cla_etend,
			"%d", 	(void **)&cla_etend},
	{"clavier_c0",	"%d", 		(void *)&cla_c0,
			"%d", 	(void **)&cla_c0},
	{"minuscule",	"%d", 		(void *)&majmin,
			"%d", 	(void **)&majmin},
	{"masque",	"%d", 		(void *)&masque_e,
			"%d", 	(void **)&masque_e},
	{"mode_rouleau","%d", 		(void *)&roll,
			"%d", 	(void **)&roll},
	{"padX3",	"%d",	 	(void *)&padx3,
			"%d", 	(void **)&padx3},
	{"fast_scroll",	"%d", 		(void *)&fast_scroll,
			"%d", 	(void **)&fast_scroll},
	{"annexe",	"%d", 		(void *)&view_annexe,
			"%d", 	(void **)&view_annexe},
	{"log_popup",	"%d", 		(void *)&log_popup,
			"%d", 	(void **)&log_popup},
	};

#define	CONFIG_FILE_NAME	".minitelrc"

char	config_file_name[128];

#ifdef M_USE_PROTOS
void set_values  (void)
#else
void	set_values()
#endif
{
if (cla_etend) clavier_status|=CLA_ETEN;
else clavier_status&=~CLA_ETEN;
if (cla_c0) clavier_status|=CLA_C0;
else clavier_status&=~CLA_C0;
if (majmin) multi_status |= MAJMIN;
else multi_status &= ~MAJMIN;
masque_ecran= masque_e;
if (roll) multi_status |= ROLL;
else multi_status &= ~ROLL;
if (padx3) acquittement |= PADX3_MSK;
else acquittement &= ~PADX3_MSK;

free_servers(SVRALL);
add_servers(SVRALL, server_name);

}

#ifdef M_USE_PROTOS
void init_config  (void)
#else
void	init_config()
#endif
{
char	*pt;
static unsigned char	idrom_[]="Cv9";
static unsigned char	idram1_[21]="";
static unsigned char	idram2_[21]="";
static unsigned char	init_string_[256]="";

*config_file_name='\0';
if ((pt=getenv("HOME")))
    strcpy(config_file_name, pt);
strcat(config_file_name, "/");
strcat(config_file_name, CONFIG_FILE_NAME);

strcpy(idrom, idrom_);
strcpy(idram1, idram1_);
strcpy(idram2, idram2_);
cla_etend=0;
cla_c0=0;
padx3=0;
majmin=0;
masque_e=1;
roll=0;
view_annexe=1;
log_popup=0;
user_level='0';
replay_speed='7';
smooth_in=1;

strcpy(init_string, init_string_);

set_values();

w_update_control(UPD_CTL_ALL);

}

#ifdef M_USE_PROTOS
int save_config  (void)
#else
int	save_config()
#endif
{
FILE	*cf;
int	i;
struct stat	buf_stat;
static char	format[128];
static char	old[128];

strcpy(old, config_file_name);
strcat(old,".bak");

(void)unlink(old);

if (lstat(config_file_name, &buf_stat)>=0) {	/* fichier existant */
    if ( !(get_file_perm(config_file_name) & 2)) {
       show_info('8', "%s est protege en ecriture", config_file_name);
       return(-1);
       }
    if (link(config_file_name, old)<0) {
	perror("Create bak of config");
	return(-1);
	}
    if (unlink(config_file_name)<0) {
	perror("Remove orginal of bak config");
	return(-1);
	}
    }
else {
    if (errno!=ENOENT) {	/* erreur autre que fichier inexistant */
	show_error('6', "Erreur de test du fichier %s", config_file_name);
	return(-1);
	}
    }	    /* OK on peut continuer */

if ((cf=fopen(config_file_name,"w"))==NULL) {
    fprintf(stderr, "Erreur d'ouverture du fichier de config %s\n",
		    config_file_name);
    return(-1);
    }

if (user_level==0) user_level='0';
if ((clavier_status & CLA_ETEN)) cla_etend=1;
else cla_etend=0;
if ((clavier_status & CLA_C0)) cla_c0=1;
else cla_c0=0;
if (multi_status &MAJMIN) majmin=1;
else majmin=0;
masque_e= masque_ecran;
if (multi_status & ROLL) roll=1;
else roll=0;
if (acquittement & PADX3_MSK) padx3=1;
else padx3=0;

for (i=0; i<(sizeof(config)/sizeof(t_config)); i++) {
    sprintf(format, "%%s\t%s\n", config[i].formatwr);
    if (fprintf(cf, format, config[i].nom, *config[i].adrwr)==EOF) {
	fprintf(stderr, "Erreur a l'ecriture de %s a la postion %i\n",
			config[i].nom, i);
	fclose(cf);
	return(-1);
	}
    }
fclose(cf);

w_update_control(UPD_CTL_ALL);

return(1);
}

#ifdef M_USE_PROTOS
int load_config  (void)
#else
int	load_config()
#endif
{
FILE	*cf;
static char	line[128];
int	i;
static char	format[128];
int	flag;
int	lineno;


if ((cf=fopen(config_file_name,"r"))==NULL) {
	/*
    fprintf(stderr, "Erreur d'ouverture du fichier de config %s\n",
		    config_file_name);
	*/
    set_values();
    w_update_control(UPD_CTL_ALL);
    return(-2);
    }
lineno=0;
while (fgets(line, 128, cf)!=NULL) {
    lineno++;
    if (*line=='#') continue;
    if (*line=='\n') continue;

    flag=0;
    for (i=0; i<(sizeof(config)/sizeof(t_config)); i++) {
	sprintf(format, "%s\t%s", config[i].nom, config[i].formatrd);
	if (sscanf(line, format, config[i].adrrd)==1) {
	    flag=1;
	    break;
	    }
	else {	/* if argument is an empty string ? (arg begin with comat)*/
	    static char	name[64];

	    if (sscanf(line,"%s",name)!=1) break;
	    if (!strcmp(name, config[i].nom) && (*config[i].formatrd==',')) {
		*((char *)config[i].adrrd)='\0';
		flag=1;
		break;
		}
	    }

	}
    if (!flag) {
	fprintf(stderr, "Champs inconnue a line %d de %s : %s\nskeep it\n",
			lineno, config_file_name, line);
	}
    continue;
    }
fclose(cf);

set_values();
w_update_control(UPD_CTL_ALL);

return(1);
}
