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
#include <string.h>
#include "define.h"

void	errord M_DEC_PROTO(());

#ifndef PAVI_L
#define PAVI_L
#endif

#include "x29.h"


static t_X29_parameters	X29Parameter_pad_1[] =
	{ ESC_OFF, ECHO_ON, CR_SEND, 0, FLOW_CTRL_OFF, SIGNAL_FWD_ON,
	  BREAK_NOTHING, SUPPRESS_OFF, 0, 0, SPEED_1200_75, FLOW_CTRL_ON, CR_CR,
	  0, LOCAL_EDIT_ON, 8, 24, 18, 0, ECHO_MSK_1, PARITY_EVEN, 0};

static t_X29_parameters	X29Parameter_pad_2[] =
	{ ESC_OFF, ECHO_OFF, FULL_PACKET, SEND_DELAY(300), FLOW_CTRL_OFF,
	  SIGNAL_FWD_ON, BREAK_NOTHING, SUPPRESS_OFF, 0, 0, SPEED_1200_75,
	  FLOW_CTRL_OFF, CR_CR, 0, LOCAL_EDIT_OFF, 0, 0, 0, 0, ECHO_MSK_1,
	  PARITY_EVEN, 0};

static t_X29_parameters	X29Parameter_vdx[] =
	{ ESC_OFF, ECHO_ON, SPECIAL_SEND, 0, FLOW_CTRL_ON, SIGNAL_FWD_VDX,
	  BREAK_NOTHING, SUPPRESS_OFF, 0, 0, SPEED_1200_75, FLOW_CTRL_ON, CR_CR,
	  0, LOCAL_EDIT_ON, 128, 0, 0, 0, ECHO_MSK_2, PARITY_EVEN, 0};

static t_pavi_info	*pavip;
static int	padX3;
static char	buf_Tx[MAXX29BUF];
static int	to_send;
static char	buf_pos[MAXX29BUF];
static int	pos_pos;

static void	SetX29();
int	parse_qual();

static t_X29_parameters	*profile_type[] = {
		X29Parameter_pad_1,
		X29Parameter_pad_2,
		X29Parameter_vdx,
		};

t_X29_parameters	*profile;


#define	ECX29	{echo_pavi(yytext, yyleng);}
#define	TLX29	;
#define	ENX29	{add_to_buffer(yytext, yyleng, 0); flush_buffer(0);}
#define	DSX29	{add_to_buffer(yytext, yyleng, 1);}
#define EXPX29	{(output_data)(yytext, yyleng, 0);}
#define	TRENX29		{transcode(yytext, yyleng, 0); }
#define TREXPX29	{transcode(yytext, yyleng, 1);}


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

#ifdef YY_DECL
#undef YY_DECL
#define YY_DECL int yy_pavi YY_PROTO(( void ))
#endif

#define YY_USER_INIT	conf_from_profile();

#ifdef YY_INPUT
#undef YY_INPUT
#define YY_INPUT(buf,result,max_size) do {\
	if ( (result = (*input_fct)(fileno(yyin), (char *)buf, max_size ))<0) \
	    {YY_FATAL_ERROR( "input_fct() in flex scanner failed" ); break;}\
	else if (profile->data_send & (CHAR_SEND|FULL_PACKET))  \
	    { add_to_buffer(yytext, yyleng, 0); flush_buffer(0); \
	      echo_pavi(yytext, yyleng);}\
	else break; }while(1);
	    
		
#endif

static	int	(*input_fct)();
static	int	(*output_data)();
static	int	(*output_qual)();
static	int	(*echo_data)();

void		conf_from_profile();
void		flush_buffer();
void		add_to_buffer();
void		echo_pavi();
void		transcode();
%}


