/*
	FTPLS.C - Listagem remota do UFTP: interpreta as linhas do LIST e
	guarda os itens para o painel direito (formato do painel: nome com
	"/" na frente para pasta, tamanho, data dd/mm/aa, hora hh:mm).

	Formatos aceitos:
	  Unix:  drwxr-xr-x  2 user group   4096 Oct 10 12:34 nome
	         -rw-r--r--  1 user group 123456 Oct 10  2025 nome
	         (com ou sem o campo "group"; links "a -> b" viram pasta)
	  DOS:   10-15-26  03:45PM       <DIR>          nome
	         10-15-26  03:45PM              123456 nome

	Memoria (versao 0.9): os itens ficam na memoria mapeada (MAPPER.MAC),
	registros de 64 bytes, 256 por segmento de 16 KB, ate LSSEG segmentos
	(1024 itens). Os segmentos sao reservados na primeira listagem;
	o de transferencia (UFTP.C, xfseg) ja foi reservado na abertura.
	Sem ordenacao (seria lenta com a lista fora da memoria do programa):
	as pastas sao gravadas do comeco da area para o fim e os arquivos do
	fim para o comeco. O painel ve "..", as pastas e os arquivos, cada
	grupo na ordem em que o servidor mandou (em geral alfabetica).
	Nomes com mais de NML-1 caracteres sao cortados (marcados com "~").
*/
#include <type.h>
#include <string.h>
#include "myprt.h"
#include <stdlib.h>
#include "local.h"
#include "ftp.h"
#include "ftpls.h"

#define LSSEG	4		/* segmentos no maximo (1024 itens) */
#define RPS	256		/* registros por segmento           */
#define RSZ	64		/* bytes por registro               */
#define NML	40		/* nome: "/" + 38 + '\0'             */

typedef struct {
	char	nm[NML];
	char	sz[9];
	char	dt[9];
	char	hr[6];
} REM;				/* 64 bytes */

int	mpini();		/* MAPPER.MAC */
int	mpall();
VOID	mpfre();
VOID	mprd();
VOID	mpwr();
char	*mpbuf();

static	int	lsg[LSSEG];		/* segmentos reservados    */
static	int	nseg = 0;
static	int	nmax = 0;		/* capacidade (itens)      */
static	int	ndir = 0, nfil = 0;	/* pastas e arquivos       */
static	int	temup = FALSE;		/* item ".." no comeco     */
static	int	cheio = FALSE;		/* sobrou item sem lugar   */
static	REM	rw;			/* registro sendo montado  */
static	REM	rr;			/* ultimo registro lido    */
static	int	rri = -1;		/* indice de rr (-1 = nada)*/
static	int	tok[12];		/* inicio de cada palavra  */
static	int	tln[12];		/* tamanho de cada palavra */
static	int	nwd;
static	char	*meses = "JanFebMarAprMayJunJulAugSepOctNovDec";

/* Reserva os segmentos (uma vez). TRUE se ha ao menos um */
int	lsinit()
{
	int	livre, s;

	if (nseg > 0)
		return TRUE;
	livre = mpini();
	while (nseg < LSSEG && livre - nseg > 0) {
		s = mpall();
		if (s < 0)
			break;
		lsg[nseg++] = s;
	}
	nmax = nseg * RPS;
	return nseg > 0;
}

/* Devolve os segmentos (saida do programa) */
VOID	lsdone()
{
	while (nseg > 0)
		mpfre(lsg[--nseg]);
	nmax = 0;
}

int	lsmax()
{
	return nmax;
}

int	lsseg()
{
	return nseg;
}

VOID	lsclr()
{
	ndir = 0;
	nfil = 0;
	temup = FALSE;
	cheio = FALSE;
	rri = -1;
}

int	lscnt()
{
	return (temup ? 1 : 0) + ndir + nfil;
}

/* TRUE se a ultima listagem nao coube inteira */
int	ftfull()
{
	return cheio;
}

/* Copia um registro (sem a funcao da biblioteca: evita conflito de
   tipos no FPC) */
