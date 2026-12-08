/*
	FTP.C - Protocolo FTP do UFTP: canal de controle e LIST (etapa 5)

	- Conexao: DNS -> TCP porta do servidor -> 220 -> USER/PASS ->
	  TYPE I -> PWD. Login anonimo: USER anonymous, PASS uftp@msx.
	- Respostas de varias linhas ("230-..." ate "230 ...") sao lidas
	  inteiras; a ultima linha fica em fln e o texto em ftmsg().
	- Dados so em PASV, sempre no IP do canal de controle (funciona
	  com servidores atras de NAT que anunciam IP interno).
	- Fim da listagem: a conexao de dados sai de ESTABLISHED e nao ha
	  mais bytes, ou a conexao deixa de existir.
	- O dialogo do canal de controle vai para UFTP.LOG (pasta do
	  UFTP.COM) ao desconectar ou quando a conexao falha; a senha
	  aparece em texto puro (decisao do usuario, 16/10/2026).
	- Mensagem de boas-vindas: as linhas das respostas 220 (banner) e
	  230 (login) ficam na VRAM livre (2200h, uma linha a cada 77 bytes)
	  sem o codigo; ftwln()/ftwget() as entregam com uma linha em branco
	  entre as duas partes. Na VRAM para nao gastar heap (as listas dos
	  paineis precisam dele).
*/
#include <type.h>
#include <string.h>
#include "myprt.h"
#include <stdlib.h>
#include <malloc.h>
#include "local.h"
#include "net.h"
#include "cfg.h"
#include "ftp.h"
#include "ftpls.h"

#define LOGL	2048		/* log: fim do segmento de transferencia */
#define LOGB	0x3800		/* inicio do log no segmento             */
#define XFL	0x2000		/* transferencia: 0000h-1FFFh (8 KB);    */
				/* 2000h-35EAh: lista local (LOCAL.C)    */
#define RTMO	60		/* segundos sem dados = timeout */

static	int	fcc = 0;		/* conexao de controle (0 = nenhuma) */
static	int	fonl = FALSE;
static	char	fhst[HOSTL + 1] = "";
static	unsigned fprt;
static	char	fip[4];
static	char	fpth[130] = "/";
/* Buffers no heap (versao 1.0: tirados da imagem do .COM, que o L80
   monta inteira na memoria), reservados na primeira conexao */
#define BUFT	1296
static	char	*fbuf = NULL;		/* bytes recebidos no controle (256) */
static	int	fpos = 0, flen = 0;
static	char	*fln;			/* linha atual da resposta (256)     */
static	char	fmsgb[72] = "";	/* static sem valor inicial NAO e zerado no MSX-C */
static	char	*fcm;			/* linha enviada (fcmd) (168)        */
static	char	*fcb;			/* comando montado antes (160)       */
static	char	*fch;			/* bytes do canal de dados (256)     */
static	char	*dln;			/* linha do LIST (200)               */
static	int	ftmov = 0;		/* timeout (minutos) */
static	unsigned fmark = 0;		/* ultima atividade (ntnow) */
static	unsigned fnoop = 0;		/* ultimo keep-alive        */
#define KEEPS	60			/* segundos entre os NOOP   */
static	int	flogn = 0;		/* log: bytes em LOGB do segmento */
static	int	fbusy = FALSE;		/* transferencia em andamento     */

extern	int	xfseg;			/* UFTP.C: segmento de transferencia */
int	mprdf(), mpwrf(), mperr();	/* MAPPER.MAC */
VOID	mpofs();
VOID	mpwr(), mprd();
char	*mpbuf();
VOID	mnxfer();			/* MENU.C: progresso */

#define VWEL	((unsigned)0x2200)	/* boas-vindas na VRAM (ate 31F0h)    */
#define WELN	53		/* linhas no maximo                   */
#define WELC	76		/* colunas por linha                  */
#define WELS	(WELC + 1)	/* bytes por linha na VRAM            */

VOID	vrput();		/* UI.C: RAM <-> VRAM (sem incluir    */
VOID	vrget();		/* o UI.H inteiro aqui)               */
VOID	strcn();			/* UI.C: strncat que sempre fecha com NUL */

