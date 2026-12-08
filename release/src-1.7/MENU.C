/*
	MENU.C - Barra de menu, teclas de funcao, relogio e dialogos

	Linha 0: "File  Command  Options  Help" a esquerda; no meio
	         "[ONLINE 9m]" (tempo ate o timeout) ou "[OFFLINE]",
	         nas cores da barra; nos 45 s finais "[ONLINE 45s]"
	         pisca. A direita data, hora | UFTP versao; o ":" da hora
	         pisca a cada segundo.
	Linha 23: so 5 teclas. Sem SHIFT: F1-F5; com SHIFT pressionado:
	         F6-F10 (troca ao vivo, lendo a matriz do teclado).
	Os menus e dialogos guardam a tela (scsave) e a devolvem ao fechar
	(screst). O dialogo de conexao e so tela por enquanto (etapas 4-5).
*/
#include <type.h>
#include <string.h>
#include "myprt.h"
#include <msxbios.h>
#include "ui.h"
#include "cfg.h"
#include "menu.h"

/* So o que o MENU.C usa de LOCAL.H e FTP.H: incluir os cabecalhos
   inteiros estoura a tabela de simbolos do CF (versao 1.0) */
VOID	lctime(), lcdate();
int	fton(), ftexpd(), ftleft(), ftlost(), ftwln(), ftbsy();
char	*fthost(), *ftwget();

#define SEPCH	':'			/* separador da hora (pisca) */
#define XONL	36			/* coluna do [ONLINE]        */
#define WONL	12			/* largura: "[ONLINE 99m]"   */
#define AVISO	45			/* segundos finais: pisca    */
#define JIFFY	(*(NAT *)0xFC9E)	/* contador de interrupcoes */
#define NEWKEY6	(*(TINY *)0xFBEB)	/* matriz: linha 6         */
					/* bit 0 = SHIFT (0 = apertado) */
#define NMENU	4

static	char	buf[82];
static	int	mnon = FALSE;	/* barra de menu na tela          */
static	int	sht = -1;	/* SHIFT na ultima atualizacao    */
static	int	lsec = -1;	/* segundo do ultimo relogio      */
static	NAT	jlast = 0;

/* ---------- barra de menu ---------- */

static	char	*mtit[NMENU] = { "File", "Command", "Options", "Help" };
static	int	mx[NMENU] = { 2, 9, 19, 29 };

static	char	*it0[] = {
	"View", "Copy", "Move", "Rename", "Make dir", "Delete",
	"Refresh", "Change drive", "Quit"
};
static	int	ac0[] = {
	A_VIEW, A_COPY, A_MOVE, A_REN, A_MKDIR, A_DEL, A_REFR,
	A_DRIVE, A_QUIT
};
static	char	*it1[] = {
	"Connect to server", "Disconnect from server", "Favorites",
	"Welcome message"
};
static	char	*it2[] = { "Schema colors", "", "" };	/* [1], [2]: Yes/No */
static	char	*welym = "Show welcome message: Yes";
static	char	*welno = "Show welcome message: No ";
static	char	*kepym = "Keep connection alive: Yes";
static	char	*kepno = "Keep connection alive: No ";
static	char	*it3[] = { "Keys", "About UFTP" };

static	char	**mitm[NMENU] = { it0, it1, it2, it3 };
static	int	mni[NMENU] = { 9, 4, 3, 2 };

/* Rotulos das teclas: 0-4 sem SHIFT, 5-9 com SHIFT */
static	char	*fklb[10] = {
	"Help", "Menu", "Make DIR", "Delete", "Copy",
	"Move", "Rename", "View (NI)", "Disconnect", "Quit"
};

/* [ONLINE 9m] / [OFFLINE] nas cores da barra; nos AVISO segundos
   finais, [ONLINE 45s] pisca (cor invertida nos segundos impares) */
