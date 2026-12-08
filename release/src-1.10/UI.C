/*
	UI.C - Rotinas de tela do UFTP
	SCREEN 0, 80 colunas, MSX2 ou superior.

	- O texto e escrito direto na tabela de nomes da VRAM (ldirvm),
	  sem passar pelo cursor: e rapido e nunca rola a tela.
	- O destaque (barras, logo) usa o atributo de blink do VDP em
	  modo fixo (R#13 = F0h): as posicoes marcadas aparecem na cor de
	  R#12, sem piscar. Rotina BLINK em BLINK.MAC.
	- Blocos, molduras e os outros desenhos de caracteres ficam em
	  FONT.MAC (fntset), para nao depender da fonte da maquina.
	- As teclas F1..F10 sao redefinidas para devolver F1h..FAh.
	- Esquemas de cor (Options > Schema colors): scheme() redefine a
	  paleta dos indices C_PTXT, C_PBAK, C_HTXT e C_HBAK.
*/
#include <type.h>
#include <string.h>
#include "myprt.h"
#include <glib.h>
#include <malloc.h>
#include "ui.h"

#define LINL40	(*(TINY *)0xF3AE)	/* largura da tela em SCREEN 0 */
#define FORCLR	(*(TINY *)0xF3E9)
#define BAKCLR	(*(TINY *)0xF3EA)
#define BDRCLR	(*(TINY *)0xF3EB)
#define CSRSW	(*(TINY *)0xFCA9)	/* 0 = cursor escondido        */
#define TXTNAM	(*(NAT *)0xF3B3)	/* tabela de nomes SCREEN 0    */
#define FNKSTR	((char *)0xF87F)	/* 10 textos de 16 bytes       */
#define BLKTBL	((NAT)0x0800)		/* tabela de blink 80 colunas  */
#define BLKLEN	((NAT)240)		/* 80 x 24 / 8                 */
#define NAMLEN	((NAT)(SCRW * SCRH))

VOID	Blink();

static	TINY	oldwid, oldfg, oldbg, oldbd, oldcsr;
static	char	oldfnk[160];
/* scsave/screst guardam a tela na VRAM livre do SCREEN 0 (1800h-3FFFh
   nao e usada em 80 colunas): sobra 2,1 KB de heap para as listas.
   1800h-2160h: copia da tela; 2200h-31F0h: boas-vindas (FTP.C). */
#define VSAVE	((NAT)0x1800)
char	*mpbuf();			/* MAPPER.MAC: 256 bytes de passagem */

/*
	Esquemas de cor: texto R,G,B e fundo R,G,B (0 a 7).
	Menu = menu, teclas de funcao e barra de selecao (destaque).
	Janela = janela de arquivos, molduras e linha de comando.
*/
static	char	mrgb[NSCHM][6] = {
	{0, 0, 0,  7, 5, 0},		/* preto sobre laranja (padrao) */
	{7, 7, 7,  0, 1, 4},		/* branco sobre azul            */
	{0, 0, 0,  0, 5, 5},		/* preto sobre ciano            */
	{0, 0, 0,  1, 6, 1},		/* preto sobre verde            */
	{7, 7, 7,  5, 0, 0},		/* branco sobre vermelho        */
	{7, 7, 0,  0, 0, 4},		/* amarelo sobre azul           */
	{0, 0, 0,  6, 6, 6}		/* preto sobre cinza            */
};
static	char	*mnam[NSCHM] = {
	"Black on orange", "White on blue", "Black on cyan",
	"Black on green", "White on red", "Yellow on blue",
	"Black on gray"
};
static	char	wrgb[NSCHM][6] = {
	{7, 7, 7,  0, 0, 0},		/* branco sobre preto (padrao)  */
	{1, 7, 0,  0, 0, 0},		/* verde sobre preto            */
	{7, 7, 0,  0, 0, 0},		/* amarelo sobre preto          */
	{7, 5, 0,  0, 0, 0},		/* ambar sobre preto            */
	{0, 7, 7,  0, 0, 4},		/* ciano sobre azul             */
	{7, 7, 7,  0, 1, 4},		/* branco sobre azul            */
	{0, 0, 0,  7, 7, 7}		/* preto sobre branco           */
};
static	char	*wnam[NSCHM] = {
	"White on black", "Green on black", "Yellow on black",
	"Amber on black", "Cyan on blue", "White on blue",
	"Black on white"
};

