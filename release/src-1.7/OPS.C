/*
	OPS.C - Etapa 7 (versao 1.3): operacoes sobre arquivos e pastas
	no painel ativo (local ou remoto).

	  F4 Delete   apaga o item da barra ou os marcados; pasta e apagada
	              com tudo dentro (decisao do usuario). Uma confirmacao
	              para o lote. ESC entre um item e outro cancela.
	              Local: _DELETE; remoto: DELE e RMD.
	  F3 Make DIR cria pasta: local _CREATE com atributo de pasta;
	              remoto MKD.
	  F7 Rename   novo nome no mesmo painel: local _RENAME; remoto
	              RNFR/RNTO.
	  (F6 Move fica no XFER.C: copia para o outro painel e apaga a
	  origem.)

	Pasta remota com conteudo: CWD nela, LIST, DELE dos arquivos, entra
	na primeira subpasta (recursivo) e repete o LIST ate nao sobrar
	nada; depois CDUP e RMD. A lista remota e uma so (FTPLS.C), por
	isso os nomes das pastas marcadas sao guardados antes no segmento
	de transferencia (xfseg, 0000h, 64 bytes cada).
	Pasta local: _FFIRST na pasta, apaga o primeiro item (ou entra se
	for pasta), repete; depois sobe e apaga a pasta vazia.
	Em caso de erro volta para a pasta inicial.
*/
#include <type.h>
#include <string.h>
#include "myprt.h"
#include <bdosfunc.h>
#include "ui.h"
#include "local.h"
#include "menu.h"
#include "ftp.h"
#include "xfer.h"

int	ntesc();			/* NET.C: TRUE se ESC foi apertado */
VOID	mprd(), mpwr();			/* MAPPER.MAC */
char	*mpbuf();
extern	int	xfseg;			/* UFTP.C */

#define MAXLV	16		/* niveis de pastas no maximo        */
#define DIRB	0x0000		/* nomes das pastas remotas marcadas */
#define DIRS	64		/* bytes por nome                    */
#define DIRN	128		/* pastas marcadas no maximo         */
#define NMR	40		/* nome remoto (FTPLS.C: NML)        */
#define A_ALL	0x16		/* oculto + sistema + pasta          */
#define A_DIR	0x10

static	char	ob[82];		/* mensagem final                    */
static	char	osel[NMR + 2];	/* item para a barra depois de reler */
static	char	onm[NMR + 2];	/* nome digitado / lido              */
static	char	oold[NMR + 2];	/* nome antigo (Rename)              */
static	char	opth[130];	/* pasta inicial (volta se der erro) */
static	int	ndel;		/* itens apagados                    */
static	XREG	r;
static	FIB	fib;

static	int	opdos(c)
TINY	c;
{
	r.bc = (r.bc & 0xFF00) | ((unsigned)c & 0xFF);
	callxx((unsigned)BDOS, &r);
	return (int)((r.af >> 8) & 0xFF);
}

/* Nome do MSX-DOS em maiusculas (o MSX-DOS grava assim) */
static	VOID	upper(s)
char	*s;
{
	for (; *s; s++)
		if (*s >= 'a' && *s <= 'z')
			*s = (char)(*s - 'a' + 'A');
}

/* "Deleting NOME..." */
static	VOID	odel(nm)
char	*nm;
{
	strcpy(ob, "Deleting ");
	strcat(ob, nm);
	strcat(ob, "...");
	msgln(ob);
}

/* Erro remoto em ob, com a resposta do servidor */
static	VOID	rerr(nm, e)
char	*nm;
int	e;
{
	strcpy(ob, nm);
	strcat(ob, ": ");
	strncat(ob, fterr(e), 30);
	if (*ftmsg() != '\0') {
		strcat(ob, " - ");
		strncat(ob, ftmsg(), 78 - strlen(ob));
	}
}

static	VOID	lerr(pre, nm)
char	*pre, *nm;
{
	strcpy(ob, pre);
	strcat(ob, nm);
}

/* ---------- Delete local ---------- */

/* Apaga a pasta nm (na pasta atual) com tudo dentro.
   0 = ok, 1 = ESC, -1 = erro (texto em ob) */
static	int	ldir(nm, lv)
char	*nm;
int	lv;
{
	char	sb[14];
	int	a;

	if (lv > MAXLV) {
		strcpy(ob, "Too many directory levels");
		return -1;
	}
	if (lccd(nm) != 0) {
		lerr("Cannot enter ", nm);
		return -1;
	}
	for (;;) {
		if (ntesc())
			return 1;
		r.de = (unsigned)"*.*";
		r.bc = (unsigned)A_ALL << 8;		/* B = atributos */
		r.ix = (unsigned)&fib;
		a = opdos(_FFIRST);
		while (a == 0 && fib.name[0] == '.') {	/* "." e ".." */
			r.ix = (unsigned)&fib;
			a = opdos(_FNEXT);
		}
		if (a != 0)
			break;				/* pasta vazia */
		strcpy(sb, fib.name);
		if (((int)fib.attr & A_DIR) != 0) {
			a = ldir(sb, lv + 1);
			if (a != 0)
				return a;
		} else {
			odel(sb);
			if (lcdel(sb) != 0) {
				lerr("Cannot delete ", sb);
				return -1;
			}
			ndel++;
		}
	}
	lccd("..");
	odel(nm);
	if (lcdel(nm) != 0) {
		lerr("Cannot delete ", nm);
		return -1;
	}
	ndel++;
	return 0;
}

