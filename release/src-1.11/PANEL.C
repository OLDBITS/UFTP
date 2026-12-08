/*
	PANEL.C - Tela principal do UFTP: dois paineis estilo
	Midnight Commander.
	Etapa 3: painel esquerdo com os arquivos reais (LOCAL.C).
	Etapas 4-5: painel direito com o servidor FTP (FTP.C), depois de
	Command > Connect to server.
	Ajustes #1: barra de menu, relogio e teclas em MENU.C; F2 abre o
	menu; F10/ESC pedem confirmacao.

	Linha  0     barra de menu
	Linhas 1-21  paineis (esquerdo: colunas 0-39, direito: 40-79)
	         1   moldura superior com o titulo (caminho)
	         2   cabecalho das colunas
	         3-18 lista de arquivos (16 linhas)
	         19  separador
	         20  informacao do item selecionado
	         21  moldura inferior com o espaco livre
	Linha  22    linha de comando / mensagens
	Linha  23    teclas de funcao

	Colunas dentro do painel (38): Nome 14 | Tamanho 8 | Data 8 | Hora 5
*/
#include <type.h>
#include <string.h>
#include "myprt.h"
#include "ui.h"
#include "local.h"
#include "menu.h"
#include "cfg.h"
#include "ftp.h"
#include "xfer.h"

#define K_INS	0x12		/* INS: marca o item (como SPACE) */

int	opdo();			/* OPS.C: Delete, Make DIR, Rename */
char	*opmsg(), *opsel();

#define PW	40		/* largura de um painel           */
#define PTOP	1		/* linha da moldura superior      */
#define PLST	3		/* primeira linha da lista        */
#define PROWS	16		/* linhas visiveis na lista       */
#define PSEP	19		/* linha do separador             */
#define PINF	20		/* linha de informacao            */
#define PBOT	21		/* linha da moldura inferior      */

/* Colunas dos separadores, relativas ao inicio do painel */
#define SEP1	15
#define SEP2	24
#define SEP3	33

#define PK_LOCAL 0		/* arquivos do MSX (LOCAL.C)      */
#define PK_REMOTE 1		/* servidor FTP (FTP.C)           */

typedef struct {
	int	x;		/* coluna inicial (0 ou 40)      */
	int	kind;		/* PK_LOCAL ou PK_REMOTE           */
	char	path[70];	/* titulo: caminho               */
	char	livre[12];	/* espaco livre (texto)          */
	int	n;		/* numero de itens               */
				/* PK_REMOTE: itens via ftget()    */
	int	top;		/* primeiro item visivel         */
	int	cur;		/* item selecionado              */
} PANEL;

static	PANEL	pn[2];
static	int	act;		/* painel ativo: 0 ou 1 */
static	char	buf[82];

/* ---------- desenho ---------- */

/* Moldura, cabecalho e separador de um painel */
static	VOID	pnfram(p)
PANEL	*p;
{
	int	x, y;

	x = p->x;

	/* moldura superior */
	buf[0] = B_DTL;
	for (y = 1; y < PW - 1; y++)
		buf[y] = B_DH;
	buf[SEP1] = B_DTT;
	buf[SEP2] = B_DTT;
	buf[SEP3] = B_DTT;
	buf[PW - 1] = B_DTR;
	buf[PW] = '\0';
	prtat(x, PTOP, buf);

	/* laterais */
	for (y = PTOP + 1; y < PBOT; y++) {
		fillch(x, y, 1, B_DV);
		fillch(x + PW - 1, y, 1, B_DV);
	}

	/* cabecalho */
	sprintf(buf, "     Name     %c  Size  %c  Date  %c Time",
		B_SV, B_SV, B_SV);
	prtat(x + 1, PLST - 1, buf);

	/* separador */
	buf[0] = B_DVR;
	for (y = 1; y < PW - 1; y++)
		buf[y] = B_SH;
	buf[SEP1] = B_SBT;
	buf[SEP2] = B_SBT;
	buf[SEP3] = B_SBT;
	buf[PW - 1] = B_DVL;
	buf[PW] = '\0';
	prtat(x, PSEP, buf);

	/* moldura inferior */
	buf[0] = B_DBL;
	for (y = 1; y < PW - 1; y++)
		buf[y] = B_DH;
	buf[PW - 1] = B_DBR;
	buf[PW] = '\0';
	prtat(x, PBOT, buf);
	if (p->livre[0]) {
		sprintf(buf, " %s free ", p->livre);
		prtat(x + PW - 2 - (int)strlen(buf), PBOT, buf);
	}
}