static	VOID	mnonl(s)
int	s;
{
	int	t, n, v;
	char	x[WONL + 1];

	t = -1;
	v = FALSE;
	if (!fton())
		strcpy(x, "[OFFLINE]");
	else {
		t = ftleft();
		if (t < 0)
			strcpy(x, "[ONLINE]");
		else if (t > AVISO)
			sprintf(x, "[ONLINE %dm]", (t + 59) / 60);
		else
			sprintf(x, "[ONLINE %ds]", t);
		v = ((t >= 0 && t <= AVISO) || ftbsy()) && (s & 1);
	}
	/* Sem apagar antes (versao 1.0: o espaco em branco por um instante
	   aparecia como "glitch"): o texto ja vai completado com espacos e o
	   destaque vai direto para o estado final */
	n = (int)strlen(x);
	sprintf(buf, "%-12s", x);
	prtat(XONL, YMNU, buf);
	if (v) {
		hilite(FALSE, YMNU, XONL, XONL + n - 1);
		if (n < WONL)
			hilite(TRUE, YMNU, XONL + n, XONL + WONL - 1);
	} else
		hilite(TRUE, YMNU, XONL, XONL + WONL - 1);
}

/* Data e hora a direita da barra de menu */
static	VOID	relog(s)
int	s;
{
	int	a, mo, d, h, m, x;
	char	*ap;

	lcdate(&a, &mo, &d);
	lctime(&h, &m, &x);
	ap = (h < 12) ? "am" : "pm";
	h = h % 12;
	if (h == 0)
		h = 12;
	sprintf(buf, "%02d/%02d/%04d %02d%c%02d%s | UFTP %s",
		d, mo, a, h, (s & 1) ? ' ' : SEPCH, m, ap, UFTPVER);
	prtat(SCRW - 1 - (int)strlen(buf), YMNU, buf);
	mnonl(s);
}

/* Barra de menu; sel >= 0 mostra esse titulo "aberto" (sem destaque) */
static	VOID	mnbar(sel)
int	sel;
{
	int	i;

	fillch(0, YMNU, SCRW, ' ');
	for (i = 0; i < NMENU; i++)
		prtat(mx[i], YMNU, mtit[i]);
	hilite(TRUE, YMNU, 0, SCRW - 1);
	if (sel >= 0)
		hilite(FALSE, YMNU, mx[sel] - 1,
			mx[sel] + (int)strlen(mtit[sel]));
	lsec = -1;
}

/* Teclas de funcao: 5 celulas de 16 colunas */
static	VOID	fkeys(s)
int	s;
{
	int	i, k, x;

	hilite(FALSE, YFKY, 0, SCRW - 1);
	fillch(0, YFKY, SCRW, ' ');
	for (i = 0; i < 5; i++) {
		k = s ? i + 5 : i;
		x = i * 16;
		sprintf(buf, "F%d", k + 1);
		prtat(x, YFKY, buf);
		sprintf(buf, " %-12s", fklb[k]);
		prtat(x + 3, YFKY, buf);
		hilite(TRUE, YFKY, x + 3, x + 15);
	}
}

/* Chamada enquanto se espera uma tecla */
static	VOID	mnidle()
{
	int	s, h, m;

	s = (NEWKEY6 & 1) == 0;
	if (s != sht) {
		sht = s;
		fkeys(s);
	}
	if ((NAT)(JIFFY - jlast) >= (NAT)10) {
		jlast = JIFFY;
		lctime(&h, &m, &s);
		if (s != lsec) {
			lsec = s;
			relog(s);
		}
	}
}

VOID	mndraw()
{
	mnon = TRUE;
	mnbar(-1);
	sht = -1;
	mnidle();
}

int	mnpnl = FALSE;	/* TRUE: waitk devolve 0 no timeout do FTP */

/* TRUE se o SHIFT esta apertado agora (SHIFT + setas: paginas) */
int	mnshft()
{
	return (NEWKEY6 & 1) == 0;
}

int	waitk()
{
	while (!chsns()) {
		if (mnon)
			mnidle();
		if (mnpnl && (ftexpd() || ftlost()))
			return 0;		/* PANEL.C ve se foi timeout ou queda */
	}
	return (int)chget() & 0xFF;
}

int	mnquit()
{
	int	k;

	msgln("Quit UFTP? (Y/N)");
	k = waitk();
	return k == 'y' || k == 'Y';
}

int	mnxi = 0, mnxn = 0;	/* arquivo i de n (XFER.C) */

/* Progresso de transferencia na linha de comando (etapa 6):
   "Downloading NOME 45% 120K 12K/s (ESC cancels)". pct < 0 = tamanho
   desconhecido. Tambem atualiza o relogio e o [ONLINE] piscando. */