static	char	fwt[WELS];		/* linha montada / lida           */
static	int	fwk = 0;		/* linhas guardadas               */
static	int	fwb = 0;		/* linhas do banner (220)         */
static	int	fwg = 0;		/* linhas do login (230)          */
static	int	fwsep = -1;		/* linha em branco antes do login */
static	int	fwon = FALSE;		/* guardando (so durante ftconn)  */
static	unsigned fchk = 0;		/* ultima verificacao (ftlost)   */

/* ---------- boas-vindas ---------- */

/* Guarda uma linha da resposta, sem o codigo ("220-", "230 ") */
static	VOID	wadd(s)
char	*s;
{
	int	i;
	char	c;

	if (!fwon || fwk >= WELN)
		return;
	if (s[0] >= '1' && s[0] <= '5' && s[1] >= '0' && s[1] <= '9'
	    && s[2] >= '0' && s[2] <= '9'
	    && (s[3] == '-' || s[3] == ' ' || s[3] == '\0'))
		s += s[3] ? 4 : 3;
	for (i = 0; s[i] && i < WELC; i++) {
		c = s[i];
		if (c < ' ' || c > '~')		/* nao vira moldura na tela */
			c = '?';
		fwt[i] = c;
	}
	fwt[i] = '\0';
	vrput(VWEL + (unsigned)fwk * WELS, fwt, i + 1);
	fwk++;
}

/* Fim de uma resposta: fica so com as linhas de 220 e 230 */
static	VOID	wfim(c, rk)
int	c, rk;
{
	if (!fwon)
		return;
	if (c == 220)
		fwb += fwk - rk;
	else if (c == 230) {
		if (fwsep < 0 && fwb > 0)
			fwsep = rk;
		fwg += fwk - rk;
	} else
		fwk = rk;
}

/* Linhas da mensagem de boas-vindas (com a linha em branco) */
int	ftwln()
{
	return fwk + (fwsep >= 0 ? 1 : 0);
}

char	*ftwget(i)
int	i;
{
	if (fwsep >= 0) {
		if (i == fwsep)
			return "";
		if (i > fwsep)
			i--;
	}
	if (i < 0 || i >= fwk)
		return "";
	vrget(fwt, VWEL + (unsigned)i * WELS, WELS);
	fwt[WELC] = '\0';
	return fwt;
}

/* TRUE se vale abrir a janela: banner ou login com mais de uma linha */
int	ftwshow()
{
	return (int)(fwb > 1 || fwg > 1);
}

/* ---------- log ---------- */

/* O log fica no fim do segmento de transferencia (LOGB, 2 KB) */
static	VOID	lgadd(s)
char	*s;
{
	int	n;
	char	*b;

	n = strlen(s);
	if (n > 250)
		n = 250;
	if (flogn + n + 2 >= LOGL)
		return;
	b = mpbuf();
	strncpy(b, s, n);
	b[n] = '\r';
	b[n + 1] = '\n';
	mpwr(xfseg, (unsigned)(LOGB + flogn), n + 2);
	flogn += n + 2;
}

static	VOID	lgsave()
{
	char	nome[72];
	int	h;

	if (flogn == 0)
		return;
	cflogn(nome);
	h = lcopen(nome, TRUE);
	if (h < 0)
		return;
	mpofs(LOGB);
	mpwrf(xfseg, h, flogn);
	lcclos(h);
}

/* Atividade (comando ao servidor): zera o contador de inatividade e o
   do keep-alive. O motivo vai para o UFTP.LOG. */
static	VOID	ativo(por)
char	*por;
{
	strcpy(fcm, "; idle timer reset: ");
	strcat(fcm, por);
	lgadd(fcm);
	fmark = ntnow();
	fnoop = fmark;
}

/* ---------- canal de controle ---------- */

/* Proximo byte do controle (0-255) ou erro (< 0) */
static	int	fgetb(t0)
unsigned t0;
{
	int	n, s;
	unsigned d;

	while (fpos >= flen) {
		n = ntrecv(fcc, fbuf, 256);
		if (n < 0)
			return n;
		if (n > 0) {
			fpos = 0;
			flen = n;
			break;
		}
		s = ntstat(fcc, &d);
		if (s < 0)
			return s;
		if (s != 4 && d == 0)
			return NE_CLOSED;
		if (ntelap(t0) > RTMO)
			return NE_TIMEOUT;
		if (ntesc())
			return NE_ABORT;
		ntwait();
	}
	return (int)fbuf[fpos++] & 0xFF;
}

