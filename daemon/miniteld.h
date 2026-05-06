#ifndef 	MINITELD_H
#define 	MINITELD_H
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


/* Maximum number of waiting client for communication */
#define QUEUE_SIZE	20

/***************** no more configuration need after ***************************/

#define TIME_TO_LEAVE	(2*60)	/* time before inform that comm. will die  */
				/* **** must be feet in unsigned char **** */

/*** only for tests ***/
#ifdef LOCAL_TESTS
#undef LOG_FILE_NAME
#undef AUTH_FILE_NAME
#undef DEVICE_FILE_NAME
#define LOG_FILE_NAME		"minitel.log"
#define AUTH_FILE_NAME		"minitel.auth"
#define DEVICE_FILE_NAME	"minitel.dev"
#endif

#define Ctrl(c) ((c<'a')?(c-'@'):(c-'a'-(char)1))

#ifdef toto
extern int	last_mask_pos;	/* pos in tbl */
extern int	last_mask[20];	/*	20 level of mask/release */
#define	SIG_BLCK(sig)	last_mask[++last_mask_pos]=sigblock(sigmask(sig))
#define SIG_BACK	if (last_mask_pos>=0) \
				sigsetmask(last_mask[last_mask_pos--])
#define SIG_RST		last_mask_pos=(-1)
#endif

extern int	last_mask_pos;	/* pos in tbl */
extern sigset_t	last_mask[20];	/*	20 level of mask/release */
extern sigset_t	tmp_msk;

#define	SIG_BLCK(sig)	do { sigemptyset(&tmp_msk); sigaddset(&tmp_msk, sig);\
			     sigprocmask(SIG_BLOCK, &tmp_msk,\
					 &last_mask[++last_mask_pos]);} while(0)
#define SIG_BACK	if (last_mask_pos>=0) \
				sigprocmask(SIG_SETMASK,\
					    &last_mask[last_mask_pos--], NULL)
#define SIG_RST		last_mask_pos=(-1)

extern FILE	*log_file;
extern char	*log_name;

#define LOGCLOSE	if (log_file!=stderr) fclose(log_file)
#define LOGOPEN(name)	if (!(log_file=fopen(name, "a+")))\
				log_file=stderr
#define LOGFLUSH	fflush(log_file)

#define	LOGINFO(msg)	do {\
			    if (!(log_file=fopen(log_name, "a+")))\
				log_file=stderr;\
			    fprintf msg;\
			    if (log_file!=stderr)\
				fclose(log_file);\
			    } while(0)

#undef LOGFLUSH
#define LOGFLUSH	while (0)
#undef LOGCLOSE
#define LOGCLOSE	while (0)
#undef LOGOPEN
#define LOGOPEN(name)	log_name=name

typedef struct	s_in_out {
    unsigned char	name;			/* see unique id in define.h */
    void	(*update_files) M_DEC_PROTO((void));
    int		(*check_auth) M_DEC_PROTO((int, struct in_addr *, char *, char *));
    int		(*open) M_DEC_PROTO((int));
    int		(*connecte) M_DEC_PROTO((int));
    int		(*close) M_DEC_PROTO((int, int));
    t_service	*(*lst_svc) M_DEC_PROTO((void));
    int		(*ask_service) M_DEC_PROTO((int, int));
    int		available;
    char	see_also[256];
} t_in_out;


typedef	struct s_client	{
    int		status;
    int		fd;
    int		pid;
    int		posit;
    char	name[8+1];		/* 8 + null */
    char	host[MAXHOSTNAMELEN+1];	/* MAXHOSTNAMELEN + null */
    struct in_addr	host_addr;
    unsigned char	pkt[12];
    unsigned long	alea;
    char	*choix;
    long	duree;
    int		padX3;
    char	ver_rel_subrel[3];
    t_in_out	*in_out;
	union 	u_info {
	char	foo;
#ifdef WithVXX
	t_vxx_client_info	vxx_info;
#endif
#ifdef WithX25
	t_x25_client_info	x25_info;
#endif
    } info;
} t_client;

extern	t_client	fils[QUEUE_SIZE];

extern char	*auth_file_name;
extern char	*device_file_name;
extern char	local_host[MAXHOSTNAMELEN+1];
extern struct in_addr	local_host_addr;

extern char	*next_txt M_DEC_PROTO((char **src));
#ifdef _ANSI_C_
extern void	errord M_DEC_PROTO((int, ...  ));
#else
extern void	errord M_DEC_PROTO(( /* ??? */ ));
#endif
extern int	tell_cl M_DEC_PROTO((int slot, char *buf, int len));
extern int	data_cl M_DEC_PROTO((int slot, char *buf, int len));
extern int	tell_fd M_DEC_PROTO((int fd, char *buf, int len));

extern int	debug_level;
extern	unsigned long	connect_time;

#ifdef WithVXX
#   define	VXX_NAME	0
    extern	t_in_out	*vxx_init M_DEC_PROTO((void));
#else
#   define	VXX_NAME	(-1)
#endif

#ifdef WithX25
#   define	X25_NAME	(VXX_NAME+1)
    extern	t_in_out	*x25_init M_DEC_PROTO((void));
#else
#   define X25_NAME	(VXX_NAME)
#endif

#define	NBR_NAME	(X25_NAME+1)

#define	OPEN_E_HS	(-2)
#define	OPEN_E_CONF	(-1)
#define	OPEN_INUSE	0
#define	OPEN_WAIT	1
#define	OPEN_FREE	2

#endif
