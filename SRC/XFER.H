/*
	XFER.H - Selecao de arquivos e copia F5 (XFER.C)
	rem = TRUE para o painel remoto, FALSE para o local.
*/
int	xfmrk();	/* xfmrk(rem, k): TRUE se o item esta marcado    */
VOID	xftog();	/* xftog(rem, k): troca a marca                  */
VOID	xfclr();	/* xfclr(rem): tira todas as marcas              */
int	xfcnt();	/* xfcnt(rem, n): itens marcados                 */
VOID	xfinfo();	/* xfinfo(rem, n, buf): "3 files, 128K selected" */
VOID	xfmask();	/* xfmask(rem, n, on): "+" / "-" com mascara     */
VOID	xfinv();	/* xfinv(rem, n): "*" inverte                    */
int	xfcopy();	/* xfcopy(rem, cur, ns, nd, mv): F5/F6; a reler  */
int	xfask();	/* xfask(pergunta, texto, max): FALSE = ESC      */
int	xfyn();	/* xfyn(pergunta, all): Y, N, A ou 0 (ESC)       */
char	*xfmsg();	/* ultima mensagem da copia                     */