/* Le uma linha do controle em fln (sem CR/LF); 0 = ok */
static	int	frdln()
{
	int	c, n;
	unsigned t0;

	t0 = ntnow();
	n = 0;
	for (;;) {
		c = fgetb(t0);
		if (c < 0)
			return c;
		if (c == '\n')
			break;
		if (c != '\r' && n < 255)
			fln[n++] = (char)c;
	}
	fln[n] = '\0';
	lgadd(fln);
	return 0;
}

static	int	codigo(s)
char	*s;
{
	if (s[0] < '1' || s[0] > '5' || s[1] < '0' || s[1] > '9'
	    || s[2] < '0' || s[2] > '9')
		return 0;
	return ((int)s[0] - '0') * 100 + ((int)s[1] - '0') * 10
		+ ((int)s[2] - '0');
}

/* Le uma resposta inteira; devolve o codigo (100-599) ou erro */
static	int	frep()
{
	int	e, c, i, rk;

	rk = fwk;
	c = 0;
	for (i = 0; i < 50; i++) {		/* pula linhas sem codigo */
		e = frdln();
		if (e < 0)
			return e;
		wadd(fln);
		c = codigo(fln);
		if (c)
			break;
	}
	if (c == 0)
		return FE_REPLY;
	if (fln[3] == '-') {				/* varias linhas (RFC 959) */
		/* so a linha com o mesmo codigo e sem "-" encerra; as do meio podem
		   ter qualquer conteudo (arte ASCII sem codigo, como no scene.org).
		   Versao 1.9: antes o laco olhava o 4o caractere da ultima linha lida
		   e parava na primeira linha do meio sem "-", desalinhando as respostas */
		for (;;) {
			e = frdln();
			if (e < 0)
				return e;
			wadd(fln);
			if (codigo(fln) == c && fln[3] != '-')
				break;
		}
	}
	wfim(c, rk);
	strncpy(fmsgb, fln, 70);		/* com o codigo: "530 ..." */
	fmsgb[70] = '\0';
	return c;
}

/* Envia um comando e le a resposta */
static	int	fcmd(s)
char	*s;
{
	int	e;

	strcpy(fcm, "> ");			/* senha tambem em texto puro */
	strcn(fcm, s, 160);
	lgadd(fcm);
	strncpy(fcm, s, 160);
	fcm[160] = '\0';
	strcat(fcm, "\r\n");
	e = ntsend(fcc, fcm, strlen(fcm));
	if (e < 0)
		return e;
	/* Alguns servidores mandam mais de uma resposta 220 de boas-vindas
	   (192.168.1.194 com RetroMSX): as que sobraram nao sao a resposta
	   deste comando e sao puladas (nenhum comando usado devolve 220) */
	do
		e = frep();
	while (e == 220);
	return e;
}

/* Conexao perdida: fecha e grava o log */
static	VOID	fdrop()
{
	if (fcc > 0)
		ntabort(fcc);
	fcc = 0;
	fonl = FALSE;
	lgsave();
}

/* Pasta atual (PWD): texto entre aspas da resposta 257 */
static	VOID	fpwd()
{
	char	*p, *q;
	int	n;

	strcpy(fpth, "/");
	if (fcmd("PWD") != 257)
		return;
	p = strchr(fln, '"');
	if (p == NULL)
		return;
	p++;
	for (n = 0, q = fpth; *p && n < 128; p++) {
		if (*p == '"') {
			if (p[1] != '"')
				break;
			p++;			/* "" = aspas no nome */
		}
		*q++ = *p;
		n++;
	}
	*q = '\0';
	if (fpth[0] == '\0')
		strcpy(fpth, "/");
}

/* Login: USER/PASS */
static	int	flogin(f)
FAV	*f;
{
	int	c;

	sprintf(fcb, "USER %s", f->anon ? "anonymous" : f->user);
	c = fcmd(fcb);
	if (c == 331 || c == 332) {
		sprintf(fcb, "PASS %s", f->anon ? "uftp@msx" : f->pass);
		c = fcmd(fcb);
	}
	if (c < 0)
		return c;
	if (c != 230 && c != 202)
		return FE_LOGIN;
	return 0;
}

