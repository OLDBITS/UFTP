/*
	XFER.C - Etapa 6: selecao de varios arquivos e copia (F5) entre
	os paineis. Painel local -> remoto = upload (STOR); remoto ->
	local = download (RETR). So modo binario.

	Selecao: SPACE/INS marca ou desmarca o item da barra; "+" marca por
	mascara (ex.: *.ROM), "-" desmarca por mascara, "*" inverte. Pastas
	nao sao marcadas (a copia de pastas fica para depois). As marcas
	sao bits: 256 locais e 1024 remotos.

	Copia: pede confirmacao ("Copy NOME to DESTINO? (Y/N)"); se o
	arquivo ja existe no destino, "Overwrite? (Y/N/All)". ESC durante
	a transferencia cancela e o arquivo incompleto e apagado. Nomes
	remotos viram nomes 8.3 do MSX-DOS (maiusculas, "_" no lugar de
	caracteres invalidos).
*/
#include <type.h>
#include <string.h>
#include "myprt.h"
#include "ui.h"
#include "local.h"
#include "menu.h"
#include "ftp.h"

#define NE_ABORT	-106		/* NET.H: cancelado (ESC) */

static	TINY	lmk[32];		/* marcas do painel local  */
static	TINY	rmk[128];		/* marcas do painel remoto */
static	int	nmk[2] = { 0, 0 };	/* quantos marcados (1.1: sem
					   recontar a cada movimento) */
static	unsigned tkb[2] = { 0, 0 };	/* KB marcados (1.2: somados na
					   marcacao, sem percorrer a lista) */
static	unsigned xkb();
static	char	xb[82];			/* mensagens               */
static	char	xd[80];			/* destino                 */
static	char	xn[16];			/* nome 8.3                */
static	char	msk[14] = "*.*";	/* ultima mascara          */
static	char	*ruim = "\"*+,/:;<=>?[]|.\\";	/* invalidos no MSX-DOS */

static	TINY	*mks(rem)
int	rem;
{
	return rem ? rmk : lmk;
}

static	int	xlim(rem)
int	rem;
{
	return rem ? 1024 : 256;
}

/* Nome e pasta do item k */
static	char	*xnom(rem, k)
int	rem, k;
{
	return rem ? ftget(k, 0) : lcname(k);
}

static	int	xdir(rem, k)
int	rem, k;
{
	if (rem)
		return (int)(ftget(k, 0)[0] == '/');
	return lcisdi(k);
}

/* TRUE se o item k esta marcado */
int	xfmrk(rem, k)
int	rem, k;
{
	if (k >= xlim(rem))
		return FALSE;
	return (mks(rem)[k >> 3] & (1 << (k & 7))) != 0;
}

/* Marca ou desmarca o item k (pasta tambem) */
static	VOID	xput(rem, k, on)
int	rem, k, on;
{
	TINY	*m;

	if (k >= xlim(rem))
		return;
	if (on == xfmrk(rem, k))
		return;
	m = mks(rem) + (k >> 3);
	if (on) {
		*m |= (TINY)(1 << (k & 7));
		nmk[rem ? 1 : 0]++;
		tkb[rem ? 1 : 0] += xkb(rem, k);
	} else {
		*m &= (TINY)~(1 << (k & 7));
		nmk[rem ? 1 : 0]--;
		tkb[rem ? 1 : 0] -= xkb(rem, k);
	}
}

/* Mascara e inversao: so arquivos */
static	VOID	xset(rem, k, on)
int	rem, k, on;
{
	if (!xdir(rem, k))
		xput(rem, k, on);
}

/* SPACE/INS: troca a marca do item k. Versao 1.3: pastas tambem podem
   ser marcadas (para o Delete); Copy e Move pulam as pastas. */
VOID	xftog(rem, k)
int	rem, k;
{
	char	*s;

	s = xnom(rem, k);
	if (strcmp(s, rem ? "/.." : "..") != 0)
		xput(rem, k, (int)!xfmrk(rem, k));
}

