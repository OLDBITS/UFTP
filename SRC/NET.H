/*
	NET.H - Camada TCP/IP UNAPI do UFTP

	Implementacoes em ROM (segmento FFh), chamadas com calslt().
	Todos os dados passados a UNAPI passam por um buffer interno
	alocado no heap (acima de 8000h), porque a UNAPI nao aceita
	buffers na pagina 1 (4000h-7FFFh), onde fica parte do UFTP.COM.
*/

/* Erros devolvidos: codigos da UNAPI (1 a 15) com sinal trocado
   (-1 a -15), ou um destes */
#define NE_NOUNAPI	-101	/* nenhuma implementacao TCP/IP      */
#define NE_RAMIMPL	-102	/* implementacao em RAM (nao suportada) */
#define NE_NOTCP	-103	/* sem conexoes TCP ativas           */
#define NE_NOMEM	-104	/* sem memoria para o buffer         */
#define NE_TIMEOUT	-105	/* tempo esgotado                    */
#define NE_ABORT	-106	/* ESC apertado                      */
#define NE_CLOSED	-107	/* conexao fechada pelo outro lado   */
#define NE_STATE	-108	/* estado inesperado da conexao      */

#define NBUFL	256		/* buffer interno (MPBUF, versao 1.0) */

int	ntinit();	/* acha a implementacao; 0 = ok, ou erro NE_  */
char	*ntname();	/* nome da implementacao                      */
int	ntok();		/* TRUE se ntinit() deu certo                 */
char	*nterr();	/* nterr(e): texto do erro                    */
int	ntdns();	/* ntdns(host, ip[4]): resolve; 0 = ok        */
int	ntopen();	/* ntopen(ip, porta): conexao (>0) ou erro <0 */
int	ntstat();	/* ntstat(c, &disp): estado TCP; <0 = erro    */
int	ntsend();	/* ntsend(c, buf, n): 0 = ok                  */
int	ntrecv();	/* ntrecv(c, buf, max): bytes (>= 0) ou erro  */
VOID	ntclose();	/* ntclose(c): fecha                          */
VOID	ntabort();	/* ntabort(c): aborta                         */
VOID	ntwait();	/* TCPIP_WAIT                                 */
unsigned ntnow();	/* segundos pelo RTC (para medir tempo)       */
int	ntelap();	/* ntelap(t0): segundos desde ntnow() = t0    */
int	ntesc();	/* TRUE se ESC foi apertado (consome a tecla) */
