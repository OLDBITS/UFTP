/*
	MENU.H - Barra de menu, teclas de funcao, relogio e dialogos
*/

/* Acoes devolvidas por mnpick() (menu File); as outras opcoes do
   menu sao tratadas dentro de MENU.C e devolvem A_NONE */
#define A_NONE	0
#define A_VIEW	1
#define A_EDIT	2
#define A_COPY	3
#define A_MOVE	4		/* Move (F6): copia e apaga a origem */
#define A_MKDIR	5
#define A_DEL	6
#define A_DRIVE	7
#define A_QUIT	8
#define A_REN	9		/* Rename (F7), versao 1.3 */
#define A_REFR	10		/* Refresh (HOME/CLS), versao 1.7 */

VOID	mndraw();	/* desenha a barra de menu e as teclas           */
int	mnshft();	/* TRUE se o SHIFT esta apertado               */
int	waitk();	/* espera uma tecla atualizando relogio e SHIFT  */
int	mnpick();	/* F2: abre a barra de menu; devolve uma acao A_ */
VOID	mnhelp();	/* janela com as teclas (F1, Help > Keys)        */
int	mnquit();	/* "Quit UFTP? (Y/N)": TRUE = sair               */
VOID	mnwelc();	/* janela com a mensagem de boas-vindas          */
VOID	mnxfer();	/* mnxfer(up, nome, kb, pct, kbs): progresso     */
extern	int	mnxi, mnxn;	/* arquivo i de n no progresso */

extern	int	mnpnl;	/* TRUE: waitk() devolve 0 quando o FTP expira */

/* Janelas (MENU.C), usadas tambem pelo CONN.C */
VOID	dlwin();	/* dlwin(largura, altura, titulo): janela no meio */
VOID	dlprt();	/* dlprt(coluna, linha, texto) relativos          */
VOID	dlclr();	/* dlclr(linha): limpa uma linha da janela        */
VOID	dlhint();	/* dlhint(texto): rodape da janela                */
extern	int	mdx, mdy, mdw, mdh;	/* janela aberta              */

/* CONN.C */
VOID	dlconn();	/* dlconn(&fav ou NULL): Connect to server        */
VOID	dlfav();	/* Favorites                                      */