/* Host como digitado: aceita "ftp://", "usuario@", ":porta" e "/pasta"
   (ftp://user@192.168.1.194:2121/pub -> 192.168.1.194, porta 2121) */
static	VOID	fnorm(s)
char	*s;
{
	char	*p;
	unsigned n;

	if (strncmp(s, "ftp://", 6) == 0 || strncmp(s, "FTP://", 6) == 0)
		s += 6;
	p = strchr(s, '@');
	if (p != NULL)
		s = p + 1;
	strncpy(fhst, s, HOSTL);
	fhst[HOSTL] = '\0';
	p = strchr(fhst, '/');
	if (p != NULL)
		*p = '\0';
	p = strchr(fhst, ':');
	if (p != NULL) {
		*p++ = '\0';
		for (n = 0; *p >= '0' && *p <= '9'; p++)
			n = n * 10 + (unsigned)(*p - '0');
		if (n != 0)
			fprt = n;
	}
}

int	ftconn(f)
FAV	*f;
{
	int	e, c;

	fmsgb[0] = '\0';
	if (fonl)
		ftquit();
	e = ntinit();
	if (e != 0)
		return e;
	if (fbuf == NULL) {
		fbuf = alloc(BUFT);
		if (fbuf == NULL)
			return NE_NOMEM;
		fln = fbuf + 256;
		fcm = fln + 256;
		fcb = fcm + 168;
		fch = fcb + 160;
		dln = fch + 256;
	}
	flogn = 0;
	fprt = f->port;
	fnorm(f->host);
	ftmov = f->tmo;
	sprintf(fcm, "; UFTP: %s port %u (%s)", fhst, fprt, ntname());
	lgadd(fcm);
	fmsgb[0] = '\0';

	e = ntdns(fhst, fip);
	if (e != 0) {
		lgadd("; DNS failed");
		lgsave();
		return e;
	}
	c = ntopen(fip, fprt);
	if (c < 0) {
		lgadd("; TCP open failed");
		lgsave();
		return c;
	}
	fcc = c;
	fpos = flen = 0;
	fwk = fwb = fwg = 0;
	fwsep = -1;
	fwon = TRUE;				/* guarda 220 e 230 */
	do
		c = frep();
	while (c >= 100 && c < 200);
	if (c != 220) {
		fwon = FALSE;
		fdrop();
		return c < 0 ? c : FE_REPLY;
	}
	e = flogin(f);
	fwon = FALSE;
	if (e != 0) {
		fdrop();
		return e;
	}
	fcmd("TYPE I");
	fpwd();
	fonl = TRUE;
	ativo("connect");
	fchk = ntnow();
	return 0;
}

VOID	ftquit()
{
	unsigned t0;

	if (fcc == 0)
		return;
	if (fonl) {
		fcmd("QUIT");
		t0 = ntnow();
		while (ntelap(t0) < 1)		/* deixa o QUIT sair */
			ntwait();
		ntclose(fcc);
	} else
		ntabort(fcc);
	fcc = 0;
	fonl = FALSE;
	lgsave();
}

int	fton()
{
	return fonl;
}

char	*ftmsg()
{
	return fmsgb;
}

char	*ftpath()
{
	return fpth;
}

char	*fthost()
{
	return fhst;
}

int	fttmo()
{
	return ftmov;
}

static	char	*fetx[] = {
	"Unexpected server reply", "Login refused", "Bad PASV reply",
	"Not connected", "Disk error"
};

char	*fterr(e)
int	e;
{
	if (e <= FE_REPLY && e >= FE_DISK)
		return fetx[FE_REPLY - e];
	return nterr(e);
}

/* TRUE quando passou o timeout sem atividade (contado em minutos) */
int	ftexpd()
{
	if (!fonl || ftmov <= 0)
		return FALSE;
	return ntelap(fmark) >= ftmov * 60;
}

/* Segundos ate a desconexao automatica (-1 = sem timeout/desconectado) */
int	ftleft()
{
	int	t;

	if (!fonl || ftmov <= 0)
		return -1;
	t = ftmov * 60 - ntelap(fmark);
	return t < 0 ? 0 : t;
}

