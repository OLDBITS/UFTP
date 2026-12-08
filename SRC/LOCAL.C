/*
	LOCAL.C - Arquivos locais pelo MSX-DOS 2 (ou Nextor)

	Chamadas da BDOS (0005h) feitas com callxx(), que passa e devolve
	todos os registradores, inclusive IX (necessario para o FIB).

	  _FFIRST (40h) / _FNEXT (41h)  lista a pasta atual
	  _GETCD  (59h)                 pasta atual
	  _CHDIR  (5Ah)                 muda de pasta
	  _CURDRV (19h) / _SELDSK (0Eh) drive atual / troca de drive
	  _LOGIN  (18h)                 drives validos
	  _ALLOC  (1Bh)                 espaco livre
	  _GDATE  (2Ah) / _GTIME (2Ch)  relogio do MSX2
	  _GENV   (6Bh)                 variavel de ambiente (PROGRAM)
	  _OPEN/_CREATE/_READ/_WRITE/_CLOSE (43h-49h)  UFTP.CFG
*/
#include <type.h>
#include <string.h>
#include "myprt.h"
#include <malloc.h>
#include <bdosfunc.h>
#include "ui.h"
#include "local.h"

#define MAXE	255		/* itens por pasta               */
#define A_DIR	0x10		/* atributo de pasta             */

typedef struct {
	char	 name[13];
	char	 attr;
	unsigned szlo, szhi;	/* tamanho em bytes (32 bits)    */
	unsigned date, time;	/* formato MSX-DOS               */
} ENT;

/*
	Versao 1.0: os itens ficam na mapper, no segmento de transferencia
	(xfseg, UFTP.C) entre 2000h e 35EAh (255 x 22 bytes); so o vetor de
	ordem (idx) fica no heap. ent1() le um item (com cache do ultimo).
*/
#define LBASE	0x2000

extern	int	xfseg;
VOID	mprd(), mpwr();		/* MAPPER.MAC */
char	*mpbuf();

static	char	*idx = NULL;	/* ordem de exibicao (heap, 1 byte cada) */
static	ENT	ea, ec, ed;	/* itens lidos da mapper         */
static	int	eai = -1;	/* indice de ea (-1 = nenhum)    */

static	VOID	ecpy(d, o)
char	*d, *o;
{
	int	i;

	for (i = 0; i < (int)sizeof(ENT); i++)
		d[i] = o[i];
}

/* Le o item i da mapper em *e */
static	ENT	*eget(i, e)
int	i;
ENT	*e;
{
	mprd(xfseg, (unsigned)(LBASE + i * (int)sizeof(ENT)), (int)sizeof(ENT));
	ecpy((char *)e, mpbuf());
	return e;
}

static	ENT	*ent1(i)
int	i;
{
	if (i != eai) {
		eget(i, &ea);
		eai = i;
	}
	return &ea;
}
static	int	nent;
static	int	cheio;
static	FIB	fib;
static	XREG	r;
static	char	cdbuf[65];
static	char	svpath[66];
static	int	svdrv;

/* Chama a BDOS com a funcao c; os outros registradores ja estao em r.
   Devolve o registrador A (codigo de erro, 0 = ok). */
static	int	dos(c)
TINY	c;
{
	r.bc = (r.bc & 0xFF00) | ((unsigned)c & 0xFF);
	callxx((unsigned)BDOS, &r);
	return (int)((r.af >> 8) & 0xFF);
}

/* TRUE se o item x (ja lido) vem antes do item b */
static	int	antes(x, b)
ENT	*x;
int	b;
{
	ENT	*y;
	int	dx, dy;

	y = eget(b, &ed);
	if (strcmp(x->name, "..") == 0)
		return TRUE;
	if (strcmp(y->name, "..") == 0)
		return FALSE;
	dx = (x->attr & A_DIR) != 0;
	dy = (y->attr & A_DIR) != 0;
	if (dx != dy)
		return dx;
	return strcmp(x->name, y->name) < 0;
}