/* ---------- Delete remoto ---------- */

/* Um comando (DELE ou RMD); 0 = ok, -1 = erro */
static	int	rone(v, nm)
char	*v, *nm;
{
	int	c;

	odel(nm);
	c = ftop(v, nm);
	if (c == 250) {
		ndel++;
		return 0;
	}
	rerr(nm, c < 0 ? c : FE_REPLY);
	return -1;
}

/* Apaga a pasta remota nm (na pasta atual) com tudo dentro */
static	int	rdir(nm, lv)
char	*nm;
int	lv;
{
	char	sb[NMR + 2];
	char	*t;
	int	n, k, s, e;

	if (lv > MAXLV) {
		strcpy(ob, "Too many directory levels");
		return -1;
	}
	e = ftcwd(nm);
	if (e < 0) {
		rerr(nm, e);
		return -1;
	}
	for (;;) {
		n = ftlist();
		if (n < 0) {
			rerr(nm, n);
			return -1;
		}
		s = -1;
		for (k = 0; k < n; k++) {
			if (ntesc())
				return 1;
			t = ftget(k, 0);
			if (t[0] == '/') {		/* pasta */
				if (s < 0 && strcmp(t, "/..") != 0)
					s = k;
				continue;
			}
			strcpy(sb, t);
			if (rone("DELE", sb) != 0)
				return -1;
		}
		if (s >= 0) {
			strcpy(sb, ftget(s, 0) + 1);
			e = rdir(sb, lv + 1);
			if (e != 0)
				return e;
		} else if (!ftfull())
			break;			/* vazia (a lista coube inteira) */
	}
	e = ftcwd("..");
	if (e < 0) {
		rerr(nm, e);
		return -1;
	}
	return rone("RMD", nm);
}

/* TRUE se o item k entra na operacao (marcado, ou a barra sem marcas) */
static	int	osel1(rem, k, c, cur)
int	rem, k, c, cur;
{
	return c == 0 ? k == cur : xfmrk(rem, k);
}

static	int	odir(rem, k)
int	rem, k;
{
	if (rem)
		return (int)(ftget(k, 0)[0] == '/');
	return lcisdi(k);
}

static	char	*onom(rem, k)
int	rem, k;
{
	char	*s;

	if (!rem)
		return lcname(k);
	s = ftget(k, 0);
	return s[0] == '/' ? s + 1 : s;
}

/* Delete local: percorre a lista e apaga os itens (devolve 0/1/-1) */
static	int	dloc(cur, n, c)
int	cur, n, c;
{
	int	k, e;

	e = 0;
	lcpath(opth);
	for (k = 0; k < n && e == 0; k++) {
		if (!osel1(0, k, c, cur))
			continue;
		if (ntesc()) {
			e = 1;
			break;
		}
		strcpy(onm, lcname(k));
		if (lcisdi(k))
			e = ldir(onm, 0);
		else {
			odel(onm);
			if (lcdel(onm) != 0) {
				lerr("Cannot delete ", onm);
				e = -1;
			} else
				ndel++;
		}
	}
	lccd(opth);
	return e;
}

/* Delete remoto: arquivos e depois as pastas (devolve 0/1/-1) */
static	int	drem(cur, n, c)
int	cur, n, c;
{
	int	k, e, i, nd;

	e = 0;
	strncpy(opth, ftpath(), 129);
	opth[129] = '\0';
	/* 1) arquivos, com a lista atual */
	for (k = 0; k < n && e == 0; k++) {
		if (ntesc()) {
			e = 1;
			break;
		}
		if (!osel1(1, k, c, cur) || odir(1, k))
			continue;
		strcpy(onm, ftget(k, 0));
		e = rone("DELE", onm);
	}
	/* 2) nomes das pastas para o segmento: o LIST das subpastas
	   troca a lista */
	nd = 0;
	for (k = 0; k < n && e == 0; k++) {
		if (!osel1(1, k, c, cur) || !odir(1, k)
		    || strcmp(onom(1, k), "..") == 0)
			continue;
		if (nd >= DIRN)
			break;
		strcpy(mpbuf(), onom(1, k));
		mpwr(xfseg, (unsigned)(DIRB + nd * DIRS), NMR);
		nd++;
	}
	for (i = 0; i < nd && e == 0; i++) {
		mprd(xfseg, (unsigned)(DIRB + i * DIRS), NMR);
		strcpy(onm, mpbuf());
		e = rdir(onm, 0);
	}
	if (e != 0 && fton() && strcmp(ftpath(), opth) != 0)
		ftcwd(opth);		/* volta para a pasta inicial */
	return e;
}