static	VOID	rcopy(d, o)
char	*d, *o;
{
	int	i;

	for (i = 0; i < RSZ; i++)
		d[i] = o[i];
}

/* Grava rw no registro r da area */
static	VOID	rgrav(r)
int	r;
{
	rcopy(mpbuf(), (char *)&rw);
	mpwr(lsg[r / RPS], (unsigned)(r % RPS) * RSZ, RSZ);
}

/* Le o registro r da area em rr */
static	VOID	rler(r)
int	r;
{
	mprd(lsg[r / RPS], (unsigned)(r % RPS) * RSZ, RSZ);
	rcopy((char *)&rr, mpbuf());
}

/* Separa as palavras da linha s (ate 12) */
static	VOID	words(s)
char	*s;
{
	int	i;

	nwd = 0;
	i = 0;
	while (s[i] && nwd < 12) {
		while (s[i] == ' ' || s[i] == '\t')
			i++;
		if (s[i] == '\0')
			break;
		tok[nwd] = i;
		while (s[i] && s[i] != ' ' && s[i] != '\t')
			i++;
		tln[nwd] = i - tok[nwd];
		nwd++;
	}
}

/* Mes de 3 letras (1-12) ou 0 */
static	int	mes(s)
char	*s;
{
	int	i;

	for (i = 0; i < 12; i++)
		if (strncmp(s, meses + i * 3, 3) == 0)
			return i + 1;
	return 0;
}

static	int	digs(s, n)
char	*s;
int	n;
{
	int	i;

	for (i = 0; i < n; i++)
		if (s[i] < '0' || s[i] > '9')
			return FALSE;
	return n > 0;
}

/* Tamanho em texto (so digitos) para o painel (8 colunas) */
static	VOID	tamanho(d, s, n)
char	*d, *s;
int	n;
{
	int	k;

	if (n <= 8) {
		strncpy(d, s, n);
		d[n] = '\0';
	} else {
		k = n <= 10 ? n - 3 : n - 6;
		if (k > 7)
			k = 7;
		strncpy(d, s, k);
		d[k] = n <= 10 ? 'K' : 'M';
		d[k + 1] = '\0';
	}
}

/* Grava o nome (cortado) no item; dir = TRUE poe "/" na frente */
static	VOID	pnome(e, s, dir)
REM	*e;
char	*s;
int	dir;
{
	int	i, k;
	char	*p;

	p = e->nm;
	if (dir)
		*p++ = '/';
	k = NML - 1 - (dir ? 1 : 0);
	for (i = 0; s[i] && s[i] != '\r' && s[i] != '\n'; i++) {
		if (i == k - 1 && s[i + 1] && s[i + 1] != '\r') {
			*p++ = '~';
			break;
		}
		*p++ = s[i];
	}
	*p = '\0';
}

/* Linha no formato Unix; TRUE se virou item */
static	int	lnunix(s, e)
char	*s;
REM	*e;
{
	int	m, i, a, mo, d, dd, dir, k;
	char	*nm, *q, *p;

	for (i = 3; i < nwd - 3; i++)
		if (tln[i] == 3 && (m = mes(s + tok[i])) != 0
		    && digs(s + tok[i - 1], tln[i - 1]))
			break;
	if (i >= nwd - 3)
		return FALSE;
	nm = s + tok[i + 2] + tln[i + 2];
	if (*nm == ' ')
		nm++;
	if (s[0] == 'l') {			/* link: corta " -> destino" */
		for (q = nm; *q; q++)
			if (q[0] == ' ' && q[1] == '-' && q[2] == '>') {
				*q = '\0';
				break;
			}
	}
	if (strcmp(nm, ".") == 0 || strcmp(nm, "..") == 0 || *nm == '\0')
		return FALSE;
	dir = (s[0] == 'd' || s[0] == 'l');
	pnome(e, nm, dir);
	if (dir)
		strcpy(e->sz, "<DIR>");
	else
		tamanho(e->sz, s + tok[i - 1], tln[i - 1]);
	d = atoi(s + tok[i + 1]);
	q = s + tok[i + 2];
	if (strchr(q, ':') != NULL && q[2] == ':') {
		lcdate(&a, &mo, &dd);
		strncpy(e->hr, q, 5);
		e->hr[5] = '\0';
	} else {				/* ano no lugar da hora */
		a = atoi(q);
		/* ano copiado como texto, alinhado a direita (1.3: com
		   sprintf("%5d") so o ultimo digito aparecia no painel) */
		k = tln[i + 2];
		if (k > 5)
			k = 5;
		p = e->hr;
		for (dd = k; dd < 5; dd++)
			*p++ = ' ';
		for (dd = 0; dd < k; dd++)
			*p++ = q[dd];
		*p = '\0';
	}
	sprintf(e->dt, "%02d/%02d/%02d", d, m, a % 100);
	return TRUE;
}

