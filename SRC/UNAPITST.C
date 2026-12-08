/*
	UNAPITST.C - Teste da TCP/IP UNAPI para o UFTP (etapa 4)

	Uso:  UNAPITST [host] [porta]
	      (padrao: ftp.funet.fi 21)

	Mostra as implementacoes TCP/IP UNAPI, nome e versao, capacidades,
	estado da rede e enderecos IP; resolve o host pelo DNS; abre duas
	conexoes TCP ao mesmo tempo (o FTP precisa de controle + dados),
	mostra a resposta do servidor e envia QUIT.
	Tudo o que aparece na tela tambem e gravado em UNAPITST.TXT, na
	pasta atual, para ser enviado de volta.

	So para implementacoes em ROM (segmento FFh), chamadas com calslt.
	Os buffers ficam fora da pagina 1 (o programa inteiro fica abaixo
	de 4000h).
*/
#include <stdio.h>
#include <msxbios.h>
#include <bdosfunc.h>

#define ARG	((char *)0xF847)
#define HOKVLD	(*(TINY *)0xFB20)
#define EXTBIO	((NAT)0xFFCA)
#define JIFFY	(*(NAT *)0xFC9E)

#define LOGMAX	6000

/* Buffers passados a UNAPI primeiro (enderecos baixos, fora da pagina 1) */
static	char	rbuf[600];
static	char	pblk[13];
static	char	tinfo[8];
static	char	hbuf[130];
static	char	ln[300];
static	XREG	x;
static	REGS	r;
static	TINY	islot;
static	NAT	ientry;
static	int	logn = 0;
static	char	logb[LOGMAX];

/* Escreve na tela e no log */
static	VOID	out(s)
char	*s;
{
	int	n;

	fputs(s, stdout);
	n = strlen(s);
	if (logn + n < LOGMAX) {
		strcpy(logb + logn, s);
		logn += n;
	}
}

/* Grava o log em UNAPITST.TXT (BDOS _CREATE/_WRITE/_CLOSE) */
static	VOID	savlog()
{
	unsigned h;

	x.de = (unsigned)"UNAPITST.TXT";
	x.af = 0;
	x.bc = 0x0000 | _CREATE;
	callxx((unsigned)BDOS, &x);
	if ((x.af >> 8) != 0) {
		printf("Cannot create UNAPITST.TXT\r\n");
		return;
	}
	h = x.bc & 0xFF00;
	x.bc = h | _WRITE;
	x.de = (unsigned)logb;
	x.hl = (unsigned)logn;
	callxx((unsigned)BDOS, &x);
	x.bc = h | _CLOSE;
	callxx((unsigned)BDOS, &x);
	printf("Log saved to UNAPITST.TXT\r\n");
}

/* Chama a rotina fn da implementacao (A = fn; B, C, D, E, H, L em r) */
static	int	ucall(fn)
int	fn;
{
	r.a = (TINY)fn;
	calslt(islot, ientry, &r);
	return (int)(r.a & 0xFF);
}

/* Espera um passo da pilha (TCPIP_WAIT) */
static	VOID	uwait()
{
	ucall(29);
}

/* Segundos passados desde t0 (JIFFY, 60 Hz; aproximado em 50 Hz) */
static	int	secs(t0)
NAT	t0;
{
	return (int)((NAT)(JIFFY - t0) / (NAT)60);
}

static	VOID	pip(tit, l, h, e, d)
char	*tit;
int	l, h, e, d;
{
	sprintf(ln, "  %-22s %d.%d.%d.%d\r\n", tit, l & 255, h & 255, e & 255, d & 255);
	out(ln);
}

static	char	*nstat[] = { "Closed", "Opening", "Open", "Closing" };
static	char	*tstat[] = {
	"Unknown", "LISTEN", "SYN-SENT", "SYN-RECEIVED", "ESTABLISHED",
	"FIN-WAIT-1", "FIN-WAIT-2", "CLOSE-WAIT", "CLOSING", "LAST-ACK",
	"TIME-WAIT"
};
static	char	*lnk[] = { "Other", "SLIP", "PPP", "Ethernet", "WiFi" };