/* Verifica a conexao de controle a cada 5 s (so consulta TCP_STATE, nada
   e enviado). TRUE uma vez quando ela caiu: o UFTP fica desconectado e
   o UFTP.LOG e gravado. */
int	ftlost()
{
	int	s;
	unsigned d;

	if (!fonl || ntelap(fchk) < 5)
		return FALSE;
	fchk = ntnow();
	s = ntstat(fcc, &d);
	if (s == 4) {				/* ESTABLISHED */
		if (!cfkeep || ntelap(fnoop) < KEEPS)
			return FALSE;
		fnoop = ntnow();		/* keep-alive: nao e atividade */
		if (fcmd("NOOP") >= 0)
			return FALSE;
	}
	lgadd("; Connection lost");
	fdrop();
	return TRUE;
}

int	ftcwd(nm)
char	*nm;
{
	int	c;

	if (!fonl)
		return FE_NOTCONN;
	if (strcmp(nm, "..") == 0)
		c = fcmd("CDUP");
	else {
		sprintf(fcb, "CWD %s", nm);
		c = fcmd(fcb);
	}
	if (c < 0) {
		fdrop();
		return c;
	}
	ativo("CWD");
	if (c / 100 != 2)
		return FE_REPLY;
	fpwd();
	return 0;
}

/* ---------- LIST ---------- */

/* Porta da resposta 227: "(h1,h2,h3,h4,p1,p2)" */
static	int	fpasv(port)
unsigned *port;
{
	char	*p;
	int	v[6], i;

	p = strchr(fln, '(');
	if (p == NULL)
		p = fln + 4;
	else
		p++;
	for (i = 0; i < 6; i++) {
		while (*p && (*p < '0' || *p > '9'))
			p++;
		if (*p == '\0')
			return FE_PASV;
		v[i] = atoi(p);
		while (*p >= '0' && *p <= '9')
			p++;
	}
	*port = (unsigned)v[4] * 256 + (unsigned)v[5];
	return 0;
}

/* Linhas do canal de dados -> itens */
static	int	k = 0;			/* tamanho de dln */

static	VOID	fdbytes(n)
int	n;
{
	int	i;
	char	b;

	if (n < 0) {				/* fim: ultima linha */
		if (k > 0) {
			dln[k] = '\0';
			lsadd(dln);
		}
		k = 0;
		return;
	}
	for (i = 0; i < n; i++) {
		b = fch[i];
		if (b == '\n') {
			dln[k] = '\0';
			lsadd(dln);
			k = 0;
		} else if (b != '\r' && k < 199)
			dln[k++] = b;
	}
}

/* Le o canal de dados d ate o fim; 0 = ok */
static	int	fdata(d)
int	d;
{
	int	n, s;
	unsigned t0, a;

	t0 = ntnow();
	for (;;) {
		n = ntrecv(d, fch, 256);
		if (n < 0)
			break;			/* conexao ja nao existe */
		if (n > 0) {
			fdbytes(n);
			t0 = ntnow();
			continue;
		}
		s = ntstat(d, &a);
		if (s < 0 || (s != 4 && a == 0))
			break;
		if (ntelap(t0) > RTMO) {
			fdbytes(-1);
			ntabort(d);
			return NE_TIMEOUT;
		}
		if (ntesc()) {
			fdbytes(-1);
			ntabort(d);
			return NE_ABORT;
		}
		ntwait();
	}
	fdbytes(-1);
	ntclose(d);
	return 0;
}

int	ftlist()
{
	int	c, d, e;
	unsigned port;

	if (!fonl)
		return FE_NOTCONN;
	if (!lsinit())
		return NE_NOMEM;
	c = fcmd("PASV");
	if (c < 0) {
		fdrop();
		return c;
	}
	if (c != 227 || fpasv(&port) != 0)
		return c == 227 ? FE_PASV : FE_REPLY;
	d = ntopen(fip, port);
	if (d < 0)
		return d;
	c = fcmd("LIST");
	if (c < 0) {
		ntabort(d);
		fdrop();
		return c;
	}
	if (c != 150 && c != 125) {
		ntabort(d);
		return FE_REPLY;
	}
	lsclr();
	if (strcmp(fpth, "/") != 0)
		lsup();
	e = fdata(d);
	c = frep();				/* 226 */
	if (c < 0) {
		fdrop();
		return c;
	}
	lssort();
	ativo("LIST");
	if (e != 0)
		return e;
	return lscnt();
}