VOID	mnxfer(up, nome, k, pct, kbs)
int	up;
char	*nome;
unsigned k;
int	pct;
unsigned kbs;
{
	char	t[12];

	strcpy(buf, up ? "Uploading " : "Downloading ");
	if (mnxn > 1) {				/* "(2/5) " */
		sprintf(t, "(%d/%d) ", mnxi, mnxn);
		strcat(buf, t);
	}
	strncat(buf, nome, 24);
	if (pct >= 0) {
		sprintf(t, " %d", pct);
		strcat(buf, t);
		strcat(buf, "%");
	}
	sprintf(t, " %uK", k);
	strcat(buf, t);
	sprintf(t, " %uK/s", kbs);
	strcat(buf, t);
	strcat(buf, " (ESC cancels)");
	msgln(buf);
	mnidle();
}

/* ---------- janelas ---------- */

int	mdx, mdy, mdw, mdh;		/* janela aberta (tambem CONN.C) */

VOID	dlwin(w, h, tit)
int	w, h;
char	*tit;
{
	mdw = w;
	mdh = h;
	mdx = (SCRW - w) / 2;
	mdy = (SCRH - h) / 2;
	winbox(mdx, mdy, mdw, mdh);
	sprintf(buf, " %s ", tit);
	prtat(mdx + (mdw - (int)strlen(buf)) / 2, mdy, buf);
}

/* Texto na janela: coluna c e linha l relativas */
VOID	dlprt(c, l, s)
int	c, l;
char	*s;
{
	prtat(mdx + c, mdy + l, s);
}

/* Limpa o interior de uma linha da janela */
VOID	dlclr(l)
int	l;
{
	hilite(FALSE, mdy + l, mdx + 1, mdx + mdw - 2);
	fillch(mdx + 1, mdy + l, mdw - 2, ' ');
}

/* Linha de ajuda / aviso no rodape da janela */
VOID	dlhint(s)
char	*s;
{
	dlclr(mdh - 2);
	dlprt((mdw - (int)strlen(s)) / 2, mdh - 2, s);
}

/* Versao 1.2: Help e About nas cores da barra de menu (o destaque, o
   segundo par de cores do modo de 80 colunas). Chamado depois de
   desenhar tudo, porque o dlhint() desliga o destaque da sua linha. */
static	VOID	dlhil()
{
	int	i;

	for (i = 0; i < mdh; i++)
		hilite(TRUE, mdy + i, mdx, mdx + mdw - 1);
}

/* ---------- Help ---------- */

static	char	*hlptx[] = {
	"Up / Down         Move the selection bar",
	"SHIFT+Up/Down     Previous / next page",
	"HOME / CLS        Refresh (re-read the panel)",
	"TAB, Left/Right   Switch panel",
	"RETURN            Enter directory",
	"SPACE / INS       Select / unselect file",
	"+ / -             Select / unselect by mask",
	"*                 Invert selection",
	"",
	"F1/F6  Help / Move            F4/F9   Delete / Disconnect",
	"F2/F7  Menu / Rename          F5/F10  Copy / Quit",
	"F3/F8  Make DIR / View (NI)   ESC     Quit (asks first)",
	"(NI) = not implemented yet",
	"F6-F10 = SHIFT + F1-F5 (hold SHIFT to see them).",
	"Menus: arrows, RETURN chooses, ESC closes."
};

/* Versao 1.2: 62 x 21 (antes 50 x 23). Com 23 linhas a janela comecava
   na linha 0 e o [ONLINE]/[OFFLINE] da barra de menu era redesenhado
   por cima da moldura. O texto fica centralizado na largura. */
VOID	mnhelp()
{
	int	i, n, w, c;

	n = sizeof(hlptx) / sizeof(hlptx[0]);
	for (i = w = 0; i < n; i++)
		if ((int)strlen(hlptx[i]) > w)
			w = (int)strlen(hlptx[i]);
	scsave();
	dlwin(62, n + 4, "Keys");
	c = (62 - w) / 2;
	for (i = 0; i < n; i++)
		dlprt(c, i + 2, hlptx[i]);
	dlhint("Press any key");
	dlhil();
	waitk();
	screst();
}

char	*alloc();			/* malloc.h (so o necessario) */
VOID	free();
int	lsmax();			/* FTPLS.C: itens da lista remota */
int	mpini();			/* MAPPER.MAC */
int	mptot();

/* Maior bloco livre no heap (em passos de 128 bytes) */
static	unsigned memliv()
{
	unsigned n;
	char	*p;

	for (n = 0x7F80; n >= 128; n -= 128) {
		p = alloc(n);
		if (p != NULL) {
			free(p);
			return n;
		}
	}
	return 0;
}