/* Linha no formato DOS/IIS; TRUE se virou item */
static	int	lndos(s, e)
char	*s;
REM	*e;
{
	char	*q, *nm;
	int	h, dir;

	if (nwd < 4 || s[2] != '-' || s[5] != '-')
		return FALSE;
	nm = s + tok[2] + tln[2];
	while (*nm == ' ')
		nm++;
	dir = strncmp(s + tok[2], "<DIR>", 5) == 0;
	if (!dir && !digs(s + tok[2], tln[2]))
		return FALSE;
	pnome(e, nm, dir);
	if (dir)
		strcpy(e->sz, "<DIR>");
	else
		tamanho(e->sz, s + tok[2], tln[2]);
	sprintf(e->dt, "%c%c/%c%c/%c%c", s[3], s[4], s[0], s[1],
		s[tln[0] - 2], s[tln[0] - 1]);
	q = s + tok[1];
	h = atoi(q);
	if (q[5] == 'P' && h < 12)
		h += 12;
	if (q[5] == 'A' && h == 12)
		h = 0;
	sprintf(e->hr, "%02d:%c%c", h, q[3], q[4]);
	return TRUE;
}

/* Interpreta uma linha do LIST; TRUE se acrescentou um item */
int	lsadd(s)
char	*s;
{
	int	ok;

	words(s);
	if (nwd < 4)
		return FALSE;
	if (s[0] >= '0' && s[0] <= '9')
		ok = lndos(s, &rw);
	else
		ok = lnunix(s, &rw);
	if (!ok)
		return FALSE;
	if (ndir + nfil >= nmax) {
		cheio = TRUE;
		return FALSE;
	}
	if (rw.nm[0] == '/')
		rgrav(ndir++);			/* pastas: do comeco */
	else
		rgrav(nmax - 1 - nfil++);	/* arquivos: do fim  */
	rri = -1;
	return TRUE;
}

/* Item ".." (quando nao esta na raiz) */
VOID	lsup()
{
	temup = TRUE;
}

/* Nada a ordenar (ver o comentario do inicio) */
VOID	lssort()
{
	rri = -1;
}

/* Campo f (0 nome, 1 tamanho, 2 data, 3 hora) do item i do painel */
char	*ftget(i, f)
int	i, f;
{
	int	r;

	if (temup) {
		if (i == 0) {
			strcpy(rr.nm, "/..");
			strcpy(rr.sz, "UP--DIR");
			rr.dt[0] = '\0';
			rr.hr[0] = '\0';
			rri = -2;
			return f == 0 ? rr.nm : (f == 1 ? rr.sz : rr.dt);
		}
		i--;
	}
	if (i < 0 || i >= ndir + nfil)
		return "";
	r = i < ndir ? i : nmax - 1 - (i - ndir);
	if (r != rri) {
		rler(r);
		rri = r;
	}
	if (f == 0)
		return rr.nm;
	if (f == 1)
		return rr.sz;
	if (f == 2)
		return rr.dt;
	return rr.hr;
}

/* Indice do item de nome nm (como no painel), ou 0 */
int	ftfind(nm)
char	*nm;
{
	int	i, n;

	n = lscnt();
	for (i = 0; i < n; i++)
		if (strcmp(ftget(i, 0), nm) == 0)
			return i;
	return 0;
}