static	char	*capn[16] = {
	"PING", "hosts file", "DNS", "TCP active", "TCP passive (remote)",
	"TCP passive (any)", "TCP urgent", "TCP PUSH", "send before ESTAB",
	"TCP discard", "UDP", "raw IP", "set TTL/ToS", "set PING reply",
	"auto IP (old)", "get TTL/ToS"
};
static	char	*feat[13] = {
	"point to point", "wireless", "shared pool", "net state expensive",
	"hardware assisted", "loopback", "DNS cache", "fragmentation",
	"user timeout", "PING TTL", "DNS_Q blocking", "TCP_OPEN blocking",
	"TLS cert check"
};
static	char	*cap2[10] = {
	"DHCP IP", "DHCP DNS", "set local IP", "set peer IP", "set mask",
	"set gateway", "set DNS 1", "set DNS 2", "TLS active", "TLS passive"
};

static	VOID	pbits(tit, v, nm, n)
char	*tit;
unsigned v;
char	**nm;
int	n;
{
	int	i, c;

	sprintf(ln, "  %s: %04X\r\n", tit, v);
	out(ln);
	c = 0;
	for (i = 0; i < n; i++)
		if (v & (1 << i)) {
			sprintf(ln, "%s%s", c == 0 ? "    " : ", ", nm[i]);
			out(ln);
			c++;
			if (c == 4) {
				out("\r\n");
				c = 0;
			}
		}
	if (c)
		out("\r\n");
}

/* Le e mostra o que chegou na conexao c durante ate t segundos;
   para ao ver uma linha que comeca com 3 digitos e espaco */
static	VOID	rcvshow(c, t)
int	c, t;
{
	NAT	t0;
	int	n, i, fim;
	char	*p;

	t0 = JIFFY;
	fim = FALSE;
	while (!fim && secs(t0) < t) {
		r.bc = (NAT)c << 8;
		r.de = (NAT)rbuf;
		r.hl = (NAT)(sizeof(rbuf) - 1);
		if (ucall(18) != 0)
			break;
		n = (int)r.bc;
		if (n > 0) {
			rbuf[n] = '\0';
			out(rbuf);
			for (p = rbuf; *p; p++)
				if ((p == rbuf || p[-1] == '\n') &&
				    p[0] >= '0' && p[0] <= '9' && p[3] == ' ')
					fim = TRUE;
		}
		uwait();
	}
	if (!fim)
		out("  (no complete reply)\r\n");
}

/* Abre TCP ativa; devolve o numero da conexao ou -1 */
static	int	topen(ip, port)
char	*ip;
unsigned port;
{
	int	e, i;

	for (i = 0; i < 4; i++)
		pblk[i] = ip[i];
	pblk[4] = (char)(port & 255);
	pblk[5] = (char)(port >> 8);
	pblk[6] = (char)0xFF;		/* porta local aleatoria */
	pblk[7] = (char)0xFF;
	pblk[8] = 0;			/* timeout padrao */
	pblk[9] = 0;
	pblk[10] = 0;			/* ativa, sem TLS */
	pblk[11] = 0;
	pblk[12] = 0;
	r.hl = (NAT)pblk;
	e = ucall(13);
	if (e != 0) {
		sprintf(ln, "  TCP_OPEN error %d (C=%d)\r\n", e, (int)(r.bc & 255));
		out(ln);
		return -1;
	}
	return (int)(r.bc >> 8);
}

/* Espera ESTABLISHED/CLOSE-WAIT; TRUE se conectou */
static	int	tconn(c)
int	c;
{
	NAT	t0;
	int	e, s;

	t0 = JIFFY;
	for (;;) {
		r.bc = (NAT)c << 8;
		r.hl = (NAT)tinfo;
		e = ucall(16);
		s = (int)(r.bc >> 8);
		if (e != 0) {
			sprintf(ln, "  TCP_STATE error %d, close reason %d\r\n",
				e, (int)(r.bc & 255));
			out(ln);
			return FALSE;
		}
		if (s == 4 || s == 7) {
			sprintf(ln, "  Connected (%s), local port %u, %d s\r\n",
				tstat[s], ((unsigned)(tinfo[7] & 255) << 8) | (unsigned)(tinfo[6] & 255),
				secs(t0));
			out(ln);
			return TRUE;
		}
		if (s != 2 && s != 3) {
			sprintf(ln, "  Unexpected state %d\r\n", s);
			out(ln);
			return FALSE;
		}
		if (secs(t0) > 20) {
			out("  Timeout waiting for the connection\r\n");
			return FALSE;
		}
		uwait();
	}
}