/* ---------- transferencias (etapa 6) ---------- */

int	ftbsy()
{
	return fbusy;
}

/* (*hi:*lo) = (*hi:*lo) * 10 + d  (numero de 32 bits) */
static	VOID	n10(lo, hi, d)
unsigned *lo, *hi;
int	d;
{
	unsigned l, h, l2;

	l = *lo;
	h = *hi;
	l2 = l << 1;
	*hi = (h << 1) + (h << 3) + (l >> 15) + (l >> 13);
	*lo = l2 + (l << 3);
	if (*lo < l2)
		(*hi)++;
	*lo += (unsigned)d;
	if (*lo < (unsigned)d)
		(*hi)++;
}

/* Le um numero decimal (ate 32 bits) em *lo e *hi; devolve o fim */
char	*ftnum(s, lo, hi)
char	*s;
unsigned *lo, *hi;
{
	*lo = 0;
	*hi = 0;
	while (*s >= '0' && *s <= '9')
		n10(lo, hi, (int)(*s++ - '0'));
	return s;
}

/* Tamanho do arquivo remoto (SIZE); 0 = ok */
int	ftsize(nm, lo, hi)
char	*nm;
unsigned *lo, *hi;
{
	*lo = 0;
	*hi = 0;
	if (!fonl)
		return FE_NOTCONN;
	sprintf(fcb, "SIZE %s", nm);
	if (fcmd(fcb) != 213)
		return FE_REPLY;
	ftnum(fln + 4, lo, hi);
	return 0;
}

/* Apaga o arquivo remoto (upload cancelado); 0 = ok */
int	ftdele(nm)
char	*nm;
{
	if (!fonl)
		return FE_NOTCONN;
	sprintf(fcb, "DELE %s", nm);
	return fcmd(fcb) == 250 ? 0 : FE_REPLY;
}

/* Etapa 7: um comando simples (DELE, RMD, MKD, RNFR, RNTO) com um
   argumento. Devolve o codigo da resposta (> 0) ou um erro (< 0; a
   conexao caiu e o UFTP fica desconectado). */
int	ftop(v, nm)
char	*v, *nm;
{
	int	c;

	if (!fonl)
		return FE_NOTCONN;
	sprintf(fcb, "%s %s", v, nm);
	c = fcmd(fcb);
	if (c < 0) {
		fdrop();
		return c;
	}
	ativo(v);
	return c;
}

/* KB de (hi:lo) */
static	unsigned kb(lo, hi)
unsigned lo, hi;
{
	return (hi << 6) + (lo >> 10);
}

/* Mostra o progresso (no maximo uma vez por segundo) */
static	unsigned ptl;			/* ultimo segundo mostrado */

static	VOID	prog(up, nm, dlo, dhi, tlo, thi, t0)
int	up;
char	*nm;
unsigned dlo, dhi, tlo, thi, t0;
{
	unsigned d, t, s, d2;
	int	pct;

	s = ntnow();
	if (s == ptl)
		return;
	ptl = s;
	/* Versao 1.2: a transferencia conta como atividade (o IIS tambem nao
	   conta o tempo do canal de controle com o canal de dados ativo): o
	   [ONLINE] fica no tempo cheio durante a copia, sem descontar. Sem
	   linha no UFTP.LOG aqui; o ativo() do fim do arquivo grava. */
	fmark = s;
	fnoop = s;
	d = kb(dlo, dhi);
	t = kb(tlo, thi);
	if (t == 0)
		pct = -1;
	else if (d >= t)
		pct = 100;
	else {
		/* Versao 1.2: antes era d / (t / 100), que com t entre 100K e
		   199K dava pct = d ("130% 130K"). Agora d e t sao divididos
		   por 2 ate t caber em 655 (d * 100 sem passar de 16 bits). */
		d2 = d;
		while (t > 655) {
			t >>= 1;
			d2 >>= 1;
		}
		pct = (int)(d2 * 100 / t);
	}
	s = (unsigned)ntelap(t0);
	mnxfer(up, nm, d, pct, s ? d / s : d);
}

