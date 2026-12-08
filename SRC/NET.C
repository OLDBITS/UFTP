/*
	NET.C - Camada TCP/IP UNAPI do UFTP (etapa 4)

	- Descoberta: "TCP/IP" em ARG (F847h), EXTBIO (FFCAh) com DE=2222h.
	- So implementacoes em ROM (segmento FFh): chamada com calslt().
	  (Testado com "MSXPICO Wi-Fi UNAPI", slot 89h, entrada 4D23h.)
	- A UNAPI nao aceita buffers na pagina 1 (4000h-7FFFh). O UFTP.COM
	  passa de 32 KB, entao todo dado trocado com a UNAPI passa por
	  nbuf, alocado no heap (acima do fim do programa, pagina 2).
	- Rotinas usadas: 0 GET_INFO, 1 GET_CAPAB, 6/7 DNS_Q/DNS_S,
	  13 TCP_OPEN, 14 TCP_CLOSE, 15 TCP_ABORT, 16 TCP_STATE,
	  17 TCP_SEND, 18 TCP_RCV, 29 TCPIP_WAIT.
*/
#include <type.h>
#include <string.h>
#include <malloc.h>
#include <msxbios.h>
#include <bdosfunc.h>
#include "net.h"

#define ARG	((char *)0xF847)
#define HOKVLD	(*(TINY *)0xFB20)
#define EXTBIO	((NAT)0xFFCA)

#define TMOUT	30			/* segundos para DNS/conexao */

static	REGS	r;
static	XREG	x;
static	TINY	nslot;
static	NAT	nentry;
static	int	nready = FALSE;
static	char	*nbuf = NULL;		/* buffer fora da pagina 1   */
char	*mpbuf();			/* MAPPER.MAC                */
static	char	nnome[64];

static	int	ncall(fn)
int	fn;
{
	r.a = (TINY)fn;
	calslt(nslot, nentry, &r);
	return (int)(r.a & 0xFF);
}

VOID	ntwait()
{
	ncall(29);
}

/*
	Tempo pelo relogio (RTC, _GTIME), desde a versao 0.10. O JIFFY
	atrasou 1 minuto em 10 no MSX real (interrupcoes perdidas) e depende
	de 50/60 Hz. ntnow() devolve segundos desde a primeira chamada:
	cada leitura soma o que passou desde a anterior (passa da meia-noite
	sem erro). As chamadas sao frequentes, entao o intervalo e pequeno.
*/
VOID	lctime();			/* LOCAL.C */

static	unsigned nsec = 0;		/* segundos acumulados    */
static	int	rth = -1, rtm, rts;	/* ultima leitura do RTC  */

unsigned ntnow()
{
	int	h, m, s, dm;

	lctime(&h, &m, &s);
	if (rth >= 0) {
		dm = (h - rth) * 60 + (m - rtm);	/* minutos */
		if (dm < 0)
			dm += 1440;		/* meia-noite */
		if (dm > 500)		/* cabe em int */
			dm = 500;
		dm = dm * 60 + (s - rts);	/* segundos */
		if (dm > 0)			/* relogio acertado para tras: 0 */
			nsec += (unsigned)dm;
	}
	rth = h;
	rtm = m;
	rts = s;
	return nsec;
}

/* Segundos desde ntnow() = t0 (no maximo 32000) */
int	ntelap(t0)
unsigned t0;
{
	unsigned d;

	d = ntnow() - t0;
	return d > 32000 ? 32000 : (int)d;
}

int	ntesc()
{
	if (chsns() && ((int)chget() & 0xFF) == 0x1B)
		return TRUE;
	return FALSE;
}

int	ntok()
{
	return nready;
}

char	*ntname()
{
	return nnome;
}

