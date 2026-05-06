#ifndef X29_H
#define X29_H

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

#include <sys/types.h>


typedef struct s_x29_parameters {

	u_char	escape;		/* 1 */
#define	ESC_OFF	0
#define	ESC_ON	1

	u_char	echo;		/* 2 */
#define	ECHO_OFF 0
#define	ECHO_ON	1

	u_char	data_send;	/* 3 */
#define	FULL_PACKET	0
#define	CHAR_SEND	0x1
#define	CR_SEND		0x2
#define	ESC_BEL_ENQ_ACK	0x4
#define	DEL_CAN_DC2	0x8
#define	ETX_EOT		0x10
#define	HT_LF_VT_FF	0x20
#define	CTRL_SEND	0x40
#define	SPECIAL_SEND	0x80

	u_char	send_delay;	/* 4 : time in 50ms */
#define	SEND_DELAY(t)	(t?(t/50?1:t/50):0)	/* with t in ms */

	u_char	in_flow_ctrl;	/* 5 */
#define	FLOW_CTRL_OFF	0
#define	FLOW_CTRL_ON	1

	u_char	pad_signal_fwd;	/* 6 */
#define SIGNAL_FWD_OFF	0
#define	SIGNAL_FWD_ON	1
#define	SIGNAL_FWD_VDX	2

	u_char	break_action;	/* 7 */
#define	BREAK_NOTHING	0
#define	BREAK_INTER	0x1
#define	BREAK_RESET	0x2
#define	BREAK_BREAK	0x4
#define	BREAK_SEND_DATA	0x8

	u_char	data_suppress;	/* 8 */
#define	SUPPRESS_OFF	0
#define	SUPPRESS_ON	1

	u_char	cr_padding;	/* 9 */
	u_char	line_folding;	/* 10 */
	u_char	line_speed;	/* 11 */
#define	SPEED_300	2
#define	SPEED_2x1200	3
#define	SPEED_600	4
#define	SPEED_75	5
#define	SPEED_1200_75	11
#define	SPEED_2400	12
#define SPEED_4800	13
#define SPEED_9600	14
#define SPEED_19200	15
#define SPEED_48000	16
#define SPEED_56000	17
#define SPEED_64000	18

	u_char	out_flow_ctrl;	/* 12 */
#define OUT_FLOW_OFF	0
#define OUT_FLOW_ON	1

	u_char	cr_crlf;	/* 13 */
#define	CR_CR	0
#define	CR_IN_CRLF	0x1
#define	CR_OUT_CRLF	0x2
#define	CR_ECHO_CRLF	0x4

	u_char	lf_padding;	/* 14 */
	u_char	local_edit;	/* 15 */
#define	LOCAL_EDIT_OFF	0
#define	LOCAL_EDIT_ON	1

	u_char	dle_char;	/* 16 */
#define	DLE_CHAR_CORRECT	128 /* special VDX : 0x13,G */

	u_char	line_dle_char;	/* 17 */
	u_char	line_show_char;	/* 18 */
	u_char	edit_flag;	/* 19 */
#define EDIT_OFF	0
#define EDIT_ON		1

	u_char	echo_mask;	/* 20 */
#define ECHO_MSK_OFF	0
#define ECHO_MSK_ON	1
#define ECHO_MSK_1	32
#define ECHO_MSK_2	128	/* special VDX */

	u_char	parity;		/* 21 */
#define	PARITY_EVEN	0x3

	u_char	end_of_page;	/* 22 */
	} t_X29_parameters;

#define	X29_PROFILE_PAD_1	0
#define	X29_PROFILE_PAD_2	1
#define	X29_PROFILE_VDX		2

#define	TRANSCODE_TRANSP	0
#define	TRANSCODE_ISO22		1
#define	TRANSCODE_VDXT		2

#define	MAXX29BUF	128


typedef struct s_pavi_info {
	t_X29_parameters *profile_pad;
	int	profile_pad_nbr;
	int	transcodage;
	int	cmd_possib;
	} t_pavi_info;

#ifndef PAVI_L
extern	void	init_pavi M_DEC_PROTO((t_pavi_info *pavi_t, unsigned char *info, char header));
extern	unsigned char	*svc_pavi M_DEC_PROTO((char *info));
extern int	pavi M_DEC_PROTO((t_pavi_info *pavi_t, int in_fd, int (*inf)(int, char *, int), int (*outd)(unsigned char *, int, int), int (*outq)(char *, int, int), int (*echod)(char *, int), int padX3_));
extern	int	parse_qual M_DEC_PROTO((char *p, int cc));
#endif

#endif
