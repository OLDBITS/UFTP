/*
	FTPLS.H - Itens da listagem remota (FTPLS.C), usados por FTP.C
*/
int	lsinit();	/* reserva segmentos da mapper; TRUE = ok     */
VOID	lsdone();	/* devolve os segmentos (saida)               */
int	lsseg();	/* segmentos reservados                       */
int	lsmax();	/* capacidade (itens)                         */
VOID	lsclr();	/* esvazia a lista                            */
int	lscnt();	/* numero de itens                            */
int	lsadd();	/* lsadd(linha): TRUE se virou item           */
VOID	lsup();		/* acrescenta o item ".."                     */
VOID	lssort();	/* fim da listagem (nao ordena: ver FTPLS.C)  */
