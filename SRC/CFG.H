/*
	CFG.H - Configuracao do UFTP (arquivo UFTP.CFG)
	O arquivo fica na mesma pasta do UFTP.COM (variavel PROGRAM do
	MSX-DOS 2). A senha dos favoritos fica em texto puro.
*/
#ifndef HEADERcfg
#define HEADERcfg

#define NFAV	5		/* favoritos (1.7: eram 10; memoria)  */
#define HOSTL	40		/* tamanho maximo do host          */
#define USERL	20		/* tamanho maximo do usuario       */
#define PASSL	20		/* tamanho maximo da senha         */
#define PATHL	40		/* pasta inicial (versao 1.3)      */

typedef struct {
	char	host[HOSTL + 1];
	unsigned port;
	char	user[USERL + 1];
	char	pass[PASSL + 1];
	char	path[PATHL + 1];	/* pasta ao conectar ("" = a do login) */
	int	anon;		/* TRUE = login anonimo            */
	int	tmo;		/* desconexao automatica (minutos) */
} FAV;

extern	int	cfmenu;		/* esquema de cor do menu (0..6)   */
extern	int	cfwin;		/* esquema de cor da janela (0..6) */
extern	int	cftmo;		/* timeout padrao (minutos)        */
extern	int	cfwelc;		/* TRUE: janela de boas-vindas     */
extern	int	cfkeep;		/* TRUE: NOOP a cada 60 s parado   */
extern	int	cfnfav;		/* numero de favoritos             */
extern	FAV	cffav[NFAV];

VOID	cfload();	/* le UFTP.CFG (ou usa os valores padrao)   */
int	cfsave();	/* grava UFTP.CFG; 0 = ok                   */
int	cfadd();	/* cfadd(&fav): inclui ou atualiza; 0 = ok  */
VOID	cfupd();	/* cfupd(i, &fav): atualiza o favorito i no lugar */
VOID	cfdel();	/* cfdel(i): apaga o favorito i             */
VOID	cflogn();	/* cflogn(buf): caminho do UFTP.LOG             */

#endif