/* F1..F10 passam a gerar um so caractere: F1h..FAh */
static	VOID	fkinit()
{
	int	i;
	char	*p;

	for (i = 0; i < 160; i++)
		oldfnk[i] = FNKSTR[i];
	for (i = 0; i < 10; i++) {
		p = FNKSTR + i * 16;
		p[0] = (char)(K_F1 + i);
		p[1] = (char)0;
	}
}

static	VOID	fkdone()
{
	int	i;

	for (i = 0; i < 160; i++)
		FNKSTR[i] = oldfnk[i];
}

VOID	scinit()
{
	oldwid = LINL40;
	oldfg  = FORCLR;
	oldbg  = BAKCLR;
	oldbd  = BDRCLR;
	oldcsr = CSRSW;

	ginit();
	LINL40 = (TINY)80;
	screen((TINY)0);
	settxt(C_PTXT, C_PBAK);
	erafnk();
	CSRSW = (TINY)0;
	fntset();
	fkinit();

	filvrm(BLKTBL, BLKLEN, (TINY)0);
	setclr(HI_BAR);
	wrtvdp((TINY)13, (TINY)0xF0);
}

VOID	scdone()
{
	filvrm(BLKTBL, BLKLEN, (TINY)0);
	wrtvdp((TINY)13, (TINY)0);
	fkdone();
	kilbuf();

	LINL40 = oldwid;
	screen((TINY)0);		/* recarrega fonte e paleta */
	color(oldfg, oldbg, oldbd);
	CSRSW = oldcsr;
}

/* Aplica os esquemas m (menu) e w (janela) */
VOID	scheme(m, w)
int	m, w;
{
	char	*a, *b;

	if (m < 0 || m >= NSCHM)
		m = 0;
	if (w < 0 || w >= NSCHM)
		w = 0;
	a = mrgb[m];
	b = wrgb[w];
	setpal(C_HTXT, (int)a[0], (int)a[1], (int)a[2]);
	setpal(C_HBAK, (int)a[3], (int)a[4], (int)a[5]);
	setpal(C_PTXT, (int)b[0], (int)b[1], (int)b[2]);
	setpal(C_PBAK, (int)b[3], (int)b[4], (int)b[5]);
}

char	*scmnam(i)
int	i;
{
	return mnam[i];
}

char	*scwnam(i)
int	i;
{
	return wnam[i];
}

/*
	TRUE se a combinacao deixa a barra de selecao invisivel ou sem
	contraste: fundo do destaque igual (ou quase) ao fundo da janela.
*/
int	scbad(m, w)
int	m, w;
{
	int	d, i;

	d = 0;
	for (i = 3; i < 6; i++) {
		if (mrgb[m][i] > wrgb[w][i])
			d += mrgb[m][i] - wrgb[w][i];
		else
			d += wrgb[w][i] - mrgb[m][i];
	}
	return d < 4;
}

/* Guarda / restaura a tela inteira (nomes e tabela de blink) */
VOID	scsave()
{
	NAT	a;
	TINY	*vbuf;

	vbuf = (TINY *)mpbuf();
	for (a = 0; a < NAMLEN; a += BLKLEN) {	/* 1920 = 8 x 240 */
		ldirmv(vbuf, TXTNAM + a, BLKLEN);
		ldirvm(VSAVE + a, vbuf, BLKLEN);
	}
	ldirmv(vbuf, BLKTBL, BLKLEN);
	ldirvm(VSAVE + NAMLEN, vbuf, BLKLEN);
}

VOID	screst()
{
	NAT	a;
	TINY	*vbuf;

	vbuf = (TINY *)mpbuf();
	for (a = 0; a < NAMLEN; a += BLKLEN) {
		ldirmv(vbuf, VSAVE + a, BLKLEN);
		ldirvm(TXTNAM + a, vbuf, BLKLEN);
	}
	ldirmv(vbuf, VSAVE + NAMLEN, BLKLEN);
	ldirvm(BLKTBL, vbuf, BLKLEN);
}

/* Rola h linhas de w colunas (a partir de x, y) uma linha para cima
   (up = TRUE) ou para baixo, copiando na VRAM: a linha que entra fica
   para quem chamou desenhar. Usado na rolagem dos paineis (versao 1.1:
   redesenhar as 16 linhas com sprintf deixava a rolagem lenta). */