/* Titulo (caminho) na moldura superior; destacado se ativo.
   Caminho longo aparece com "..." e o final. */
static	VOID	pntitl(p, ativo)
PANEL	*p;
int	ativo;
{
	int	n, tx;
	char	*s;

	s = p->path;
	n = (int)strlen(s);
	if (n > PW - 6)
		sprintf(buf, " ...%s ", s + n - (PW - 9));
	else
		sprintf(buf, " %s ", s);
	n = (int)strlen(buf);
	tx = p->x + (PW - n) / 2;
	hilite(FALSE, PTOP, p->x, p->x + PW - 1);
	prtat(tx, PTOP, buf);
	hilite(ativo, PTOP, tx, tx + n - 1);
}

static	VOID	pnvazi(s)
char	*s;
{
	sprintf(s, "%-14s%c%8s%c%8s%c%5s",
		"", B_SV, "", B_SV, "", B_SV, "");
}

/* Copia no maximo n caracteres; nome maior termina com "~" */
static	char	nmv[40];

static	VOID	corta(d, s, n)
char	*d, *s;
int	n;
{
	strncpy(d, s, n);
	d[n] = '\0';
	if ((int)strlen(s) > n)
		d[n - 1] = '~';
	nmsafe(d);
}

/* Uma linha da lista (i = 0..PROWS-1) */
static	VOID	pnline(p, i)
PANEL	*p;
int	i;
{
	int	k, i2;
	char	*sz, *dt, *hr;

	k = p->top + i;
	if (k >= p->n)
		pnvazi(buf);
	else if (p->kind == PK_LOCAL)
		lcline(k, buf);
	else {
		/* campos em variaveis antes do sprintf (1.1: com as chamadas
		   de ftget() direto nos argumentos a hora nao aparecia) */
		corta(nmv, ftget(k, 0), 14);
		sz = ftget(k, 1);
		dt = ftget(k, 2);
		hr = ftget(k, 3);
		sprintf(buf, "%-14s%c%8s%c%8s%c%5s",
			nmv, B_SV, sz, B_SV, dt, B_SV, hr);
	}
	if (k < p->n && xfmrk(p->kind, k)) {	/* marca na 1a coluna */
		for (i2 = 13; i2 > 0; i2--)
			buf[i2] = buf[i2 - 1];
		buf[0] = G_MARK;
	}
	prtat(p->x + 1, PLST + i, buf);
}

static	VOID	pnlist(p)
PANEL	*p;
{
	int	i;

	for (i = 0; i < PROWS; i++)
		pnline(p, i);
}

/* Linha de informacao: nome e tamanho do item selecionado */
static	VOID	pninfo(p)
PANEL	*p;
{
	if (p->n == 0)
		sprintf(buf, "%38s", "");
	else if (xfcnt(p->kind, p->n) > 0)
		xfinfo(p->kind, p->n, buf);
	else if (p->kind == PK_LOCAL)
		lcinfo(p->cur, buf);
	else {
		corta(nmv, ftget(p->cur, 0), 28);
		strcpy(buf, " ");
		strcat(buf, nmv);
		while (strlen(buf) < 29)
			strcat(buf, " ");
		sprintf(buf + 29, "%9s", ftget(p->cur, 1));
	}
	prtat(p->x + 1, PINF, buf);
}