static	VOID	tsend(c, s)
int	c;
char	*s;
{
	int	e;

	r.bc = ((NAT)c << 8) | 1;		/* C bit 0 = PUSH */
	r.de = (NAT)s;
	r.hl = (NAT)strlen(s);
	e = ucall(17);
	sprintf(ln, "  TCP_SEND: error %d\r\n", e);
	out(ln);
}

static	VOID	tclose(c)
int	c;
{
	r.bc = (NAT)c << 8;
	ucall(14);
}

/* 1. descoberta; FALSE se nao ha implementacao em ROM utilizavel */
static	int	tdisc()
{
	int	n, i;

	if ((HOKVLD & 1) == 0) {
		out("EXTBIO hook not set: no UNAPI installed\r\n");
		return FALSE;
	}
	strcpy(ARG, "TCP/IP");
	x.af = 0;
	x.bc = 0;
	x.de = 0x2222;
	x.hl = 0;
	callxx(EXTBIO, &x);
	n = (int)(x.bc >> 8);
	sprintf(ln, "TCP/IP UNAPI implementations: %d\r\n", n);
	out(ln);
	if (n == 0)
		return FALSE;
	for (i = 1; i <= n; i++) {
		strcpy(ARG, "TCP/IP");
		x.af = (unsigned)i << 8;
		x.bc = 0;
		x.de = 0x2222;
		x.hl = 0;
		callxx(EXTBIO, &x);
		sprintf(ln, "  #%d: slot %02X, segment %02X, entry %04X\r\n",
			i, (int)(x.af >> 8), (int)(x.bc >> 8), x.hl);
		out(ln);
		if (i == 1) {
			islot = (TINY)(x.af >> 8);
			ientry = x.hl;
			if ((x.bc >> 8) != 0xFF) {
				out("  Implementation in mapped RAM: this test needs one in ROM\r\n");
				return FALSE;
			}
		}
	}
	return TRUE;
}

/* 2. nome e versao */
static	VOID	tname()
{
	int	i;
	char	*p;

	ucall(0);
	out("\r\nImplementation #1: ");
	p = ln;
	for (i = 0; i < 63; i++) {
		*p = (char)rdslt(islot, (NAT)(r.hl + i));
		if (*p == 0)
			break;
		p++;
	}
	*p = 0;
	out(ln);
	sprintf(ln, "\r\n  API version %d.%d, implementation version %d.%d\r\n",
		(int)(r.de >> 8), (int)(r.de & 255),
		(int)(r.bc >> 8), (int)(r.bc & 255));
	out(ln);
}

/* 3. capacidades */
static	VOID	tcapab()
{
	int	i;

	out("\r\nCapabilities (TCPIP_GET_CAPAB):\r\n");
	r.bc = 0x0100;
	if (ucall(1) == 0) {
		i = (int)(r.bc >> 8);
		pbits("Capabilities", r.hl, capn, 16);
		pbits("Features", r.de, feat, 13);
		sprintf(ln, "  Link: %s\r\n", i <= 4 ? lnk[i] : "?");
		out(ln);
	}
	r.bc = 0x0200;
	if (ucall(1) == 0) {
		sprintf(ln, "  TCP connections: %d max, %d free\r\n",
			(int)(r.bc >> 8), (int)(r.de >> 8));
		out(ln);
		sprintf(ln, "  UDP connections: %d max, %d free\r\n",
			(int)(r.bc & 255), (int)(r.de & 255));
		out(ln);
	}
	r.bc = 0x0300;
	if (ucall(1) == 0) {
		sprintf(ln, "  Datagram size: in %u, out %u\r\n", r.hl, r.de);
		out(ln);
	}
	r.bc = 0x0400;
	if (ucall(1) == 0)
		pbits("Capabilities 2", r.hl, cap2, 10);
}

