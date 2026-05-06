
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

#include "minitel.h"

unsigned char	plan_car[L_VIDEOTEX+2][H_VIDEOTEX][2];
t_attribut	plan_attrib[L_VIDEOTEX+2][H_VIDEOTEX];

char		server_host[65];

int	cur_x, cur_y;	/* position du curseur */
int	in_fd, out_fd;	/* file descriptor for modem */
int	always_fd;	/* always from pipe */
int	to_fd;		/* always to pipe */
int	null_fd;	/* null file descriptor for drop */
int	slave_fd;	/* slave side of pseudo term for teleinfo */

char	player_mode;	/* 'P': Play, 'R': Record, 'S': Stop */
int	stop_at_page;	/* True if stop at FF */
int	should_ff_at_play;	/* true if must do FF at play (stop at page )*/

unsigned char	multi_status;
int	masque_ecran;
int	total_file_length;
int	posit_in_file;
int	teleinfo_pid;


char	replay_speed;
int	smooth_in;

int	connect_on;
int	server_has_change;

int	may_have_jpeg_flag;
