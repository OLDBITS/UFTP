/*
	CFG.C - Configuracao do UFTP (UFTP.CFG)

	Texto, uma opcao por linha (linhas com ";" sao comentario):
	  MENU=0                 esquema de cor do menu (0..6)
	  WINDOW=0               esquema de cor da janela (0..6)
	  TIMEOUT=10             timeout padrao (minutos, 0 = nunca)
  WELCOME=1              janela de boas-vindas ao conectar (1/0)
  KEEPALIVE=1            NOOP a cada 60 s parado (1/0)
	  FAV=host,porta,anonimo,timeout,usuario,senha
	Versao 1.3: a pasta inicial vai junto do host (FAV=host/pasta,...);
	arquivos antigos (so o host) continuam valendo.
	A senha e o resto da linha (pode ter virgula) e fica em texto puro.
	O arquivo fica na pasta do UFTP.COM (variavel PROGRAM).
*/
#include <type.h>
#include <string.h>
#include "myprt.h"
#include <malloc.h>
#include "ui.h"
#include "local.h"
#include "cfg.h"

#define CFGMAX	0x2000		/* tamanho maximo do arquivo (8 KB)  */

/* Versao 1.0: o arquivo passa pelo segmento de transferencia (xfseg),
   em blocos de 256 bytes (MPBUF): sem buffer de 1,4 KB no heap */
extern	int	xfseg;
VOID	mprd(), mpwr(), mpofs();
int	mprdf(), mpwrf(), mperr();
char	*mpbuf();

int	cfmenu = 0;
int	cfwin = 0;
int	cftmo = 10;
int	cfwelc = TRUE;
int	cfkeep = TRUE;
int	cfnfav = 0;
FAV	cffav[NFAV];

static	char	cfnome[72];


/* Caminho do UFTP.CFG: pasta de PROGRAM + "UFTP.CFG" */
static	VOID	cfpath()
{
	char	*p, *q;

	if (lcenv("PROGRAM", cfnome, 64) != 0 || cfnome[0] == '\0') {
		strcpy(cfnome, "UFTP.CFG");
		return;
	}
	q = cfnome;
	for (p = cfnome; *p; p++)
		if (*p == '\\' || *p == ':')
			q = p + 1;
	strcpy(q, "UFTP.CFG");
}

/* Numero decimal sem sinal; *pp avanca */
static	unsigned num(pp)
char	**pp;
{
	unsigned n;
	char	*p;

	n = 0;
	p = *pp;
	while (*p >= '0' && *p <= '9') {
		n = n * 10 + (unsigned)(*p - '0');
		p++;
	}
	*pp = p;
	return n;
}

/* Copia ate a virgula (ou fim) em d, no maximo n caracteres */
static	char	*campo(p, d, n)
char	*p, *d;
int	n;
{
	int	i;

	i = 0;
	while (*p && *p != ',') {
		if (i < n)
			d[i++] = *p;
		p++;
	}
	d[i] = '\0';
	if (*p == ',')
		p++;
	return p;
}

static	VOID	favlin(p)
char	*p;
{
	FAV	*f;
	int	i;
	char	t[HOSTL + PATHL + 2], *q;

	if (cfnfav >= NFAV)
		return;
	f = &cffav[cfnfav];
	p = campo(p, t, HOSTL + PATHL);		/* "host" ou "host/pasta" */
	q = strchr(t, '/');
	f->path[0] = '\0';
	if (q != NULL) {
		strncpy(f->path, q, PATHL);
		f->path[PATHL] = '\0';
		*q = '\0';
	}
	strncpy(f->host, t, HOSTL);
	f->host[HOSTL] = '\0';
	f->port = num(&p);
	if (*p == ',')
		p++;
	f->anon = (int)num(&p) != 0;
	if (*p == ',')
		p++;
	f->tmo = (int)num(&p);
	if (*p == ',')
		p++;
	p = campo(p, f->user, USERL);
	for (i = 0; *p && i < PASSL; i++)	/* senha: resto da linha */
		f->pass[i] = *p++;
	f->pass[i] = '\0';
	if (f->host[0] == '\0')
		return;
	if (f->port == 0)
		f->port = 21;
	cfnfav++;
}

static	VOID	cflin(p)
char	*p;
{
	if (strncmp(p, "MENU=", 5) == 0) {
		p += 5;
		cfmenu = (int)num(&p);
	} else if (strncmp(p, "WINDOW=", 7) == 0) {
		p += 7;
		cfwin = (int)num(&p);
	} else if (strncmp(p, "TIMEOUT=", 8) == 0) {
		p += 8;
		cftmo = (int)num(&p);
	} else if (strncmp(p, "WELCOME=", 8) == 0) {
		p += 8;
		cfwelc = (int)num(&p) != 0;
	} else if (strncmp(p, "KEEPALIVE=", 10) == 0) {
		p += 10;
		cfkeep = (int)num(&p) != 0;
	} else if (strncmp(p, "FAV=", 4) == 0)
		favlin(p + 4);
}