/* Barra de selecao */
static	VOID	pnbar(p, on)
PANEL	*p;
int	on;
{
	int	y;

	if (on && p->n == 0)		/* painel vazio: sem barra */
		return;
	y = PLST + p->cur - p->top;
	hilite(on, y, p->x + 1, p->x + PW - 2);
}

static	VOID	pndraw(p, ativo)
PANEL	*p;
int	ativo;
{
	int	i;

	pnfram(p);
	pntitl(p, ativo);
	/* apaga a barra antiga: depois de Delete/Move a lista encolhe e o
	   destaque ficava na linha que nao tem mais item (1.5) */
	for (i = 0; i < PROWS; i++)
		hilite(FALSE, PLST + i, p->x + 1, p->x + PW - 2);
	pnlist(p);
	pninfo(p);
	if (ativo)
		pnbar(p, TRUE);
}

/* Mensagem na linha de comando */
static	VOID	msg(s)
char	*s;
{
	msgln(s);
}

/* Linha de comando com o caminho do painel ativo */
static	VOID	msgpth()
{
	sprintf(buf, "%s>", pn[act].path);
	msg(buf);
}

/* Textos usados em mais de um lugar (o compilador nao junta literais
   iguais; versao 1.11) */
static	char	*nview = "View: not implemented yet";
static	char	*nlost = "Connection lost (server closed the connection)";

/* ---------- dados ---------- */

/* Rele o painel local (pasta atual do MSX-DOS) */
/*
	O espaco livre so e recalculado quando o drive muda: o _ALLOC
	percorre a FAT inteira, o que leva varios segundos numa particao
	FAT16 grande (4 GB), e navegar entre pastas nao muda o valor.
*/
static	char	fdrv = 0;		/* drive do valor em livre[] */

static	VOID	pnrel(p)
PANEL	*p;
{
	p->n = lcload();
	xfclr(FALSE);
	lcpath(p->path);
	if (p->path[0] != fdrv) {
		lcfree(p->livre);
		fdrv = p->path[0];
	}
	p->top = 0;
	p->cur = 0;
}

/* Poe o item k selecionado e visivel */
static	VOID	pnsetc(p, k)
PANEL	*p;
int	k;
{
	p->cur = k;
	if (k >= PROWS)
		p->top = k - PROWS + 1;
	else
		p->top = 0;
}

/* ---------- navegacao ---------- */

static	VOID	pnmove(p, novo)
PANEL	*p;
int	novo;
{
	if (p->n == 0)
		return;
	if (novo < 0)
		novo = 0;
	if (novo >= p->n)
		novo = p->n - 1;
	if (novo == p->cur)
		return;

	pnbar(p, FALSE);
	p->cur = novo;
	if (p->cur == p->top - 1) {		/* uma linha acima: rola */
		p->top--;
		scrrow(p->x + 1, PLST, PW - 2, PROWS, FALSE);
		pnline(p, 0);
	} else if (p->cur == p->top + PROWS) {	/* uma abaixo: rola */
		p->top++;
		scrrow(p->x + 1, PLST, PW - 2, PROWS, TRUE);
		pnline(p, PROWS - 1);
	} else if (p->cur < p->top) {
		p->top = p->cur;
		pnlist(p);
	} else if (p->cur >= p->top + PROWS) {
		p->top = p->cur - PROWS + 1;
		pnlist(p);
	}
	pnbar(p, TRUE);
	pninfo(p);
}

/* SHIFT + cima/baixo: pagina de PROWS linhas (a barra fica na mesma
   linha da tela, como no Midnight Commander) */
static	VOID	pnpage(p, d)
PANEL	*p;
int	d;
{
	int	t, m;

	if (p->n == 0)
		return;
	m = p->n > PROWS ? p->n - PROWS : 0;	/* maior topo possivel */
	t = p->top + d * PROWS;
	if (t < 0)
		t = 0;
	if (t > m)
		t = m;
	pnbar(p, FALSE);
	p->cur += t - p->top;
	if (t == p->top)			/* ja no inicio/fim: vai a ponta */
		p->cur = d < 0 ? 0 : p->n - 1;
	if (p->cur < 0)
		p->cur = 0;
	if (p->cur >= p->n)
		p->cur = p->n - 1;
	if (t != p->top) {
		p->top = t;
		pnlist(p);
	}
	pnbar(p, TRUE);
	pninfo(p);
}