VOID	xfclr(rem)
int	rem;
{
	int	i;
	TINY	*m;

	m = mks(rem);
	for (i = xlim(rem) / 8; i > 0; i--)
		*m++ = 0;
	nmk[rem ? 1 : 0] = 0;
	tkb[rem ? 1 : 0] = 0;
}

int	xfcnt(rem, n)
int	rem, n;
{
	return nmk[rem ? 1 : 0];
}

/* Tamanho do item k em KB (arredondado para cima) */
static	unsigned xkb(rem, k)
int	rem, k;
{
	unsigned lo, hi;
	char	*s;

	if (rem) {
		s = ftnum(ftget(k, 1), &lo, &hi);
		if (*s == 'K')
			return lo;
		if (*s == 'M')
			return lo * 1024;
	} else
		lcsz(k, &lo, &hi);
	return (hi << 6) + (lo >> 10) + ((lo & 1023) ? 1 : 0);
}

/* Linha de informacao: "3 files, 128K selected"
   Versao 1.2: usa os totais mantidos pelo xset(). Antes percorria a
   lista inteira a cada tecla e lia o tamanho (mapper + numero de 32
   bits) de cada marcado: ficava lento a partir de uns 20 marcados. */
VOID	xfinfo(rem, n, buf)
int	rem, n;
char	*buf;
{
	int	c;

	c = nmk[rem ? 1 : 0];
	sprintf(xb, "%d item%s, %uK selected", c, c == 1 ? "" : "s",
		tkb[rem ? 1 : 0]);
	sprintf(buf, " %-37s", xb);
}

/* ---------- perguntas na linha de comando ---------- */

/* Le um texto (RETURN confirma, ESC cancela: devolve FALSE) */
int	xfask(pr, s, max)
char	*pr, *s;
int	max;
{
	int	k, n;

	n = (int)strlen(s);
	for (;;) {
		strcpy(xb, pr);
		strcat(xb, s);
		strcat(xb, "_");
		msgln(xb);
		k = waitk();
		if (k == K_ESC)
			return FALSE;
		if (k == K_RET)
			return n > 0;
		if (k == K_BS && n > 0)
			s[--n] = '\0';
		else if (k > ' ' && k <= '~' && n < max) {
			s[n++] = (char)k;
			s[n] = '\0';
		}
	}
}

/* Pergunta com Y/N (all = aceita A); devolve 'Y', 'N', 'A' ou 0 (ESC) */
int	xfyn(pr, all)
char	*pr;
int	all;
{
	int	k;

	msgln(pr);
	for (;;) {
		k = waitk();
		if (k >= 'a' && k <= 'z')
			k -= 'a' - 'A';
		if (k == 'Y' || k == 'N' || (all && k == 'A'))
			return k;
		if (k == K_ESC)
			return 0;
	}
}

/* ---------- mascaras ---------- */

static	int	up1(c)
int	c;
{
	return (c >= 'a' && c <= 'z') ? c - 'a' + 'A' : c;
}

/* "*" e "?" como no MSX-DOS, sem diferenca de maiusculas */
static	int	wmat(m, s)
char	*m, *s;
{
	for (; *m; m++, s++) {
		if (*m == '*') {
			for (m++; ; s++) {
				if (wmat(m, s))
					return TRUE;
				if (*s == '\0')
					return FALSE;
			}
		}
		if (*s == '\0')
			return FALSE;
		if (*m != '?' && up1((int)*m) != up1((int)*s))
			return FALSE;
	}
	return (int)(*s == '\0');
}

/* "+" (on) / "-": marca ou desmarca os arquivos que casam com a mascara */
VOID	xfmask(rem, n, on)
int	rem, n, on;
{
	int	k;

	if (!xfask(on ? "Select files (ESC cancels): "
		     : "Unselect files (ESC cancels): ", msk, 12))
		return;
	for (k = 0; k < n; k++)
		if (wmat(msk, xnom(rem, k)) || (strcmp(msk, "*.*") == 0))
			xset(rem, k, on);
}