static	char	*etxt[] = {
	"OK", "Not implemented", "No network", "No data", "Invalid parameter",
	"Query exists", "Invalid IP address", "No DNS server", "DNS error",
	"No free connections", "Connection exists", "No connection",
	"Invalid connection state", "Buffer full", "Datagram too large",
	"Invalid operation"
};
static	char	*etxn[] = {
	"", "No TCP/IP UNAPI found", "TCP/IP UNAPI in RAM: not supported",
	"No TCP active connections", "Out of memory", "Timeout", "Cancelled",
	"Connection closed", "Unexpected connection state"
};

char	*nterr(e)
int	e;
{
	if (e <= NE_NOUNAPI && e >= NE_STATE)
		return etxn[-e - 100];
	if (e < 0)
		e = -e;
	if (e <= 15)
		return etxt[e];
	return "Network error";
}

/* Acha a primeira implementacao TCP/IP UNAPI */
static	int	ndisc()
{
	if ((HOKVLD & 1) == 0)
		return NE_NOUNAPI;
	strcpy(ARG, "TCP/IP");
	x.af = 0;
	x.bc = 0;
	x.de = 0x2222;
	x.hl = 0;
	callxx(EXTBIO, &x);
	if ((x.bc >> 8) == 0)
		return NE_NOUNAPI;
	strcpy(ARG, "TCP/IP");
	x.af = 0x0100;
	x.bc = 0;
	x.de = 0x2222;
	x.hl = 0;
	callxx(EXTBIO, &x);
	if ((x.bc >> 8) != 0xFF)
		return NE_RAMIMPL;
	nslot = (TINY)(x.af >> 8);
	nentry = x.hl;
	return 0;
}

int	ntinit()
{
	int	e, i;
	char	c;

	if (nready)
		return 0;
	e = ndisc();
	if (e != 0)
		return e;
	/* Versao 1.0: o buffer e o MPBUF do MAPPER.MAC (256 bytes na
	   pagina 0, fora da pagina 1 que a UNAPI ocupa): libera 1 KB de
	   heap. Quem chama pode passar o proprio MPBUF como buf. */
	nbuf = mpbuf();
	/* nome: fica no slot da implementacao */
	ncall(0);
	for (i = 0; i < 63; i++) {
		c = (char)rdslt(nslot, (NAT)(r.hl + i));
		if (c == 0)
			break;
		nnome[i] = c;
	}
	nnome[i] = '\0';
	/* precisa abrir conexoes TCP ativas (bit 3) */
	r.bc = 0x0100;
	if (ncall(1) != 0 || (r.hl & 0x0008) == 0)
		return NE_NOTCP;
	nready = TRUE;
	return 0;
}

/* IP em texto "a.b.c.d"? TRUE e ip com 4 bytes; FALSE se for nome */
static	int	ntip(s, ip)
char	*s, *ip;
{
	int	i, v, n;

	for (i = 0; i < 4; i++) {
		v = 0;
		n = 0;
		while (*s >= '0' && *s <= '9') {
			v = v * 10 + (int)(*s++ - '0');
			if (++n > 3 || v > 255)
				return FALSE;
		}
		if (n == 0)
			return FALSE;
		ip[i] = (char)v;
		if (i < 3) {
			if (*s != '.')
				return FALSE;
			s++;
		}
	}
	return (int)(*s == '\0');
}

/* Resolve host (nome ou IP em texto); ip recebe 4 bytes
   IP em texto nao passa pela UNAPI. Com nome: DNS_Q; se ja voltar
   com o resultado (B=1 IP direto, B=2 pronto) nao chama DNS_S. */
int	ntdns(host, ip)
char	*host, *ip;
{
	int	e;
	unsigned t0;

	if (ntip(host, ip))
		return 0;
	strncpy(nbuf, host, 255);
	nbuf[255] = '\0';
	r.hl = (NAT)nbuf;
	r.bc = 0;
	e = ncall(6);			/* DNS_Q (bloqueante no MSXpico) */
	if (e != 0)
		return -e;
	e = (int)(r.bc >> 8);
	t0 = ntnow();
	while (e != 1 && e != 2) {
		r.bc = 0;
		e = ncall(7);		/* DNS_S */
		if (e != 0)
			return -e;
		if ((r.bc >> 8) == 2)
			break;
		e = 0;
		if (ntelap(t0) > TMOUT)
			return NE_TIMEOUT;
		if (ntesc())
			return NE_ABORT;
		ntwait();
	}
	ip[0] = (char)(r.hl & 0xFF);
	ip[1] = (char)(r.hl >> 8);
	ip[2] = (char)(r.de & 0xFF);
	ip[3] = (char)(r.de >> 8);
	return 0;
}

