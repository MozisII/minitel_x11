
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

#include "unique_id.h"

/*** Installation values ***/
/* name of entry in /etc/services */
#define	MasterServiceName	"minitel"
#define	MasterServiceProt	"tcp"

/* default port if /etc/services entry not found */
#define	MasterPort		4147

/***************** no more configuration need after ***************************/
#ifdef	LOCAL_TESTS
/*** only for tests ***/
#undef MasterServiceName
#undef MasterPort
#define	MasterServiceName	"minitel2"
#define	MasterPort		24147
#endif
/*	name			value		nbr_octet_arg */
#define	M_HEADER	((unsigned char)'!'+0x80)	/* before evry order */
							/* double if no head */
/* daemon <-> client */
#define	M_FALSE		((unsigned char)'0'+128)	/* 0 */
#define	M_ERR		((unsigned char)'0'+128)	/* 0 */
#define	M_TRUE		((unsigned char)'1'+128)	/* 0 */
#define	M_OK		((unsigned char)'1'+128)	/* 0 */

#define M_ASK_VER	((unsigned char)'('+128)	/* 0 */
#define M_VER		((unsigned char)')'+128)	/* 3 (ver.rel.subrel) */

/* daemon -> client */
#define	M_FULL		((unsigned char)'2'+128)	/* 0 */
#define	M_POS		((unsigned char)'3'+128)	/* 4 */
#define	M_ALEA		((unsigned char)'4'+128)	/* 4 */
#define	M_BADKEY	((unsigned char)'5'+128)	/* 0 */
#define M_READY		((unsigned char)'6'+128)	/* 0 */
#define	M_CONNECT	((unsigned char)'7'+128)	/* 1: sur ... */
#define	M_HANG		((unsigned char)'8'+128)	/* 0 */
#define M_CONNECT_FAIL	((unsigned char)'9'+128)	/* 0 */
#define	M_REFUSED	((unsigned char)'a'+128)	/* 0 */
#define	M_ACCEPTED	((unsigned char)'b'+128)	/* 0 */
#define M_NO_USABLE	((unsigned char)'c'+128)	/* 0 */
#define M_WILL_END	((unsigned char)'d'+128)	/* 0 */
#define M_ASK_PASS	((unsigned char)'e'+128)	/* 0 */
#define M_REJ_PASS	((unsigned char)'f'+128)	/* 0 */
#define M_OK_PASS	((unsigned char)'g'+128)	/* 0 */
#define M_SRV_LST	((unsigned char)'h'+128)	/* Z */
#define M_ASK_PADX3	((unsigned char)'i'+128)	/* 0 */
#define M_NOT_SUPPL	((unsigned char)'j'+128)	/* 1: id */
#define M_TRY_ALSO	((unsigned char)'k'+128)	/* 2+n: id, n, char*n */
#define	M_HS		((unsigned char)'l'+128)	/* 1+n: n puis char*n */
#define	M_RECONNECT	((unsigned char)'m'+128)	/* 1+n: n puis char*n */
#define	M_BAD_NBR	((unsigned char)'n'+128)	/* 0 */
#define M_OUT_DATE	((unsigned char)'o'+128)	/* 0 */

/* client -> daemon */
#define	M_CANCEL	((unsigned char)'A'+128)	/* 0 */
#define	M_KEY		((unsigned char)'B'+128)	/* 4 */
#define	M_ID		((unsigned char)'C'+128)	/* 4 */
#define	M_DIAL		((unsigned char)'D'+128)	/* 1+m: m puis char*m */
#define	M_PASSWD	((unsigned char)'E'+128)	/* 1+m: m puis char*m */
#define	M_ASK_LST	((unsigned char)'F'+128)	/* 0 */
#define	M_ASK_SRV	((unsigned char)'G'+128)	/* 2 */
#define M_PADX3		((unsigned char)'H'+128)	/* 1 */
#define M_X25		((unsigned char)'I'+128)	/* 1+m: m puis char*m */
#define	M_QUIT		((unsigned char)'Q'+128)	/* 0 */

#define	M_NOP		((unsigned char)'*'+128)	/* 0 */


/* different stat of minitel client */
#define	S_FREE		0
#define S_USE		1
#define	S_AUTH		2
#define	S_IDENT		3
#define	S_DIAL		4
#define	S_CONNECT	5
#define	S_X25		6


/* lenght for services names */
#define	SERVICE_NOM_LEN		(64)

typedef struct	s_service_elm {
	char	nom[SERVICE_NOM_LEN];		/* blabla NUL */
	char	duree[4];			/* long2char en secondes */
	struct s_service_elm	*next;
	} t_service_elm;

typedef struct	s_service {	/* all pad 4 char */
	char	nom[48];
	char	host[68];		/* only for name */
	unsigned char	info[4];	/* [0]=dev_type, [1]=nbr_svc */
	unsigned char	key[4];
	t_service_elm	*first;
/* until this point there is S_SERVICE_SIZE bytes */
#define S_SERVICE_SIZE (38+68+4+4+sizeof(t_service_elm   *first))
	struct in_addr	host_addr;	/* to connect */
	char	unique_id[UNIQUE_ID_LEN];	/* a unique id per host */
	} t_service;

typedef struct	s_service_ask {	/* all pad 4 char */
	unsigned char	info[4];	/* [0]=dev_type, [1]=nbr_svc */
	unsigned char	key[4];
	} t_service_ask;

#define	NBRMAXSVC	20