int	lcload()
{
	int	i, j, k, a, g;
	ENT	*e;

	nent = 0;
	cheio = FALSE;
	eai = -1;
	if (idx == NULL) {
		idx = alloc(MAXE);
		if (idx == NULL)
			return 0;
	}

	r.de = (unsigned)"*.*";
	r.bc = (unsigned)A_DIR << 8;		/* B = atributos */
	r.ix = (unsigned)&fib;
	a = dos(_FFIRST);
	while (a == 0) {
		if (strcmp(fib.name, ".") != 0) {
			if (nent >= MAXE) {
				cheio = TRUE;
				break;
			}
			e = &ec;
			strcpy(e->name, fib.name);
			e->attr = fib.attr;
			e->szlo = fib.filesize[0];
			e->szhi = fib.filesize[1];
			e->date = fib.fibdate;
			e->time = fib.fibtime;
			ecpy(mpbuf(), (char *)e);
			mpwr(xfseg, (unsigned)(LBASE + nent * (int)sizeof(ENT)),
				(int)sizeof(ENT));
			nent++;
		}
		r.ix = (unsigned)&fib;
		a = dos(_FNEXT);
	}

	/* ordenacao Shell no vetor de indices: poucas comparacoes, porque
	   cada uma le um item da mapper */
	for (i = 0; i < nent; i++)
		idx[i] = i;
	for (g = nent / 2; g > 0; g /= 2)
		for (i = g; i < nent; i++) {
			k = (int)(idx[i] & 255);
			eget(k, &ec);
			for (j = i; j >= g && antes(&ec, (int)(idx[j - g] & 255)); j -= g)
				idx[j] = idx[j - g];
			idx[j] = k;
		}
	return nent;
}

int	lcfull()
{
	return cheio;
}

/* Nome e tamanho como aparecem no painel */
static	VOID	fmtent(e, nm, sz)
ENT	*e;
char	*nm, *sz;
{
	if (strcmp(e->name, "..") == 0) {
		strcpy(nm, "/..");
		strcpy(sz, "UP--DIR");
	} else if (e->attr & A_DIR) {
		sprintf(nm, "/%s", e->name);
		strcpy(sz, "<DIR>");
	} else {
		strcpy(nm, e->name);
		if (e->szhi == 0)
			sprintf(sz, "%u", e->szlo);
		else if (e->szhi < 1024)
			sprintf(sz, "%uK", e->szhi * 64 + e->szlo / 1024);
		else
			sprintf(sz, "%uM", e->szhi / 16);
	}
}

/* Data dd/mm/aa e hora hh:mm */
static	VOID	fmtdt(e, dt, hr)
ENT	*e;
char	*dt, *hr;
{
	if (e->date == 0) {
		strcpy(dt, "");
		strcpy(hr, "");
		return;
	}
	sprintf(dt, "%02d/%02d/%02d",
		e->date & 31, (e->date >> 5) & 15,
		((e->date >> 9) + 80) % 100);
	sprintf(hr, "%02d:%02d", (e->time >> 11) & 31, (e->time >> 5) & 63);
}

VOID	lcline(k, buf)
int	k;
char	*buf;
{
	ENT	*e;
	char	nm[16], sz[10], dt[10], hr[8];

	e = ent1((int)(idx[k] & 255));
	fmtent(e, nm, sz);
	nmsafe(nm);
	fmtdt(e, dt, hr);
	sprintf(buf, "%-14s%c%8s%c%8s%c%5s",
		nm, B_SV, sz, B_SV, dt, B_SV, hr);
}

VOID	lcinfo(k, buf)
int	k;
char	*buf;
{
	char	nm[16], sz[10];

	fmtent(ent1((int)(idx[k] & 255)), nm, sz);
	nmsafe(nm);
	sprintf(buf, " %-14s%23s", nm, sz);
}

char	*lcname(k)
int	k;
{
	return ent1((int)(idx[k] & 255))->name;
}

int	lcisdi(k)
int	k;
{
	return (ent1((int)(idx[k] & 255))->attr & A_DIR) != 0;
}

int	lcfind(nome)
char	*nome;
{
	int	k;

	for (k = 0; k < nent; k++)
		if (strcmp(ent1((int)(idx[k] & 255))->name, nome) == 0)
			return k;
	return 0;
}

int	lccd(caminho)
char	*caminho;
{
	r.de = (unsigned)caminho;
	return dos(_CHDIR);
}

VOID	lcpath(buf)
char	*buf;
{
	int	d;

	d = dos(_CURDRV);
	r.bc = 0;			/* B = 0: drive atual */
	r.de = (unsigned)cdbuf;
	if (dos(_GETCD) != 0)
		cdbuf[0] = '\0';
	sprintf(buf, "%c:\\%s", 'A' + d, cdbuf);
}