static	char	*ipnam[7] = {
	"", "Local IP:", "Peer IP:", "Subnet mask:", "Gateway:", "DNS 1:", "DNS 2:"
};

/* 4. rede */
static	VOID	tnet()
{
	int	i;

	ucall(3);
	i = (int)(r.bc >> 8);
	sprintf(ln, "\r\nNetwork state: %s\r\n", i <= 3 ? nstat[i] : "Unknown");
	out(ln);
	for (i = 1; i <= 6; i++) {
		r.bc = (NAT)i << 8;
		if (ucall(2) != 0)
			continue;
		pip(ipnam[i], (int)(r.hl & 255), (int)(r.hl >> 8),
		    (int)(r.de & 255), (int)(r.de >> 8));
	}
}

/* 5. DNS; TRUE se resolveu (IP em ip[0..3]) */
static	int	tdns(host, ip)
char	*host, *ip;
{
	int	e;
	NAT	t0;

	sprintf(ln, "\r\nDNS: resolving %s\r\n", host);
	out(ln);
	t0 = JIFFY;
	r.hl = (NAT)host;
	r.bc = 0;
	e = ucall(6);
	if (e != 0) {
		sprintf(ln, "  DNS_Q error %d\r\n", e);
		out(ln);
		return FALSE;
	}
	for (;;) {
		r.bc = 0;
		e = ucall(7);
		if (e != 0) {
			sprintf(ln, "  DNS_S error %d, DNS error %d\r\n",
				e, (int)(r.bc >> 8));
			out(ln);
			return FALSE;
		}
		if ((r.bc >> 8) == 2)
			break;
		if (secs(t0) > 20) {
			out("  DNS timeout\r\n");
			return FALSE;
		}
		uwait();
	}
	ip[0] = (char)(r.hl & 255);
	ip[1] = (char)(r.hl >> 8);
	ip[2] = (char)(r.de & 255);
	ip[3] = (char)(r.de >> 8);
	sprintf(ln, "  %s = %d.%d.%d.%d (%d s)\r\n", host, ip[0] & 255,
		ip[1] & 255, ip[2] & 255, ip[3] & 255, secs(t0));
	out(ln);
	return TRUE;
}

/* 6. duas conexoes TCP (controle + dados) */
static	VOID	ttcp(ip, port)
char	*ip;
unsigned port;
{
	int	c1, c2;

	sprintf(ln, "\r\nTCP connection 1 to port %u\r\n", port);
	out(ln);
	c1 = topen(ip, port);
	if (c1 < 0)
		return;
	if (!tconn(c1)) {
		tclose(c1);
		return;
	}
	out("  Server says:\r\n");
	rcvshow(c1, 15);

	sprintf(ln, "\r\nTCP connection 2 to port %u (at the same time)\r\n", port);
	out(ln);
	c2 = topen(ip, port);
	if (c2 >= 0) {
		if (tconn(c2))
			out("  Two simultaneous connections: OK\r\n");
		tclose(c2);
	}

	out("\r\nSending QUIT on connection 1\r\n");
	tsend(c1, "QUIT\r\n");
	rcvshow(c1, 10);
	tclose(c1);
}

VOID	main(argc, argv)
int	argc;
char	**argv;
{
	unsigned port;
	char	ip[4];

	strncpy(hbuf, argc > 1 ? argv[1] : "ftp.funet.fi", 128);
	hbuf[128] = '\0';
	port = argc > 2 ? (unsigned)atoi(argv[2]) : 21;

	out("UNAPITST - TCP/IP UNAPI test for UFTP\r\n");
    out("UNAPI Standard based Oduvaldo Pavan Jr.\r\n");
	if (tdisc()) {
		tname();
		tcapab();
		tnet();
		if (tdns(hbuf, ip))
			ttcp(ip, port);
		out("\r\nTest finished\r\n");
	}
	savlog();
}