/* "*": inverte as marcas dos arquivos */
VOID	xfinv(rem, n)
int	rem, n;
{
	int	k;

	for (k = 0; k < n; k++)
		xset(rem, k, (int)!xfmrk(rem, k));
}

/* ---------- copia ---------- */

/* Caractere valido num nome do MSX-DOS (ou "_") */
static	char	dosc(c)
int	c;
{
	c = up1(c);
	if (c < '!' || c > '~' || strchr(ruim, (char)c) != NULL)
		return '_';
	return (char)c;
}

/* Nome remoto -> nome 8.3 do MSX-DOS em xn */
static	VOID	dosnm(s)
char	*s;
{
	char	*p, *e;
	int	i;

	e = NULL;
	for (p = s; *p; p++)
		if (*p == '.')
			e = p;
	p = xn;
	for (i = 0; s[i] && s + i != e && i < 8; i++) {
		*p++ = dosc((int)s[i]);
	}
	if (p == xn)				/* ".hidden": sem nome */
		*p++ = '_';
	if (e != NULL && e[1]) {
		*p++ = '.';
		for (i = 1; e[i] && i <= 3; i++) {
			*p++ = dosc((int)e[i]);
		}
	}
	*p = '\0';
	if (xn[0] == '\0')
		strcpy(xn, "NONAME");
}

/* TRUE se o nome ja existe no painel remoto (sem diferenca de caixa) */
static	int	remex(s, n)
char	*s;
int	n;
{
	int	k, i;
	char	*t;

	for (k = 0; k < n; k++) {
		t = ftget(k, 0);
		for (i = 0; s[i] && up1((int)s[i]) == up1((int)t[i]); i++)
			;
		if (s[i] == '\0' && t[i] == '\0')
			return TRUE;
	}
	return FALSE;
}

/* Mensagem de erro com a resposta do servidor */
static	VOID	xerr(nm, e)
char	*nm;
int	e;
{
	strcpy(xb, nm);
	strcat(xb, ": ");
	strcn(xb, fterr(e), 30);
	if (*ftmsg() != '\0' && e != FE_DISK) {
		strcat(xb, " - ");
		strcn(xb, ftmsg(), 78 - strlen(xb));
	}
	msgln(xb);
}

/* Copia um arquivo; 0 = ok, 1 = pulado, 2 = parar (erro/ESC) */
static	int	cp1(rem, k, nr, all)
int	rem, k, nr;
int	*all;
{
	char	*nm, *ln;
	unsigned lo, hi;
	int	h, e, r;

	nm = xnom(rem, k);
	if (rem) {				/* download */
		dosnm(nm);
		ln = xn;
		if (!*all && lcexis(ln)) {
			sprintf(xb, "%s exists. Overwrite? (Y/N%s)", ln, mnxn > 1 ? "/All" : "");
			r = xfyn(xb, (int)(mnxn > 1));	/* 1.3: All so com varios */
			if (r == 0)
				return 2;
			if (r == 'N')
				return 1;
			if (r == 'A')
				*all = TRUE;
		}
		if (ftsize(nm, &lo, &hi) != 0)	/* sem SIZE: progresso em KB */
			lo = hi = 0;
		h = lcopen(ln, TRUE);
		if (h < 0) {
			sprintf(xb, "Cannot create %s", ln);
			msgln(xb);
			return 2;
		}
		e = ftxfer(FALSE, nm, h, lo, hi);
		lcclos(h);
		if (e != 0)
			lcdel(ln);		/* incompleto */
	} else {				/* upload */
		if (!*all && remex(nm, nr)) {
			sprintf(xb, "%s exists. Overwrite? (Y/N%s)", nm, mnxn > 1 ? "/All" : "");
			r = xfyn(xb, (int)(mnxn > 1));
			if (r == 0)
				return 2;
			if (r == 'N')
				return 1;
			if (r == 'A')
				*all = TRUE;
		}
		lcsz(k, &lo, &hi);
		h = lcopen(nm, FALSE);
		if (h < 0) {
			sprintf(xb, "Cannot open %s", nm);
			msgln(xb);
			return 2;
		}
		e = ftxfer(TRUE, nm, h, lo, hi);
		lcclos(h);
		if (e != 0 && fton())
			ftdele(nm);		/* incompleto no servidor */
	}
	if (e == NE_ABORT) {
		strcpy(xb, "Copy cancelled");
		msgln(xb);
		return 2;
	}
	if (e != 0) {
		xerr(nm, e);
		return 2;
	}
	return 0;
}