VOID	lcfree(buf)
char	*buf;
{
	int	a;
	unsigned ss, fr, m;

	/* A = setores por cluster, BC = bytes por setor, HL = livres.
	   Calcula em KB por cluster para nao estourar 16 bits
	   (clusters de 64K em particoes FAT16 grandes). */
	r.de = 0;			/* E = 0: drive atual */
	a = dos(_ALLOC);
	ss = r.bc;
	fr = r.hl;
	if (a == 0 || ss < 512) {
		strcpy(buf, "?");
		return;
	}
	m = (ss / 512) * (unsigned)a;	/* clusters em meio-KB */
	if (m == 1)
		sprintf(buf, "%uK", fr / 2);
	else {
		m = m / 2;			/* KB por cluster */
		if (fr <= (unsigned)0xFFFF / m)
			sprintf(buf, "%uK", fr * m);
		else if (m >= 1024)
			sprintf(buf, "%uM", fr * (m / 1024));
		else
			sprintf(buf, "%uM", fr / (1024 / m));
	}
}

unsigned lcdrvs()
{
	dos(_LOGIN);
	return r.hl;
}

int	lcdrv(d)
int	d;
{
	r.de = (unsigned)d;
	dos(_SELDSK);
	return 0;
}

VOID	lcsave()
{
	svdrv = dos(_CURDRV);
	r.bc = 0;
	r.de = (unsigned)cdbuf;
	if (dos(_GETCD) != 0)
		cdbuf[0] = '\0';
	sprintf(svpath, "\\%s", cdbuf);
}

VOID	lcrest()
{
	r.de = (unsigned)svdrv;
	dos(_SELDSK);
	r.de = (unsigned)svpath;
	dos(_CHDIR);
}

/* ---------- relogio ---------- */

VOID	lctime(h, m, s)
int	*h, *m, *s;
{
	dos(_GTIME);
	*h = (int)((r.hl >> 8) & 0xFF);
	*m = (int)(r.hl & 0xFF);
	*s = (int)((r.de >> 8) & 0xFF);
}

VOID	lcdate(y, m, d)
int	*y, *m, *d;
{
	dos(_GDATE);
	*y = (int)r.hl;
	*m = (int)((r.de >> 8) & 0xFF);
	*d = (int)(r.de & 0xFF);
}

/* ---------- ambiente e arquivos ---------- */

/* Le a variavel de ambiente nome em buf (n bytes); 0 = ok */
int	lcenv(nome, buf, n)
char	*nome, *buf;
int	n;
{
	r.hl = (unsigned)nome;
	r.de = (unsigned)buf;
	r.bc = (unsigned)n << 8;		/* B = tamanho */
	buf[0] = '\0';
	return dos(_GENV);
}

/* ---------- arquivos em partes (etapa 6) ---------- */

/* Abre (cria = FALSE, so leitura) ou cria/substitui o arquivo nome.
   Devolve o handle (>= 0) ou -1 */
int	lcopen(nome, cria)
char	*nome;
int	cria;
{
	r.de = (unsigned)nome;
	r.af = cria ? 0 : (unsigned)1 << 8;	/* A = 1: so leitura */
	r.bc = 0;				/* B = 0: substitui  */
	if (dos(cria ? _CREATE : _OPEN) != 0)
		return -1;
	return (int)(r.bc >> 8);
}

VOID	lcclos(h)
int	h;
{
	r.bc = (unsigned)h << 8;
	dos(_CLOSE);
}

/* Apaga o arquivo nome; 0 = ok */
int	lcdel(nome)
char	*nome;
{
	r.de = (unsigned)nome;
	return dos(_DELETE);
}

/* TRUE se o arquivo nome existe na pasta atual */
int	lcexis(nome)
char	*nome;
{
	r.de = (unsigned)nome;
	r.bc = 0;
	r.ix = (unsigned)&fib;
	return (int)(dos(_FFIRST) == 0);
}

/* Tamanho do item k em bytes (32 bits: *lo e *hi) */
VOID	lcsz(k, lo, hi)
int	k;
unsigned *lo, *hi;
{
	*lo = ent1((int)(idx[k] & 255))->szlo;
	*hi = ent1((int)(idx[k] & 255))->szhi;
}
