/*
	FTP.H - Protocolo FTP (canal de controle e listagem) do UFTP
	Usa NET.C (TCP/IP UNAPI). Modo de dados: so PASV.
	Os erros sao os de NET.H (< 0) ou FE_ abaixo; o texto da ultima
	resposta do servidor fica em ftmsg().
*/
#define FE_REPLY	-120	/* resposta inesperada do servidor  */
#define FE_LOGIN	-121	/* usuario ou senha recusados       */
#define FE_PASV		-122	/* resposta do PASV ilegivel        */
#define FE_NOTCONN	-123	/* nao conectado                    */
#define FE_DISK		-124	/* erro ao ler/gravar o disco       */

int	ftconn();	/* ftconn(&fav): conecta e entra; 0 = ok          */
VOID	ftquit();	/* QUIT e fecha (grava o UFTP.LOG)                */
int	fton();		/* TRUE se conectado                              */
char	*ftmsg();	/* ultima resposta do servidor (com o codigo)     */
char	*fterr();	/* fterr(e): texto do erro                        */
char	*ftpath();	/* pasta atual no servidor                        */
char	*fthost();	/* nome do servidor                               */
int	ftcwd();	/* ftcwd(nome): entra na pasta ("..": CDUP)       */
int	ftlist();	/* LIST: numero de itens (>= 0) ou erro           */
char	*ftget();	/* ftget(i, f): campo do item i (FTPLS.C, mapper):  */
		/*   f=0 nome ("/" = pasta), 1 tamanho, 2 data, 3 hora */
int	ftfull();	/* TRUE se a listagem nao coube inteira           */
int	ftfind();	/* ftfind(nome): indice do item ("/nome"), ou 0   */
int	ftexpd();	/* TRUE se passou o timeout sem atividade         */
int	fttmo();	/* timeout da conexao atual (minutos)             */
int	ftleft();	/* minutos ate o timeout (-1 = sem timeout)       */
int	ftlost();	/* a cada 5 s: TRUE (uma vez) se a conexao caiu   */
int	ftwln();	/* linhas da mensagem de boas-vindas (220 + 230)  */
char	*ftwget();	/* ftwget(i): linha i (sem o codigo)              */
int	ftwshow();	/* TRUE se o banner ou o login tem mais de 1 linha */
int	ftbsy();	/* TRUE durante uma transferencia                 */
char	*ftnum();	/* ftnum(s, &lo, &hi): numero de 32 bits          */
int	ftsize();	/* ftsize(nome, &lo, &hi): SIZE; 0 = ok           */
int	ftdele();	/* ftdele(nome): DELE; 0 = ok                     */
int	ftxfer();	/* ftxfer(up, nome, handle, lo, hi): RETR/STOR    */
int	ftop();	/* ftop(cmd, arg): DELE/RMD/MKD/RNFR/RNTO; codigo */