static	VOID	pntroc()
{
	pnbar(&pn[act], FALSE);
	pntitl(&pn[act], FALSE);
	act = 1 - act;
	pntitl(&pn[act], TRUE);
	pnbar(&pn[act], TRUE);
	msgpth();
}

/* RETURN no painel local: entra na pasta (ou sobe com "..") */
static	VOID	pnentr(p)
PANEL	*p;
{
	char	ant[14];
	char	*nm, *s;
	int	sobe;

	if (p->n == 0)
		return;
	nm = lcname(p->cur);
	if (!lcisdi(p->cur)) {
		sprintf(buf, "File %s: F5 copies, SPACE selects", nm);
		msg(buf);
		return;
	}

	/* ao subir, lembra o nome da pasta de onde saiu */
	sobe = (strcmp(nm, "..") == 0);
	ant[0] = '\0';
	if (sobe) {
		s = p->path + strlen(p->path);
		while (s > p->path && s[-1] != '\\')
			s--;
		strncpy(ant, s, 13);
		ant[13] = '\0';
	}

	if (lccd(nm) != 0) {
		msg("Cannot change directory");
		return;
	}
	pnbar(p, FALSE);
	pnrel(p);
	if (sobe && ant[0])
		pnsetc(p, lcfind(ant));
	pndraw(p, TRUE);
	if (lcfull())
		msg("Too many files: showing the first 255");
	else
		msgpth();
}

/* F2 no painel local: troca de drive */
static	VOID	pndrv(p)
PANEL	*p;
{
	int	c, d;
	unsigned m;

	m = lcdrvs();
	msg("Drive letter (ESC cancels): ");
	c = waitk();
	if (c >= 'a' && c <= 'h')
		c = c - 'a' + 'A';
	if (c < 'A' || c > 'H') {
		msgpth();
		return;
	}
	d = c - 'A';
	if ((m & (1 << d)) == 0) {
		msg("Invalid drive");
		return;
	}
	pnbar(p, FALSE);
	sprintf(buf, "Reading drive %c: ...", c);
	msg(buf);
	lcdrv(d);
	pnrel(p);
	pndraw(p, TRUE);
	msgpth();
}

/* ---------- painel remoto ---------- */

/* Mensagem de erro: prefixo, texto do erro e a ultima resposta do
   servidor (montada com strcat: o sprintf do MSX-C falhou com
   chamadas de funcao como argumentos) */
static	VOID	msgerr(pre, e)
char	*pre;
int	e;
{
	strcpy(buf, pre);
	strcn(buf, fterr(e), 40);
	if (*ftmsg() != '\0') {			/* "... - 530 Login incorrect" */
		strcat(buf, " - ");
		strcn(buf, ftmsg(), 78 - strlen(buf));
	}
	msg(buf);
}

/* Painel direito sem conexao */
static	VOID	pnroff(p)
PANEL	*p;
{
	strcpy(p->path, "Not connected");
	p->livre[0] = '\0';
	p->n = 0;
	p->top = 0;
	p->cur = 0;
}

/* Titulo "host:/pasta" (no maximo 69 caracteres: fica o final) */
static	VOID	pnrtit(p)
PANEL	*p;
{
	char	t[200];
	int	n;

	strcpy(t, fthost());
	strcat(t, ":");
	strcn(t, ftpath(), 150);
	n = strlen(t);
	strcpy(p->path, n > 69 ? t + n - 69 : t);
}

/* Le a pasta atual do servidor (LIST); TRUE se deu certo */
static	int	pnrrel(p)
PANEL	*p;
{
	int	n;

	msg("Reading directory... (ESC cancels)");
	n = ftlist();
	p->top = 0;
	p->cur = 0;
	if (n < 0) {
		msgerr("LIST: ", n);
		if (!fton())
			pnroff(p);
		else
			p->n = 0;
		return FALSE;
	}
	p->n = n;
	xfclr(TRUE);
	pnrtit(p);
	return TRUE;
}

