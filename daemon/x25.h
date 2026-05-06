#ifndef X25_H
#define X25_H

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

#include "x29.h"

typedef struct s_x25_client_info {
	int	x25_fd;
	char	number[X121_LEN+1];
	char	info_compl[13+1];
	char	passwd[13+1];
	int	fast_select;
	t_pavi_info	pavi;
	} t_x25_client_info;


typedef struct	s_x25_svc_lst {
	long	duree;				/* en secondes */
	char	adr[X121_LEN+1];	/* [*#][0-9]{1..X121_LEN} NUL */
	char	name[SERVICE_NOM_LEN+1];	
	char	data[14+1];
	char	passwd[14+1];
	char	flags[5];
	struct s_x25_svc_lst	*next;
	} t_x25_svc_lst;

#endif