SOH	\001
ETX	\003
EOT	\004
ENQ	\005
ACK	\006
BEL	\007
BS	\010
HT	\011
LF	\012
VT	\013
FF	\014
CR	\015
S0	\016
S1	\017
DLE	\020
Con	\021
DC2	\022
Rep	\022
Sep	\023
Coff	\024
NACK	\025
SYN	\026
CAN	\030
SS2	\031
SUB	\032
ESC	\033
SS3	\035
RS	\036
US	\037
SPA	\040
DEL	\177
CSI	\033\[
Chf	[0-9]
Pn	[0-9]*
START	\151
STOP	\152
PRO1	\0339
PRO2	\033:
PRO3	\033;
RET1	\x6c
RET2	\x6d
ACRET	\x6e
OPPO	\x6f
OPPORE	\x6f\x31
DVB_ON	\x60
DVB_OFF	\x61
PCE_ON	\x69\x44
PCE_OFF	\x6a\x44
Correction	\023G


%s	PAD TEL

%%

<PAD>({CR})			{ if (profile->data_send & CR_SEND) ENX29
				else REJECT }
<PAD>({ESC}|{BEL}|{ENQ}|{ACK})	{ if (profile->data_send & ESC_BEL_ENQ_ACK) ENX29
				else REJECT }
<PAD>({DEL}|{CAN}|{DC2})	{ if (profile->data_send & DEL_CAN_DC2) ENX29
				else REJECT }
<PAD>({ETX}|{EOT})		{ if (profile->data_send & ETX_EOT) ENX29
				else REJECT }
<PAD>({HT}|{LF}|{VT}|{FF})	{ if (profile->data_send & DEL_CAN_DC2) ENX29
				else REJECT }
<PAD>[\000-\037]		{ if (profile->data_send & CTRL_SEND) ENX29
				else REJECT }
<PAD>({BS}|{CAN}|{DC2})	if (profile->local_edit==LOCAL_EDIT_ON) {
			    switch(*yytext) {
			    case 0x08:
				if (profile->dle_char) {
				    if (pos_pos>0) {
					to_send=buf_pos[--pos_pos];
					(echo_data)("\010 \010", 3);
					}
				    else REJECT
				    }
				else REJECT
				break;
			    case 0x12:
				if (profile->line_show_char) {
				    echo_pavi("\n\r",2);
				    echo_pavi(buf_Tx, to_send);
				    }
				else REJECT
				break;
			    case 0x18:
				if (profile->line_dle_char) {
				    to_send=0; pos_pos=0;
				    (echo_data)("\r\n", 2);
				    break;
				    }
				else REJECT
				break;
			    default:
				REJECT
				}
			    } else REJECT
<PAD>{PRO1}({DVB_ON}|{DVB_OFF}){CR}	|
<PAD>{PRO2}({PCE_ON}|{PCE_OFF}){CR}	;	/* filtre PCE */
<TEL>{PRO1}({DVB_ON}|{DVB_OFF}) 	|
<TEL>{PRO2}({PCE_ON}|{PCE_OFF})		;	/* filtre PCE */
	/*	
{PRO1}[\000-\177]		|
{PRO2}[\000-\177]{2}		|
{PRO3}[\000-\177]{3}		TLX29 EXPX29 must care of last char then change
						to next rules
	*/
{PRO2}f[\000-\177]		|
{PRO3}f[\000-\177]{2}		TLX29 EXPX29	/* Transparence */
<PAD>{PRO1}[0-\177]{CR}		|
<PAD>{PRO2}[0-\177]{2}{CR}	|
<PAD>{PRO3}[0-\177]{3}{CR}	TLX29 EXPX29	/* TL */
<TEL>{PRO1}[0-\177]		|
<TEL>{PRO2}[0-\177]{2}		|
<TEL>{PRO3}[0-\177]{3}		TLX29 EXPX29	/* same TL */
{PRO1}				|
{PRO2}				|
{PRO3}				DSX29 ECX29	/* parse args...*/
{US}[@-X][A-\177]		EXPX29
		/*{US}[\000-?Y-\177]		DSX29 ECX29 parse X */
		/*{US}[@-X][\000-?]		DSX29 ECX29parse Y*/
{US}[@-X]			DSX29 ECX29
<PAD>{SOH}[\002-\177]{0,14}{EOT}{CR}	|
<PAD>{SOH}[\002-\177]{15}{CR}		TLX29 EXPX29
<TEL>{SOH}[\002-\177]{0,14}{EOT}	|
<TEL>{SOH}[\002-\177]{15}		TLX29 EXPX29
{SS2}[\000-?P-\177]	|
{SS2}[@-O][\040-\177]	DSX29 ECX29
{Sep}{Con}		|
{Sep}{NACK}		TLX29	/* xon/xoff */
<TEL>{Correction}	{ if(pos_pos>0) {	/* always in edit_mode in TEL */
			    to_send=buf_pos[--pos_pos];
			    (echo_data)("\010 \010", 3);
			    }
			  else TRENX29
			}
<PAD>{Sep}[\040-@]		DSX29 ECX29
<PAD>{Sep}[A-H]			DSX29 ECX29
<TEL>{Sep}[\040-@]		TRENX29
<TEL>{Sep}[A-H]			TRENX29
{Sep}I				TLX29 return(1);	/* CnxFin */
<TEL>{Sep}[J-O]			TLX29	/* PCE & retournement */
<PAD>{Sep}[J-O]			TRENX29
<TEL>{Sep}P			TREXPX29
<PAD>{Sep}P			TRENX29
<TEL>{Sep}Q			TLX29 TREXPX29
<PAD>{Sep}Q			TRENX29
<TEL>{Sep}R			TREXPX29
<PAD>{Sep}R			TRENX29
<TEL>{Sep}S			TREXPX29
<PAD>{Sep}S			TRENX29
<TEL>{Sep}[TUV]			TREXPX29
<TEL>{Sep}W			TLX29 TREXPX29
<TEL>{Sep}[X-\135]		TREXPX29
<TEL>{Sep}^			TLX29 TREXPX29
<TEL>{Sep}_			TREXPX29
<PAD>{Sep}[T-_]			TRENX29
<TEL>{Sep}[`-o]			TRENX29
<TEL>{Sep}p			|
<TEL>{Sep}q			|
<TEL>{Sep}[r-u]			|
<TEL>{Sep}[w-\177]		TREXPX29
<PAD>{Sep}[`-o]			TRENX29
<PAD>{Sep}p			|
<PAD>{Sep}q			|
<PAD>{Sep}[r-u]			|
<PAD>{Sep}[w-\177]		TRENX29
<TEL>{Sep}v			TREXPX29	
<PAD>{Sep}v			TRENX29
    /* {Sep}[\000-\037]	DSX29  traiter le dernier caractere donc cf fin :*/
{CSI}[0-?]{0,19}[\000-\037\177]	DSX29 ECX29
{CSI}[0-?]{0,19}[\040-\121\123-\142\144-\155\157-\171\173-\176]	DSX29 ECX29
{CSI}[0-?]{0,19}[Rcnz]		EXPX29
{CSI}[0-?]{0,19}[\040-\057]{1,19}[\000-\037\060-\077\177]	DSX29 ECX29
{CSI}[0-?]{0,19}[\040-\057]{1,19}[@-\176]	DSX29 ECX29
{CSI}[0-?]{0,20}[\040-\057]{20}		|
{CSI}[0-?]{20}[\040-\057]{0,20}		|
{CSI}[\040-?]{40}			DSX29 ECX29	
{ESC}[\040-\057][0-38-\177]		ENX29
{ESC}[\040-\057][\062-\067]{CR}		ENX29
{ESC}[\040-\057]{1,20}[\000-\037\177]	DSX29 ECX29
{ESC}[\040-\057]{1,20}9{CR}		ENX29
{ESC}[\040-\057]{1,20}9[^\015]		ENX29
{ESC}[\040-\057]{2,20}[0-8:-\176]	ENX29
{ESC}[\040-\057]{21}\042		DSX29 ECX29
{ESC}O[p-y]				DSX29 ECX29
    /*{SOH}			TLX29*/
[\002\003]		DSX29
{EOT}			ENX29 EXPX29
{ENQ}			DSX29
[\007-\014]		DSX29 ECX29
<TEL>{CR}		ENX29
{CR}			DSX29 ECX29
{S0}			|
{S1}			DSX29
[\020-\022]		DSX29 ECX29
{Sep}			DSX29
[\024-\031]		DSX29 ECX29
{SUB}			TLX29
[\034-\037]		DSX29 ECX29
.			DSX29 ECX29

%%

static
#ifdef M_USE_PROTOS
void SetX29(unsigned char *p, int set, int read)
#else
void SetX29(p, set, read)
unsigned char	   *p;
int	     read, set;
#endif
{
unsigned char		*m;
/*                           0 0 0 0 0 0 0 0 0 1 1 1 1 1 1 1 1 1 1 1 2 2 */
/*                           1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 */
static char param_vdx[22] = {0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
static char param_pad[22] = {0,1,1,1,1,0,0,0,0,0,0,1,1,0,1,1,1,1,0,0,0,0};
static char read_only[22] = {0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,1,0};
int	err;

flush_buffer();
m=p;
if (set) {
    while (*p) {
	if (read_only[(*p)-1]) {
	    errord(4, "Read only X29 paramete %d\n", *p);
	    *p |=0x80; p[1] = 0x04; p+=2;
	    continue;
	    }
	err=0;
	switch(pavip->profile_pad_nbr) {
	case X29_PROFILE_VDX:
	    if (param_vdx[(*p)-1]) break;
	    errord(4, "Cant change parameter %d in X29_PROFILE_VDX\n", *p);
	    err=0x03;
	    break;
	case X29_PROFILE_PAD_1:
	case X29_PROFILE_PAD_2:
	    if (param_pad[(*p)-1]) break;
	    errord(4, "Cant change parameter %d in X29_PROFILE_PAD\n", *p);
	    err=0x03;
	    break;
	default:
	    break;
	    }
	if (err) {
	    *p |=0x80; p[1]=err; p+=2;
	    continue;
	    }
	err=0;
	switch (*p++) {
	case 1:
	    errord(4 ,"Set X29 Esc %d\n", *p);
	    if (*p) profile->escape=ESC_ON;
	    else profile->escape=ESC_OFF;
	    break;
	case 2:
	    errord(4 ,"Set X29 Echo %d\n", *p);
	    if (*p>ECHO_ON) {err=0x02; break; }
	    if (*p) profile->echo=ECHO_ON;
	    else profile->echo=ECHO_OFF;
	    break;
	case 3:
	    errord(4 ,"Set X29 DATA SEND 0x%x\n", *p);
	    profile->data_send= *p;
	    break;
	case 4:
	    errord(4 ,"Set X29 SEND DELAY %d ms\n", (*p*50));
	    profile->send_delay= *p;
	    break;
	case 5:
	    errord(4 ,"Set X29 IN FLOW CTRL 0x%x\n", *p);
	    if (*p>FLOW_CTRL_ON) {err=0x02; break; }
	    profile->in_flow_ctrl= *p;
	    break;
	case 6:
	    errord(4 ,"Set X29 PAD SIGNAl FWD 0x%x\n", *p);
	    if (*p>SIGNAL_FWD_VDX) {err=0x02; break; }
	    profile->pad_signal_fwd= *p;
	    break;
	case 7:
	    errord(4 ,"Set X29 BREAK ACTION 0x%x\n", *p);
	    if (*p>0x0f) {err=0x02; break; }
	    profile->break_action= *p;
	    break;
	case 8:
	    errord(4 ,"Set X29 DATA SUPPRESS 0x%x\n", *p);
	    if (*p>SUPPRESS_ON) {err=0x02; break; }
	    profile->data_suppress= *p;
	    break;
	case 9:
	    errord(4 ,"Set X29 CR PADDING 0x%x\n", *p);
	    profile->cr_padding= *p;
	    break;
	case 10:
	    errord(4 ,"Set X29 LINE FOLDING 0x%x\n", *p);
	    profile->line_folding= *p;
	    break;
	case 11:
	    errord(4 ,"Set X29 LINE SPEED IGNORED 0x%x\n", *p);
	    break;
	case 12:
	    errord(4 ,"Set X29 OUT FLOW CTRL 0x%x\n", *p);
	    if (*p>OUT_FLOW_ON) {err=0x02; break; }
	    profile->out_flow_ctrl= *p;
	    break;
	case 13:
	    errord(4 ,"Set X29 CR -> CRLF 0x%x\n", *p);
	    if (*p>0x07) {err=0x02; break; }
	    profile->cr_crlf= *p;
	    break;
	case 14:
	    errord(4 ,"Set X29 LF PADDING 0x%x\n", *p);
	    profile->lf_padding= *p;
	    break;
	case 15:
	    errord(4 ,"Set X29 LOCAL EDIT 0x%x\n", *p);
	    if (*p>LOCAL_EDIT_ON) {err=0x02; break; }
	    profile->local_edit= *p;
	    break;
	case 16:
	    errord(4 ,"Set X29 DLE CHAR 0x%x\n", *p);
	    if (*p!=0x08) {err=0x02; break; }
	    profile->dle_char= *p;
	    break;
	case 17:
	    errord(4 ,"Set X29 LINE DLE CHAR 0x%x\n", *p);
	    if (*p!=0x18) {err=0x02; break; }
	    profile->line_dle_char= *p;
	    break;
	case 18:
	    errord(4 ,"Set X29 LINE SHOW CHAR 0x%x\n", *p);
	    if (*p!=0x12) {err=0x02; break; }
	    profile->line_show_char= *p;
	    break;
	case 19:
	    errord(4 ,"Set X29 EDIT FLAG 0x%x\n", *p);
	    if (*p>EDIT_ON) {err=0x02; break; }
	    profile->edit_flag= *p;
	    break;
	case 20:
	    errord(4 ,"Set X29 MASK ECHO 0x%x\n", *p);
	    if (*p & ~(0x1|0x20|0x80)) {err=0x02; break; }
	    profile->echo_mask= *p;
	    break;
	case 21:
	    errord(4 ,"Set X29 PARITY IGNORED 0x%x\n", *p);
	    break;
	case 22:
	    errord(4 ,"Set X29 END OF PAGE 0x%x\n", *p);
	    profile->end_of_page= *p;
	    break;
	default:
	    errord(4,"Error %d\n", *p);
	    err=1;
	    break;
	    }
	if (err) { p[-1]|=0x80; *p=err; }
	p++;
	}
    }
if (read) {
    unsigned char tmp[22*2+2];
    int	cc=0, i;

    tmp[cc++]=0;
    if (*m) {
	while (*m) {
	    tmp[cc++]= *m;
	    if (*m & 0x80)
		tmp[cc++]= m[1];
	    else 
		tmp[cc++]=((unsigned char *)(&profile->escape))[(*m)-1];
	    m+=2;
	    }
	}
    else {
	for (i=1; i<=22; i++) {
	    tmp[cc++]=i;
	    tmp[cc++]=((unsigned char *)(&profile->escape))[i];
	    }
	}	
    (void)(output_qual)(tmp, cc, 0);
    }
}



#ifdef M_USE_PROTOS
int	parse_qual( char *p, int cc)
#else
int	parse_qual( p, cc)
char	*p;
int	cc;
#endif
{
unsigned buf[16];
int	len=0;


switch (*p) {
case 0:
    errord(4,"Parameter indication\n");
    *buf=0x05; buf[1]=0x4; len=2;
    break;
case 1:
    errord(4,"Invitation to clear\n");
    return(0);
case 2:
    errord(4,"Set parameters\n");
    if (p[1]>22) {
	*buf=0x05; buf[1]=0x2; len=2;
	}
    else
	SetX29(++p, 1, 0);
    break;
case 3:
    errord(4,"Indication of break\n");
    break;
case 4:
    errord(4,"Read parameters\n");
    if (p[1]>22) {
	*buf=0x05; buf[1]=0x2; len=2;
	}
    else
	SetX29(++p, 0, 1);
    break;
case 5:
    errord(4,"Error\n");
    *buf=0x05; buf[1]=0x1; len=2;
    break;
case 6:
    errord(4,"Set and Read parameters\n");
    if (p[1]>22) {
	*buf=0x05; buf[1]=0x2; len=2;
	}
    else
	SetX29(++p, 1, 1);
    break;
default:
    errord(4,"Error in x29 command\n");
    *buf=0x05; buf[1]=0x1; len=2;
    break;
    }

if (len)
    (void)(output_qual)(buf, len, 0);
return(1);
}

#ifdef M_USE_PROTOS
void	init_pavi(t_pavi_info *pavi_t, unsigned char *info, char header)
#else
void	init_pavi(pavi_t, info, header)
t_pavi_info	*pavi_t;
unsigned char	*info;
char		header;
#endif
{
pavi_t->profile_pad_nbr= *info;
pavi_t->transcodage=info[1];
pavi_t->cmd_possib=info[3];

if (header=='#') {
    pavi_t->profile_pad_nbr=X29_PROFILE_PAD_2;
    pavi_t->transcodage=TRANSCODE_TRANSP;
    pavi_t->cmd_possib=0;
    }
else if (header=='*') {
    pavi_t->transcodage=TRANSCODE_TRANSP;
    }
pavi_t->profile_pad=profile_type[pavi_t->profile_pad_nbr];

errord(4, "Profile %d, transcode %d, cmd possibilite %d\n",
	  (int)pavi_t->profile_pad_nbr, (int)pavi_t->transcodage,
	  (int)pavi_t->cmd_possib);

}

#ifdef M_USE_PROTOS
unsigned char	*svc_pavi(char *info)
#else
unsigned char	*svc_pavi(info)
char	*info;
#endif
{
static	unsigned char	res[4];

*res=(*info=='1'?X29_PROFILE_PAD_1:
                 (*info=='2'?X29_PROFILE_PAD_2:
			     (*info=='V'?X29_PROFILE_VDX:X29_PROFILE_PAD_2)));
res[1]=(info[1]=='T'?TRANSCODE_TRANSP:
                 (info[1]=='I'?TRANSCODE_ISO22:
			     (info[1]=='V'?TRANSCODE_VDXT:TRANSCODE_TRANSP)));
res[3]=info[3]-'0';
errord(4, "%3.3s -> %d,%d,%d\n", info, (int)*res, (int)res[1], (int)res[3]); 
return(res);
}

#ifdef M_USE_PROTOS
int	pavi(t_pavi_info *pavi_t, int in_fd, int (*inf)(int, char *, int), int (*outd)(unsigned char *, int, int), int (*outq)(char *, int, int), int (*echod)(char *, int), int padX3_)
#else
int	pavi(pavi_t, in_fd, inf, outd, outq, echod, padX3_)
t_pavi_info	*pavi_t;
int	in_fd;
int	(*inf)();
int	(*outd)(), (*outq)();
int	(*echod)();
int	padX3_;
#endif
{
if (!(yyin=fdopen(in_fd, "r")))
	return(-1);

pavip=pavi_t;
profile=pavip->profile_pad;
input_fct=inf;
output_data=outd;
output_qual=outq;
echo_data=echod;
to_send=0;
pos_pos=0;
padX3=padX3_;

(void)yy_pavi();

return(1);
}


#ifdef M_USE_PROTOS
void		add_to_buffer(char *buf, int len, int flag)
#else
void		add_to_buffer(buf, len, flag)
char	*buf;
int	len, flag;
#endif
{
int	howmany_free;
int	to_copy;

{int i;errord(5,"Add 0x%x",buf[0]);for (i=1;i<len;i++) errord(5,",0x%x",buf[i]); errord(5,"\n");}
buf_pos[pos_pos++]=to_send;

while (len>0) {
    howmany_free=MAXX29BUF-to_send;
    to_copy=(howmany_free>len)?len:howmany_free;
    bcopy(buf, &buf_Tx[to_send], to_copy);

    to_send+=to_copy;
    len-=to_copy;
    if (to_send==MAXX29BUF && (len || flag)) {
	output_data(buf_Tx, to_send, 1);
	to_send=0;
	pos_pos=0;
	}
    }
if (profile->send_delay>0)
    flush_buffer();
}


#ifdef M_USE_PROTOS
void	flush_buffer(void)
#else
void	flush_buffer()
#endif
{
{errord(5,"Flush\n");}
if (to_send) {
    output_data(buf_Tx, to_send, 0);
    to_send=0;
    }
pos_pos=0;
}


#ifdef M_USE_PROTOS
void	conf_from_profile(void)
#else
void	conf_from_profile()
#endif
{
switch(pavip->profile_pad_nbr) {
case X29_PROFILE_PAD_1:
case X29_PROFILE_PAD_2:
	BEGIN(PAD);
	break;
case X29_PROFILE_VDX:
	BEGIN(TEL);
	break;
default:
	BEGIN(PAD);
	break;
    }
}


#ifdef M_USE_PROTOS
void	echo_pavi(char *buf, int len)
#else
void	echo_pavi(buf, len)
char	*buf;
int	len;
#endif
{
{int i;errord(5,"Echo %s:0x%x",profile->echo==ECHO_ON?"On":"Off",buf[0]);for (i=1;i<len;i++) errord(5,",0x%x",buf[i]); errord(5,"\n");}
if (profile->echo==ECHO_ON) {
    int i, j;
    char	buf_echo[MAXX29BUF];
    for (j=i=0; i<len; i++) {
	if (profile->echo_mask & ECHO_MSK_1)
	switch(buf[i]) {
	case 0x01:	/* SOH */
	case 0x02:	/* STX */
	case 0x03:	/* ETX */
	case 0x04:	/* EOT */
	case 0x06:	/* ACK */
	case 0x15:	/* NAK */
	case 0x17:	/* ETB */
	    continue;
	default:
	    break;
	    }
	else if (profile->echo_mask & ECHO_MSK_2)
	switch(buf[i]) {
	case 0x13:	/* Sep */
	    i++;
	    continue;
	default:
	    break;
	    }
	buf_echo[j++]=buf[i];
	}
    (echo_data)(buf_echo, j);
    }
}
	
#ifdef M_USE_PROTOS
void		transcode(char *buf, int len, int flag)
#else
void		transcode(buf, len, flag)
char	*buf;
int	len, flag;
#endif
{
unsigned char	tmp[5];
if (pavip->transcodage==TRANSCODE_TRANSP || len<2 || *buf!='\023') {
    if (flag) output_data(buf, len, 0);
    else {
	add_to_buffer(buf, len, 0);
	flush_buffer();
	}
    return;
    }
if (pavip->transcodage==TRANSCODE_ISO22) {
    static char Esc[5]="\033  \r";

    if ((buf[1] & 0x0f)==0x5)
	Esc[1]=0x2F;
    else
	Esc[1]=0x20 + (buf[1] & 0x0f);
    Esc[2]=0x30 + ((buf[1]>>4) & 0x0f);
    if (flag) output_data(Esc, 4, 0);
    else {
	add_to_buffer(Esc, 4, 0);
	flush_buffer();
	}
    return;
    }

*tmp=buf[1];
tmp[1]='\r';
if (flag) output_data(tmp, 2, 0);
else {
    add_to_buffer(tmp, 2, 0);
    flush_buffer();
    }
return;
}