/* Desenha o painel direito e mostra a mensagem certa */
static	VOID	pnrfim(p, ok)
PANEL	*p;
int	ok;
{
	pndraw(p, (int)(act == 1));
	if (ok && ftfull()) {
		sprintf(buf, "Only the first %d items are shown (memory)", p->n);
		msg(buf);
	} else if (ok)
		msgpth();
}

/* RETURN no painel remoto: entra na pasta (ou sobe com "..") */
static	VOID	pnrent(p)
PANEL	*p;
{
	char	ant[42];
	char	*nm, *s;
	int	sobe, e;

	if (!fton()) {
		msg("Not connected: F2 > Command > Connect to server");
		return;
	}
	if (p->n == 0)
		return;
	nm = ftget(p->cur, 0);
	if (nm[0] != '/') {
		sprintf(buf, "File %s: F5 copies, SPACE selects", nm);
		msg(buf);
		return;
	}
	sobe = (strcmp(nm, "/..") == 0);
	ant[0] = '\0';
	if (sobe) {				/* volta com a barra na pasta */
		s = ftpath() + strlen(ftpath());
		while (s > ftpath() && s[-1] != '/')
			s--;
		ant[0] = '/';
		strncpy(ant + 1, s, 42 - 2);
		ant[42 - 1] = '\0';
	}
	msg("Changing directory...");
	e = ftcwd(sobe ? ".." : nm + 1);
	if (e < 0) {
		msgerr("CWD: ", e);
		if (!fton()) {
			pnroff(p);
			pnrfim(p, FALSE);
		}
		return;
	}
	pnbar(p, FALSE);
	e = pnrrel(p);
	if (e && sobe && ant[1])
		pnsetc(p, ftfind(ant));
	pnrfim(p, e);
}

/* Command > Connect to server (chamado por MENU.C) */
VOID	pnconn(f)
FAV	*f;
{
	PANEL	*p;
	int	e, c;

	p = &pn[1];
	sprintf(buf, "Connecting to %s:%u... (ESC cancels)", f->host, f->port);
	msg(buf);
	e = ftconn(f);
	if (e != 0) {
		msgerr("Connect: ", e);
		pnroff(p);
		pndraw(p, (int)(act == 1));
		return;
	}
	if (act == 0) {				/* passa para o painel remoto */
		pnbar(&pn[0], FALSE);
		pntitl(&pn[0], FALSE);
		act = 1;
	}
	c = 0;
	if (f->path[0]) {			/* 1.3: pasta inicial (Path) */
		msg("Changing directory...");
		c = ftcwd(f->path);
	}
	e = pnrrel(p);
	pnrfim(p, e);
	if (c < 0 && e) {			/* fica na pasta do login */
		strcpy(buf, "Path ");
		strcn(buf, f->path, 40);
		strcat(buf, ": ");
		strcn(buf, ftmsg(), 78 - strlen(buf));
		msg(buf);
	}
	if (cfwelc && ftwshow())		/* Options > Show welcome */
		mnwelc();
}

/* Command > Disconnect from server */
VOID	pndisc()
{
	if (!fton()) {
		msg("Not connected");
		return;
	}
	ftquit();
	pnroff(&pn[1]);
	pndraw(&pn[1], (int)(act == 1));
	msg("Disconnected");
}

static	VOID	pninit()
{
	PANEL	*p;

	p = &pn[0];
	p->x = 0;
	p->kind = PK_LOCAL;
	pnrel(p);

	p = &pn[1];
	p->x = PW;
	p->kind = PK_REMOTE;
	pnroff(p);

	act = 0;
}

/* Rele o painel q (0 = local, 1 = remoto) depois de uma operacao.
   sel = item para a barra ("" = fica no mesmo lugar, se ainda existir) */