/*
	Transfere um arquivo em modo binario (TYPE I, enviado no login):
	up = FALSE: RETR rnm -> arquivo local fh; up = TRUE: arquivo fh ->
	STOR rnm. tlo/thi: tamanho (0 = desconhecido), so para o progresso.
	Os dados passam pelo segmento de transferencia (xfseg, 14 KB): a
	rede enche o segmento e ele vai inteiro para o disco (ou o
	contrario). ESC cancela: fecha a conexao de dados e le a resposta
	(426); quem chamou apaga o arquivo incompleto.
	0 = ok; NE_ABORT = cancelado; FE_DISK = erro de disco; outro < 0.
*/
static	int	xfdat(up, nm, d, fh, tlo, thi)
int	up;
char	*nm;
int	d, fh;
unsigned tlo, thi;
{
	unsigned dlo, dhi, t0, tr, a;
	int	pos, len, n, s;
	char	*b;

	b = mpbuf();
	dlo = dhi = 0;
	pos = len = 0;
	t0 = tr = ntnow();
	ptl = t0 - 1;
	mpofs(0);
	for (;;) {
		if (ntesc())
			return NE_ABORT;
		if (up) {
			if (pos >= len) {		/* proximo bloco do disco */
				len = mprdf(xfseg, fh, XFL);
				if (mperr() != 0 && mperr() != 0xC7)
					return FE_DISK;
				if (len <= 0)
					return 0;	/* fim do arquivo */
				pos = 0;
			}
			n = len - pos > 256 ? 256 : len - pos;
			mprd(xfseg, (unsigned)pos, n);
			s = ntsend(d, b, n);
			if (s < 0)
				return s;
			pos += n;
		} else {
			n = ntrecv(d, b, 256);
			if (n < 0)
				break;			/* conexao ja nao existe */
			if (n == 0) {
				s = ntstat(d, &a);
				if (s < 0 || (s != 4 && a == 0))
					break;		/* fim dos dados */
				if (ntelap(tr) > RTMO)
					return NE_TIMEOUT;
				ntwait();
				prog(up, nm, dlo, dhi, tlo, thi, t0);
				continue;
			}
			mpwr(xfseg, (unsigned)pos, n);
			pos += n;
			if (pos > XFL - 256) {		/* segmento cheio: disco */
				if (mpwrf(xfseg, fh, pos) != pos || mperr() != 0)
					return FE_DISK;
				pos = 0;
			}
		}
		tr = ntnow();
		dlo += (unsigned)n;
		if (dlo < (unsigned)n)
			dhi++;
		prog(up, nm, dlo, dhi, tlo, thi, t0);
	}
	if (pos > 0 && (mpwrf(xfseg, fh, pos) != pos || mperr() != 0))
		return FE_DISK;
	return 0;
}

int	ftxfer(up, rnm, fh, tlo, thi)
int	up;
char	*rnm;
int	fh;
unsigned tlo, thi;
{
	int	c, d, e;
	unsigned port;

	if (!fonl)
		return FE_NOTCONN;
	c = fcmd("PASV");
	if (c < 0) {
		fdrop();
		return c;
	}
	if (c != 227 || fpasv(&port) != 0)
		return c == 227 ? FE_PASV : FE_REPLY;
	d = ntopen(fip, port);
	if (d < 0)
		return d;
	sprintf(fcb, up ? "STOR %s" : "RETR %s", rnm);
	c = fcmd(fcb);
	if (c < 0) {
		ntabort(d);
		fdrop();
		return c;
	}
	if (c != 150 && c != 125) {
		ntabort(d);
		return FE_REPLY;
	}
	fbusy = TRUE;
	e = xfdat(up, rnm, d, fh, tlo, thi);
	fbusy = FALSE;
	if (e != 0)
		ntabort(d);			/* cancelado: o servidor manda 426 */
	else
		ntclose(d);
	c = frep();				/* 226 (ou 426) */
	if (c < 0) {
		fdrop();
		return e != 0 ? e : c;
	}
	ativo(up ? "STOR" : "RETR");
	if (e != 0)
		return e;
	return c / 100 == 2 ? 0 : FE_REPLY;
}