/*
	F5: copia os arquivos marcados (ou o item da barra) do painel rem
	(TRUE = remoto) para o outro. ns/nd = itens dos paineis de origem
	e de destino. Devolve o painel a reler: 1 = local, 2 = remoto, 0.
*/
int	xfcopy(rem, cur, ns, nd, mv)
int	rem, cur, ns, nd, mv;
{
	int	c, k, i, ok, all, r;

	r = 0;

	if (!fton()) {
		msgln("Not connected: F2 > Command > Connect to server");
		return 0;
	}
	c = xfcnt(rem, ns);
	if (c > 0)				/* 1.3: so os arquivos marcados */
		for (k = c = 0; k < ns; k++)
			if (xfmrk(rem, k) && !xdir(rem, k))
				c++;
	if ((c == 0 && xfcnt(rem, ns) > 0)
	    || (c == 0 && (ns == 0 || xdir(rem, cur)))) {
		msgln(mv ? "Nothing to move (directories are not moved)"
			 : "Nothing to copy (directories are not copied)");
		return 0;
	}
	if (rem)
		lcpath(xd);
	else
		strncpy(xd, ftpath(), 60);
	xd[60] = '\0';
	/* 1.3: nome e destino cortados em 30 (antes podia passar dos 82
	   caracteres de xb com nome e pasta longos) */
	strcpy(xb, mv ? "Move " : "Copy ");
	if (c == 0)
		strcn(xb, xnom(rem, cur), 30);
	else
		sprintf(xb + 5, "%d files", c);
	strcat(xb, " to ");
	strcn(xb, xd, 30);
	strcat(xb, "? (Y/N)");
	if (xfyn(xb, FALSE) != 'Y') {
		msgln("");
		return 0;
	}
	all = FALSE;
	ok = 0;
	i = 0;
	for (k = 0; k < ns; k++) {
		if (c == 0 ? k != cur : (!xfmrk(rem, k) || xdir(rem, k)))
			continue;
		mnxi = ++i;
		mnxn = c;
		r = cp1(rem, k, nd, &all);
		if (r == 0 && mv) {		/* Move: apaga a origem */
			if ((rem ? ftdele(xnom(rem, k)) : lcdel(xnom(rem, k))) != 0) {
				sprintf(xb, "Copied, but cannot delete %s",
					xnom(rem, k));
				msgln(xb);
				r = 2;
				break;
			}
		}
		if (r == 0)
			ok++;
		if (r == 2)
			break;
		if (!fton())
			break;
	}
	if (r != 2) {
		sprintf(xb, "%d of %d file%s %s", ok, c ? c : 1,
			(c ? c : 1) == 1 ? "" : "s", mv ? "moved" : "copied");
		msgln(xb);
	}
	mnxn = 0;
	xfclr(rem);
	if (mv)
		return 3;			/* Move: os dois paineis */
	return rem ? 1 : 2;
}

/* Ultima mensagem da copia (o painel a mostra de novo depois de reler) */
char	*xfmsg()
{
	return xb;
}
