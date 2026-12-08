/*
	UI.H - Interface das rotinas de tela do UFTP
	Tela: SCREEN 0, 80 colunas x 24 linhas (MSX2 ou superior)
	Coordenadas sempre a partir de 0 (coluna x, linha y).
	O texto e escrito direto na VRAM (sem cursor, sem rolar a tela).
	Modulos que usam UI.H nao precisam incluir GLIB.H/MSXBIOS.H.
*/
#define SCRW	80
#define SCRH	24

#define UFTPVER	"1.11"		/* versao: barra de menu e abertura   */

/* Linhas fixas da tela principal */
#define YMNU	0		/* barra de menu                      */
#define YCMD	22		/* linha de comando / mensagens       */
#define YFKY	23		/* teclas de funcao                   */

/*
	Cores. Em 80 colunas so ha dois pares de cores na tela:
	o normal (R#7) e o de destaque (atributo blink, R#12).
	Os quatro indices abaixo tem a paleta redefinida por scheme().
*/
#define C_PTXT	((TINY)15)	/* texto da janela de arquivos        */
#define C_PBAK	((TINY)1)	/* fundo da janela (e borda da tela)  */
#define C_HTXT	((TINY)14)	/* texto do destaque (menu, barra)    */
#define C_HBAK	((TINY)13)	/* fundo do destaque                  */

#define HI_BAR	((TINY)0xED)	/* destaque: C_HTXT sobre C_HBAK      */
#define HI_LOGO	((TINY)0xD1)	/* abertura: C_HBAK sobre C_PBAK      */

#define NSCHM	7		/* esquemas de cor (menu e janela)    */

/* Caracteres de bloco (FONT.MAC) */
#define G_FULL	((char)0xDB)
#define G_LOW	((char)0xDC)
#define G_HIGH	((char)0xDF)
#define G_MARK	((char)0xCE)	/* item marcado (FONT.MAC)       */

/* Molduras (FONT.MAC, codigos C0h a CDh) */
#define B_DH	((char)0xC0)	/* dupla horizontal                    */
#define B_DV	((char)0xC1)	/* dupla vertical                      */
#define B_DTL	((char)0xC2)	/* canto superior esquerdo duplo       */
#define B_DTR	((char)0xC3)	/* canto superior direito duplo        */
#define B_DBL	((char)0xC4)	/* canto inferior esquerdo duplo       */
#define B_DBR	((char)0xC5)	/* canto inferior direito duplo        */
#define B_DTT	((char)0xC6)	/* dupla horizontal com descida simples*/
#define B_DBT	((char)0xC7)	/* dupla horizontal com subida simples */
#define B_SV	((char)0xC8)	/* simples vertical                    */
#define B_DVR	((char)0xC9)	/* dupla vertical com saida a direita  */
#define B_DVL	((char)0xCA)	/* dupla vertical com saida a esquerda */
#define B_SH	((char)0xCB)	/* simples horizontal                  */
#define B_SX	((char)0xCC)	/* cruzamento simples                  */
#define B_SBT	((char)0xCD)	/* simples horizontal com subida       */

/* Teclas (CHGET) */
#define K_UP	0x1E
#define K_DOWN	0x1F
#define K_LEFT	0x1D
#define K_RIGHT	0x1C
#define K_HOME	0x0B
#define K_CLS	0x0C		/* SHIFT+HOME (a tecla HOME/CLS) */
#define K_TAB	0x09
#define K_RET	0x0D
#define K_ESC	0x1B
#define K_BS	0x08
#define K_DEL	0x7F
#define K_F1	0xF1		/* F1..F10 = F1h..FAh (ver fkinit) */
#define K_F10	0xFA

VOID	scinit();	/* entra no modo de tela do UFTP          */
VOID	scdone();	/* restaura a tela do MSX-DOS             */
VOID	scheme();	/* scheme(menu, janela): esquema de cores */
char	*scmnam();	/* scmnam(i): nome do esquema do menu     */
char	*scwnam();	/* scwnam(i): nome do esquema da janela   */
int	scbad();	/* scbad(m, w): TRUE se a barra some      */
VOID	scsave();	/* guarda a tela inteira (texto + blink)  */
VOID	screst();	/* volta a tela guardada                  */
VOID	scrrow();	/* scrrow(x, y, w, h, up): rola linhas (VRAM)   */
VOID	vrput();	/* vrput(vram, buf, n): RAM -> VRAM       */
VOID	vrget();	/* vrget(buf, vram, n): VRAM -> RAM       */
VOID	settxt();	/* settxt(frente, fundo): cores normais  */
VOID	setclr();	/* setclr(cor): cor do destaque (HI_...)  */
VOID	clrscr();	/* limpa a tela e todos os destaques      */
VOID	setpal();	/* setpal(cor, r, g, b): paleta (0-7)    */
VOID	prtat();	/* prtat(x, y, s): escreve texto          */
VOID	prtctr();	/* prtctr(y, s): escreve centralizado     */
VOID	strcn();	/* strcn(d, s, n): como strncat, sempre com NUL */
VOID	nmsafe();	/* nmsafe(s): bytes de moldura viram "?"  */
VOID	fillch();	/* fillch(x, y, n, c): repete caractere   */
VOID	hilite();	/* hilite(on, y, x1, x2): destaque        */
VOID	winbox();		/* winbox(x, y, w, h): janela com moldura    */
VOID	msgln();	/* msgln(s): texto na linha de comando    */
int	getkey();	/* espera e devolve uma tecla (0..255)    */
VOID	fntset();	/* FONT.MAC: grava os desenhos na VRAM    */

VOID	splash();	/* splash(ntcp): tela de abertura         */
VOID	pnloop();	/* pnloop(): tela dos paineis             */
VOID	pnconn();	/* pnconn(&fav): conecta (MENU.C)         */
VOID	pndisc();	/* desconecta (MENU.C)                    */

extern	int	tcpnum;	/* implementacoes TCP/IP UNAPI (UFTP.C)   */