VOID	scrrow(x, y, w, h, up)
int	x, y, w, h, up;
{
	NAT	a;
	int	i;
	TINY	*b;

	b = (TINY *)mpbuf();
	for (i = 0; i < h - 1; i++) {
		if (up)
			a = TXTNAM + (NAT)((y + i + 1) * SCRW + x);
		else
			a = TXTNAM + (NAT)((y + h - 2 - i) * SCRW + x);
		ldirmv(b, a, (NAT)w);
		ldirvm(up ? a - SCRW : a + SCRW, b, (NAT)w);
	}
}

/* Bloco de memoria <-> VRAM (texto de boas-vindas do FTP.C) */
VOID	vrput(a, s, n)
NAT	a;
char	*s;
int	n;
{
	ldirvm(a, (TINY *)s, (NAT)n);
}

VOID	vrget(s, a, n)
char	*s;
NAT	a;
int	n;
{
	ldirmv((TINY *)s, a, (NAT)n);
}

VOID	clrscr()
{
	filvrm(TXTNAM, NAMLEN, (TINY)' ');
	filvrm(BLKTBL, BLKLEN, (TINY)0);
}

/* Muda uma cor da paleta do MSX2 (r, g, b de 0 a 7).  A paleta
   original volta em scdone(), porque screen() a reinicia. */
VOID	setpal(n, r, g, b)
TINY	n;
int	r, g, b;
{
	setplt(n, (NAT)((g << 8) | (r << 4) | b));
}

/* Cores normais do texto e da borda (tela toda) */
VOID	settxt(fg, bg)
TINY	fg, bg;
{
	color(fg, bg, bg);
}

VOID	setclr(c)
TINY	c;
{
	wrtvdp((TINY)12, c);
}

VOID	prtat(x, y, s)
int	x, y;
char	*s;
{
	int	n;

	n = (int)strlen(s);
	if (x + n > SCRW)
		n = SCRW - x;
	if (n > 0)
		ldirvm(TXTNAM + (NAT)(y * SCRW + x), s, (NAT)n);
}

/* Troca por "?" os bytes C0h-CDh (molduras, FONT.MAC) de um nome a exibir */
VOID	nmsafe(s)
char	*s;
{
	for (; *s; s++)
		if (((int)*s & 255) >= 0xC0 && ((int)*s & 255) <= 0xCD)
			*s = '?';
}

/* Como strncat, mas sempre fecha com NUL: a strncat do MSX-C nao fecha
   quando corta o texto, e a sobra do buffer reaparecia na linha de
   progresso e nas mensagens (versao 1.10) */
VOID	strcn(d, s, n)
char	*d, *s;
int	n;
{
	while (*d)
		d++;
	while (n > 0 && *s) {
		*d++ = *s++;
		n--;
	}
	*d = '\0';
}

VOID	prtctr(y, s)
int	y;
char	*s;
{
	prtat((SCRW - (int)strlen(s)) / 2, y, s);
}

VOID	fillch(x, y, n, c)
int	x, y, n;
char	c;
{
	if (n > 0)
		filvrm(TXTNAM + (NAT)(y * SCRW + x), (NAT)n, (TINY)c);
}

VOID	hilite(on, y, x1, x2)
int	on;
int	y, x1, x2;
{
	Blink(on ? (char)0xFF : (char)0x00, y * SCRW + x1, y * SCRW + x2);
}

/* Janela com moldura dupla, interior limpo e sem destaque */
VOID	winbox(x, y, w, h)
int	x, y, w, h;
{
	int	i;

	for (i = 0; i < h; i++) {
		hilite(FALSE, y + i, x, x + w - 1);
		fillch(x, y + i, w, ' ');
		fillch(x, y + i, 1, B_DV);
		fillch(x + w - 1, y + i, 1, B_DV);
	}
	fillch(x, y, w, B_DH);
	fillch(x, y + h - 1, w, B_DH);
	fillch(x, y, 1, B_DTL);
	fillch(x + w - 1, y, 1, B_DTR);
	fillch(x, y + h - 1, 1, B_DBL);
	fillch(x + w - 1, y + h - 1, 1, B_DBR);
}

/* Mensagem na linha de comando */
VOID	msgln(s)
char	*s;
{
	hilite(FALSE, YCMD, 0, SCRW - 1);
	fillch(0, YCMD, SCRW, ' ');
	prtat(1, YCMD, s);
}

int	getkey()
{
	while (!chsns())		/* espera sem desenhar o cursor */
		;
	return (int)chget() & 0xFF;
}