VOID	cfload()
{
	int	h, n, o, c, i, k;
	char	*b, lb[130];

	cfpath();
	h = lcopen(cfnome, FALSE);
	if (h >= 0) {
		mpofs(0);
		n = mprdf(xfseg, h, CFGMAX);
		lcclos(h);
		k = 0;
		for (o = 0; o < n; o += 256) {	/* linha a linha */
			c = n - o > 256 ? 256 : n - o;
			mprd(xfseg, (unsigned)o, c);
			b = mpbuf();
			for (i = 0; i < c; i++) {
				if (b[i] == '\r' || b[i] == '\n') {
					lb[k] = '\0';
					if (k > 0 && lb[0] != ';')
						cflin(lb);
					k = 0;
				} else if (k < 129)
					lb[k++] = b[i];
			}
		}
		lb[k] = '\0';
		if (k > 0 && lb[0] != ';')
			cflin(lb);
	}
	if (cfmenu < 0 || cfmenu >= NSCHM)
		cfmenu = 0;
	if (cfwin < 0 || cfwin >= NSCHM)
		cfwin = 0;
	if (scbad(cfmenu, cfwin)) {
		cfmenu = 0;
		cfwin = 0;
	}
	if (cftmo < 0 || cftmo > 99)
		cftmo = 10;
}

/* Poe o texto do MPBUF na posicao o do segmento; devolve a proxima */
static	int	cfput(o)
int	o;
{
	int	n;

	n = (int)strlen(mpbuf());
	mpwr(xfseg, (unsigned)o, n);
	return o + n;
}

int	cfsave()
{
	int	i, o, h;
	char	*p;
	FAV	*f;

	p = mpbuf();
	strcpy(p, "; UFTP configuration (passwords are stored as plain text)\r\n");
	o = cfput(0);
	sprintf(p, "MENU=%d\r\nWINDOW=%d\r\nTIMEOUT=%d\r\n", cfmenu, cfwin, cftmo);
	o = cfput(o);
	sprintf(p, "WELCOME=%d\r\nKEEPALIVE=%d\r\n", cfwelc ? 1 : 0,
		cfkeep ? 1 : 0);
	o = cfput(o);
	for (i = 0; i < cfnfav; i++) {
		f = &cffav[i];
		sprintf(p, "FAV=%s%s,%u,%d,%d,%s,%s\r\n", f->host, f->path, f->port,
			f->anon ? 1 : 0, f->tmo, f->user, f->pass);
		o = cfput(o);
	}
	h = lcopen(cfnome, TRUE);
	if (h < 0)
		return -1;
	mpofs(0);
	i = mpwrf(xfseg, h, o);
	lcclos(h);
	return (i == o && mperr() == 0) ? 0 : -1;
}

static	VOID	favcpy(d, s)
FAV	*d, *s;
{
	strcpy(d->host, s->host);
	d->port = s->port;
	strcpy(d->user, s->user);
	strcpy(d->pass, s->pass);
	strcpy(d->path, s->path);
	d->anon = s->anon;
	d->tmo = s->tmo;
}

/* Inclui o favorito (ou atualiza o de mesmo host, porta e usuario) */
int	cfadd(f)
FAV	*f;
{
	int	i;
	FAV	*g;

	for (i = 0; i < cfnfav; i++) {
		g = &cffav[i];
		if (strcmp(g->host, f->host) == 0 && g->port == f->port
		    && strcmp(g->path, f->path) == 0 && g->anon == f->anon
		    && (f->anon || strcmp(g->user, f->user) == 0))
			break;
	}
	if (i == cfnfav) {
		if (cfnfav >= NFAV)
			return -1;
		cfnfav++;
	}
	favcpy(&cffav[i], f);
	return 0;
}

/* Atualiza o favorito i no lugar (edicao de um favorito existente: vale
   qualquer campo, inclusive host, pasta, porta e usuario) */
VOID	cfupd(i, f)
int	i;
FAV	*f;
{
	if (i >= 0 && i < cfnfav)
		favcpy(&cffav[i], f);
}

VOID	cfdel(i)
int	i;
{
	for (; i < cfnfav - 1; i++)
		favcpy(&cffav[i], &cffav[i + 1]);
	if (cfnfav > 0)
		cfnfav--;
}

/* Caminho do UFTP.LOG (mesma pasta do UFTP.CFG) */
VOID	cflogn(buf)
char	*buf;
{
	int	n;

	strcpy(buf, cfnome);
	n = strlen(buf);
	if (n >= 8)
		strcpy(buf + n - 8, "UFTP.LOG");
	else
		strcpy(buf, "UFTP.LOG");
}