/* F4: devolve o painel a reler (1 = local, 2 = remoto, 0 = nenhum) */
static	int	opdel(rem, cur, n)
int	rem, cur, n;
{
	int	c, d, e;

	c = xfcnt(rem, n);
	if (n == 0 || (c == 0 && strcmp(onom(rem, cur), "..") == 0)) {
		strcpy(ob, "Nothing to delete");
		return 0;
	}
	if (c == 0) {
		d = odir(rem, cur);
		strncpy(onm, onom(rem, cur), 36);	/* cabe na linha */
		onm[36] = '\0';
		if (d)
			sprintf(ob, "Delete dir %s with all contents? (Y/N)", onm);
		else
			sprintf(ob, "Delete %s? (Y/N)", onm);
	} else
		sprintf(ob, "Delete %d selected item%s (directories with contents)? (Y/N)",
			c, c == 1 ? "" : "s");
	if (xfyn(ob, FALSE) != 'Y') {
		ob[0] = '\0';
		return 0;
	}
	ndel = 0;
	e = 0;
	if (!rem)
	e = dloc(cur, n, c);
	else
	e = drem(cur, n, c);
	if (e == 1)
	strcpy(ob, "Delete cancelled");
	if (e == 0)
	sprintf(ob, "%d item%s deleted", ndel, ndel == 1 ? "" : "s");
	xfclr(rem);
	return rem ? 2 : 1;
}

/* ---------- Make DIR ---------- */

static	int	opmkd(rem)
int	rem;
{
	int	c;

	onm[0] = '\0';
	if (!xfask("Make directory (ESC cancels): ", onm, rem ? NMR - 2 : 12)) {
	ob[0] = '\0';
	return 0;
	}
	if (!rem) {
	upper(onm);
	r.de = (unsigned)onm;
	r.af = 0;
	r.bc = (unsigned)0x90 << 8;	/* B: pasta + "criar novo" */
	if (opdos(_CREATE) != 0) {
		lerr("Cannot create directory ", onm);
		return 0;
	}
	if (((r.bc >> 8) & 0xFF) != 0xFF)	/* se veio handle, fecha */
		lcclos((int)(r.bc >> 8));
	strcpy(osel, onm);
	lerr("Directory created: ", onm);
	return 1;
	}
	c = ftop("MKD", onm);
	if (c != 257) {
	rerr(onm, c < 0 ? c : FE_REPLY);
	return c < 0 ? 2 : 0;
	}
	strcpy(osel, "/");
	strcat(osel, onm);
	lerr("Directory created: ", onm);
	return 2;
}

/* ---------- Rename ---------- */

static	int	opren(rem, cur, n)
int	rem, cur, n;
{
	int	c, d;

	if (n == 0 || strcmp(onom(rem, cur), "..") == 0) {
	strcpy(ob, "Nothing to rename");
	return 0;
	}
	d = odir(rem, cur);
	strncpy(oold, onom(rem, cur), NMR);
	oold[NMR] = '\0';
	strcpy(onm, oold);
	if (!xfask("Rename to (ESC cancels): ", onm, rem ? NMR - 2 : 12)
	    || strcmp(onm, oold) == 0) {
	ob[0] = '\0';
	return 0;
	}
	if (!rem) {
	upper(onm);
	r.de = (unsigned)oold;
	r.hl = (unsigned)onm;
	if (opdos(_RENAME) != 0) {
		lerr("Cannot rename ", oold);
		return 0;
	}
	strcpy(osel, onm);
	lerr("Renamed to ", onm);
	return 1;
	}
	c = ftop("RNFR", oold);
	if (c == 350)
	c = ftop("RNTO", onm);
	if (c != 250) {
	rerr(oold, c < 0 ? c : FE_REPLY);
	return c < 0 ? 2 : 0;
	}
	strcpy(osel, d ? "/" : "");
	strcat(osel, onm);
	lerr("Renamed to ", onm);
	return 2;
}

/*
	Entrada unica (PANEL.C): a = A_DEL, A_MKDIR ou A_REN no painel rem
	(TRUE = remoto). Devolve o painel a reler (1 = local, 2 = remoto).
	opmsg(): mensagem para depois de reler; opsel(): item para a barra
	("" = fica onde estava).
*/
int	opdo(a, rem, cur, n)
int	a, rem, cur, n;
{
	osel[0] = '\0';
	ob[0] = '\0';
	if (rem && !fton()) {
	strcpy(ob, "Not connected: F2 > Command > Connect to server");
	return 0;
	}
	if (a == A_DEL)
	return opdel(rem, cur, n);
	if (a == A_MKDIR)
	return opmkd(rem);
	return opren(rem, cur, n);
}

char	*opmsg()
{
	return ob;
}

char	*opsel()
{
	return osel;
}