static	VOID	dlabout()
{
	char	*t1, *t2, *t3;
	int	w, x;

	t1 = "FTP client for MSX2 - TCP/IP UNAPI";
	t2 = "Created by Nivardo OldBits - 2026";
	t3 = "UNAPI Standard based Oduvaldo Pavan Jr.";
	/* o bloco de tres linhas e centralizado pelo maior texto (1.7) */
	w = (int)strlen(t1);
	if ((int)strlen(t2) > w)
		w = (int)strlen(t2);
	if ((int)strlen(t3) > w)
		w = (int)strlen(t3);

	scsave();
	dlwin(50, 13, "About UFTP");
	sprintf(buf, "UFTP %s", UFTPVER);
	dlprt((mdw - (int)strlen(buf)) / 2, 2, buf);
	x = (mdw - w) / 2;
	dlprt(x, 4, t1);
	dlprt(x, 5, t2);
	dlprt(x, 6, t3);
	if (tcpnum > 0)
		sprintf(buf, "TCP/IP UNAPI implementations: %d", tcpnum);
	else if (tcpnum == 0)
		strcpy(buf, "No TCP/IP UNAPI implementation");
	else
		strcpy(buf, "No UNAPI installed");
	dlprt((mdw - (int)strlen(buf)) / 2, 7, buf);
	mpini();
	sprintf(buf, "Mapper: %uK  Remote list: %d items",
		mptot() ? (unsigned)mptot() * 16 : 4096, lsmax());
	dlprt((mdw - (int)strlen(buf)) / 2, 8, buf);
	sprintf(buf, "Free memory: %u bytes", memliv());
	dlprt((mdw - (int)strlen(buf)) / 2, 9, buf);
	dlhint("Press any key... ");
	dlhil();
	waitk();
	screst();
}

/* ---------- Welcome message ---------- */

#define WVIS	16			/* linhas visiveis na janela */

static	VOID	wlins(top, n)
int	top, n;
{
	int	i;

	for (i = 0; i < WVIS; i++) {
		dlclr(i + 2);
		if (top + i < n) {
			strncpy(buf, ftwget(top + i), mdw - 4);
			buf[mdw - 4] = '\0';
			dlprt(2, i + 2, buf);
		}
	}
	if (n > WVIS)
		sprintf(buf, "Up/Down: scroll  ESC: close   %d-%d/%d", top + 1,
			top + WVIS > n ? n : top + WVIS, n);
	else
		strcpy(buf, "Press ESC or RETURN");
	dlhint(buf);
}

/* Janela com o banner (220) e a mensagem do login (230) */
VOID	mnwelc()
{
	int	n, top, k;
	char	t[60];

	if (!fton()) {
		msgln("Not connected");
		return;
	}
	n = ftwln();
	if (n == 0) {
		msgln("No welcome message");
		return;
	}
	strcpy(t, "Welcome - ");
	strncat(t, fthost(), 40);
	scsave();
	dlwin(SCRW - 2, WVIS + 4, t);
	top = 0;
	for (;;) {
		wlins(top, n);
		k = waitk();
		if (k == K_UP && top > 0)
			top--;
		else if (k == K_DOWN && top + WVIS < n)
			top++;
		else if (k == K_ESC || k == K_RET || k == 0)
			break;
	}
	screst();
}

/* Options > Show welcome message: troca Yes/No e grava */
static	VOID	welopt()
{
	cfwelc = !cfwelc;
	if (cfsave() != 0)
		msgln("Cannot write UFTP.CFG");
	else
		msgln(cfwelc ? "Welcome message: shown after connecting (saved)"
			: "Welcome message: not shown (saved)");
}

/* Options > Keep connection alive: troca Yes/No e grava */
static	VOID	kepopt()
{
	cfkeep = !cfkeep;
	if (cfsave() != 0)
		msgln("Cannot write UFTP.CFG");
	else
		msgln(cfkeep ? "Keep alive: NOOP every 60 s while idle (saved)"
			: "Keep alive: off (saved)");
}

/* ---------- Options > Schema colors ---------- */

