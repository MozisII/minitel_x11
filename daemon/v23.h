#ifndef V23_H
#define V23_H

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

#define	LOCK_NAME		"/usr/spool/locks/LCK.."

/* use for dialing from remoteloaded numbers or syntaxe (1)45 23 54 54 forme */
/* DEFAULT VALUES */
#define EXTERN_NUMBER	""		/* if private commutator */
#define	REGIONAL_NUMBER	"1"		/* regional prefix */
					/* `-' if no prefix        */
#define INTER_REGION_NUMBER	"16W"	/* number to reach other region */
#define	INTERNATIONAL_NUMBER	"19W"	/* number for international comm */
#define PAUSE_CHAR		","	/* pause character for modem */
#define WAIT_TON_CHAR		"W"	/* Wait tonality char. for modem */
#define LONG_BREAK		"!"	/* Long break/coupure calibre/R/ ../..*/

/* end of config */

#define	PHONE_DIRECT	(-1)
#define	PHONE_LOCAL	(-2)
#define	BREAK_ON_LINE	(-3)
#define	DELAY_M		(-4)
#define	PAUSE_M		(-5)
#define SEPAR		(-6)
#define	WAIT_DSR_1	(-7)
#define	WAIT_DSR_0	(-8)
#define	WAIT_CTS_1	(-9)
#define	WAIT_CTS_0	(-10)
#define	SET_DTR		(-11)
#define	CLEAR_DTR	(-12)
#define	SET_RTS		(-13)
#define	CLEAR_RTS	(-14)
#define WAIT_ECHO	(-15)
#define NO_WAIT_ECHO	(-16)
#define END_LINE	(-17)

typedef struct s_vxx_client_info {
	char	number[NUMBER_LEN+1];
	FILE	*dev_file;
	int	modem_fd;
	char	*lock_file;
	} t_vxx_client_info;

#define	SERVICE_CODE_LEN	(1+30+1)
#define	SERVICE_CODE_DUMP	(1+12+1)

typedef struct	s_vxx_svc_lst {
	long	duree;				/* en secondes */
	long	device;
	char	number[NUMBER_LEN];	
		/* can contain 0-9 A F V X - * # , * ; ! */
	char	code[SERVICE_CODE_LEN];	/* [*#][^,]{1..30} NUL */
						/* or nothing for X25 adr */

	char	du_mp[SERVICE_CODE_DUMP];   /* donnees utilis. ou passwd NUL */
				           /* *x{1..16} NUL ou x{1..12} NUL */
	struct s_vxx_svc_lst	*next;
	} t_vxx_svc_lst;

#endif