static	VOID	pnrel2(q, sel)
int	q;
char	*sel;
{
	PANEL	*p;
	int	c;

	p = &pn[q];
	c = p->cur;
	if (q == 0)
		pnrel(p);
	else
		pnrrel(p);
	if (*sel)
		c = q == 0 ? lcfind(sel) : ftfind(sel);
	if (c >= p->n)
		c = p->n > 0 ? p->n - 1 : 0;
	pnsetc(p, c);
	pndraw(p, (int)(act == q));
}

/* F5 (mv = FALSE) e F6 Move (mv = TRUE): copia para o outro painel;
   o Move apaga a origem e rele os dois paineis */
static	VOID	pncopy(mv)
int	mv;
{
	PANEL	*p;
	int	r;

	p = &pn[act];
	r = xfcopy(p->kind, p->cur, p->n, pn[1 - act].n, mv);
	if (r == 0)
		return;
	if (r & 1) {
		fdrv = 0;				/* espaco livre mudou: recalcula */
		pnrel2(0, "");
	}
	if (r & 2)
		pnrel2(1, "");
	if ((r & (act + 1)) == 0) {		/* origem nao relida */
		pnlist(p);			/* marcas apagadas */
		pninfo(p);
		pnbar(p, TRUE);
	}
	msg(xfmsg());				/* "3 of 3 files copied" */
}

/* F7 Rename, F3 Make DIR, F4 Delete (OPS.C) no painel ativo */
static	VOID	pnop(a)
int	a;
{
	PANEL	*p;
	int	r;

	p = &pn[act];
	r = opdo(a, p->kind, p->cur, p->n);
	if (r & 1) {
		if (a == A_DEL)
			fdrv = 0;			/* apagou: recalcula o espaco livre */
		pnrel2(0, act == 0 ? opsel() : "");
	}
	if (r & 2)
		pnrel2(1, act == 1 ? opsel() : "");
	if (*opmsg())
		msg(opmsg());
	else
		msgpth();
}

/* SPACE/INS, "+", "-", "*": marcas no painel ativo */
static	VOID	pnmark(p, c)
PANEL	*p;
int	c;
{
	if (p->n == 0 || (p->kind == PK_REMOTE && !fton()))
		return;
	if (c == '+' || c == '-')
		xfmask(p->kind, p->n, (int)(c == '+'));
	else if (c == '*')
		xfinv(p->kind, p->n);
	else {
		xftog(p->kind, p->cur);
		pnline(p, p->cur - p->top);
		pnmove(p, p->cur + 1);
		pnbar(p, TRUE);
		pninfo(p);
		return;
	}
	pnlist(p);
	pninfo(p);
	pnbar(p, TRUE);
	msgpth();
}

/* F9 (SHIFT+F4): Disconnect com confirmacao (o item do menu Command
   desconecta direto) */
static	VOID	pnkdis()
{
	int	k;

	if (!fton()) {
		msg("Not connected");
		return;
	}
	msg("Disconnect? (Y/N)");
	k = waitk();
	if (k == 'y' || k == 'Y')
		pndisc();
	else
		msgpth();
}

/* HOME/CLS e File > Refresh: rele o painel ativo (local ou remoto) e
   mantem a barra no mesmo lugar */
static	VOID	pnrefr(p)
PANEL	*p;
{
	int	c, ok;

	c = p->cur;
	if (p->kind == PK_LOCAL) {
		fdrv = 0;			/* recalcula tambem o espaco livre */
		msg("Reading directory...");
		pnrel2(0, "");
		if (lcfull())
			msg("Too many files: showing the first 255");
		else
			msgpth();
		return;
	}
	if (!fton()) {
		msg("Remote panel: not connected");
		return;
	}
	ok = pnrrel(p);
	if (c >= p->n)
		c = p->n > 0 ? p->n - 1 : 0;
	pnsetc(p, c);
	pnrfim(p, ok);
}