static	VOID	cllin(c, i, sel, foco)
int	c, i, sel, foco;
{
	int	x;

	x = c ? 29 : 3;
	sprintf(buf, "(%c) %-16s", (i == sel) ? '*' : ' ',
		c ? scwnam(i) : scmnam(i));
	dlprt(x, i + 4, buf);
	hilite(FALSE, mdy + i + 4, mdx + x, mdx + x + 20);
	if (foco)
		hilite(TRUE, mdy + i + 4, mdx + x, mdx + x + 20);
}

static	VOID	clall(m, w, col)
int	m, w, col;
{
	int	i;

	for (i = 0; i < NSCHM; i++) {
		cllin(0, i, m, (int)(col == 0 && i == m));
		cllin(1, i, w, (int)(col == 1 && i == w));
	}
	if (scbad(m, w))
		dlhint("Selection bar would not be visible");
	else
		dlhint("Arrows: choose  TAB: column  RETURN: save");
}

static	VOID	dlcolr()
{
	int	m, w, col, k;

	m = cfmenu;
	w = cfwin;
	col = 0;
	scsave();
	dlwin(54, 14, "Thema colors");
	dlprt(3, 2, "Menu, keys and bar");
	dlprt(29, 2, " File window ");
	clall(m, w, col);
	for (;;) {
		k = waitk();
		if (k == K_ESC) {
			scheme(cfmenu, cfwin);
			screst();
			return;
		}
		if (k == K_RET) {
			if (scbad(m, w))
				continue;
			cfmenu = m;
			cfwin = w;
			screst();
			if (cfsave() != 0)
				msgln("Colors applied (cannot write UFTP.CFG)");
			else
				msgln("Colors saved");
			return;
		}
		if (k == K_TAB || k == K_LEFT || k == K_RIGHT)
			col = 1 - col;
		else if (k == K_UP) {
			if (col == 0 && m > 0)
				m--;
			else if (col == 1 && w > 0)
				w--;
		} else if (k == K_DOWN) {
			if (col == 0 && m < NSCHM - 1)
				m++;
			else if (col == 1 && w < NSCHM - 1)
				w++;
		} else
			continue;
		scheme(m, w);
		clall(m, w, col);
	}
}

/* ---------- menus suspensos ---------- */

static	int	mwid(m)
int	m;
{
	int	i, n, w;

	w = 0;
	for (i = 0; i < mni[m]; i++) {
		n = (int)strlen(mitm[m][i]);
		if (n > w)
			w = n;
	}
	return w + 4;
}

static	VOID	mitem(m, i, foco)
int	m, i, foco;
{
	int	x;

	x = mx[m] - 1;
	hilite(foco, 2 + i, x + 1, x + mwid(m) - 2);
}

static	VOID	mdrop(m, i)
int	m, i;
{
	int	j, x;

	x = mx[m] - 1;
	winbox(x, 1, mwid(m), mni[m] + 2);
	for (j = 0; j < mni[m]; j++)
		prtat(x + 2, 2 + j, mitm[m][j]);
	mitem(m, i, TRUE);
}

int	mnpick()
{
	int	m, i, k;

	it2[1] = cfwelc ? welym : welno;
	it2[2] = cfkeep ? kepym : kepno;
	scsave();
	m = 0;
	i = 0;
	for (;;) {
		screst();
		mnbar(m);
		mdrop(m, i);
		for (;;) {
			k = waitk();
			if (k == K_UP || k == K_DOWN) {
				mitem(m, i, FALSE);
				if (k == K_UP)
					i = (i + mni[m] - 1) % mni[m];
				else
					i = (i + 1) % mni[m];
				mitem(m, i, TRUE);
			} else
				break;
		}
		if (k == K_LEFT)
			m = (m + NMENU - 1) % NMENU;
		else if (k == K_RIGHT)
			m = (m + 1) % NMENU;
		else if (k == K_ESC || k == K_F1 + 1) {
			screst();
			mnbar(-1);
			return A_NONE;
		} else if (k == K_RET)
			break;
		else
			continue;
		i = 0;
	}

	screst();
	mnbar(-1);
	if (m == 0)
		return ac0[i];
	if (m == 1) {
		if (i == 0)
			dlconn((FAV *)NULL);
		else if (i == 1)
			pndisc();
		else if (i == 2)
			dlfav();
		else
			mnwelc();
	} else if (m == 2) {
		if (i == 0)
			dlcolr();
		else if (i == 1)
			welopt();
		else
			kepopt();
	}
	else if (i == 0)
		mnhelp();
	else
		dlabout();
	return A_NONE;
}