/* Estado TCP da conexao c; disp recebe os bytes disponiveis */
int	ntstat(c, disp)
int	c;
unsigned *disp;
{
	int	e;

	r.bc = (NAT)c << 8;
	r.hl = 0;
	e = ncall(16);
	if (e != 0)
		return -e;
	*disp = r.hl;
	return (int)(r.bc >> 8);
}

/* Abre conexao TCP ativa e espera ESTABLISHED (ou CLOSE-WAIT) */
int	ntopen(ip, port)
char	*ip;
unsigned port;
{
	int	e, c, s, i;
	unsigned t0, d;
	char	*p;

	p = nbuf;
	for (i = 0; i < 4; i++)
		p[i] = ip[i];
	p[4] = (char)(port & 0xFF);
	p[5] = (char)(port >> 8);
	p[6] = (char)0xFF;		/* porta local aleatoria */
	p[7] = (char)0xFF;
	p[8] = 0;			/* timeout padrao da pilha */
	p[9] = 0;
	p[10] = 0;			/* ativa, sem TLS */
	p[11] = 0;
	p[12] = 0;
	r.hl = (NAT)p;
	e = ncall(13);			/* TCP_OPEN (bloqueante no MSXpico) */
	if (e != 0)
		return -e;
	c = (int)(r.bc >> 8);
	t0 = ntnow();
	for (;;) {
		s = ntstat(c, &d);
		if (s < 0)
			return s;
		if (s == 4 || s == 7)
			return c;
		if (s != 2 && s != 3) {
			ntabort(c);
			return NE_STATE;
		}
		if (ntelap(t0) > TMOUT) {
			ntabort(c);
			return NE_TIMEOUT;
		}
		if (ntesc()) {
			ntabort(c);
			return NE_ABORT;
		}
		ntwait();
	}
}

/* Envia n bytes (em blocos de ate NBUFL); repete se o buffer encher */
int	ntsend(c, buf, n)
int	c;
char	*buf;
int	n;
{
	int	k, e;
	unsigned t0;

	while (n > 0) {
		k = n > NBUFL ? NBUFL : n;
		for (e = 0; e < k; e++)
			nbuf[e] = buf[e];
		t0 = ntnow();
		for (;;) {
			r.bc = ((NAT)c << 8) | 1;	/* PUSH */
			r.de = (NAT)nbuf;
			r.hl = (NAT)k;
			e = ncall(17);
			if (e == 0)
				break;
			if (e != 13)			/* ERR_BUFFER */
				return -e;
			if (ntelap(t0) > TMOUT)
				return NE_TIMEOUT;
			ntwait();
		}
		buf += k;
		n -= k;
	}
	return 0;
}

/* Recebe ate max bytes; devolve quantos (0 = nada ainda) ou erro < 0 */
int	ntrecv(c, buf, max)
int	c;
char	*buf;
int	max;
{
	int	e, n, i;

	if (max > NBUFL)
		max = NBUFL;
	r.bc = (NAT)c << 8;
	r.de = (NAT)nbuf;
	r.hl = (NAT)max;
	e = ncall(18);
	if (e != 0)
		return -e;
	n = (int)r.bc;
	for (i = 0; i < n; i++)
		buf[i] = nbuf[i];
	return n;
}

VOID	ntclose(c)
int	c;
{
	r.bc = (NAT)c << 8;
	ncall(14);
}

VOID	ntabort(c)
int	c;
{
	r.bc = (NAT)c << 8;
	ncall(15);
}