/* Executa uma acao escolhida no menu File */
static	int	pnact(p, a)
PANEL	*p;
int	a;
{
	if (a == A_QUIT) {
		if (mnquit())
			return TRUE;
		msgpth();
		return FALSE;
	}
	if (a == A_DRIVE) {
		if (p->kind == PK_LOCAL)
			pndrv(p);
		else
			msg("Drive: local panel only");
	} else if (a == A_REFR)
		pnrefr(p);
	else if (a == A_COPY || a == A_MOVE)
		pncopy((int)(a == A_MOVE));
	else if (a == A_REN || a == A_MKDIR || a == A_DEL)
		pnop(a);
	else if (a == A_VIEW)
		msg(nview);
	return FALSE;
}

/* Conexao caida durante uma operacao (transferencia, LIST, Delete...): o
   painel remoto ainda mostra a lista velha. Volta ao estado desconectado,
   como o Disconnect (versao 1.11). */
static	VOID	pnchk()
{
	if (fton() || strcmp(pn[1].path, "Not connected") == 0)
		return;
	xfclr(TRUE);
	pnroff(&pn[1]);
	pndraw(&pn[1], (int)(act == 1));
	msg(nlost);
}

VOID	pnloop()
{
	int	c, sair;
	PANEL	*p;

	lcsave();
	pninit();			/* le o disco: a abertura ("Loading...") fica na tela */

	/* as cores so mudam agora, junto com a limpeza: antes (1.6) a logo
	   aparecia invertida durante a leitura do disco */
	settxt(C_PTXT, C_PBAK);
	setclr(HI_BAR);
	clrscr();
	mndraw();
	pndraw(&pn[0], TRUE);
	pndraw(&pn[1], FALSE);
	if (lcfull())
		msg("Too many files: showing the first 255");
	else
		msgpth();

	for (;;) {
		pnchk();
		p = &pn[act];
		mnpnl = TRUE;			/* waitk pode devolver 0 (timeout) */
		c = waitk();
		mnpnl = FALSE;
		sair = FALSE;
		if (c == K_UP || c == K_DOWN) {
			if (mnshft())			/* SHIFT: pagina */
				pnpage(p, c == K_UP ? -1 : 1);
			else
				pnmove(p, p->cur + (c == K_UP ? -1 : 1));
		}
		else if (c == K_HOME || c == K_CLS)
			pnrefr(p);
		else if (c == K_TAB || c == K_LEFT || c == K_RIGHT)
			pntroc();
		else if (c == K_RET) {
			if (p->kind == PK_LOCAL)
				pnentr(p);
			else
				pnrent(p);
		} else if (c == 0) {		/* timeout ou conexao caiu */
			if (fton()) {
				sprintf(buf,
				  "Disconnected after %d minutes without activity",
				  fttmo());
				ftquit();
			} else
				strcpy(buf, nlost);
			pnroff(&pn[1]);
			pndraw(&pn[1], (int)(act == 1));
			msg(buf);
		} else if (c == ' ' || c == K_INS || c == '+' || c == '-'
		    || c == '*')
			pnmark(p, c);
		else if (c == K_F1 + 4 || c == K_F1 + 5)	/* F5 Copy, F6 Move */
			pncopy((int)(c == K_F1 + 5));
		else if (c == K_F1 + 6)
			pnop(A_REN);
		else if (c == K_F1 + 2)			/* F3 Make DIR */
			pnop(A_MKDIR);
		else if (c == K_F1 + 3)			/* F4 Delete */
			pnop(A_DEL);
		else if (c == K_F1 + 8)			/* F9 Disconnect */
			pnkdis();
		else if (c == K_F1)
			mnhelp();
		else if (c == K_F1 + 1)
			sair = pnact(p, mnpick());
		else if (c == K_F10 || c == K_ESC) {
			sair = mnquit();
			if (!sair)
				msgpth();
		} else if (c == K_F1 + 7)		/* F8 View (NI) */
			msg(nview);
		if (sair)
			break;
	}
	ftquit();
	lcrest();
}
