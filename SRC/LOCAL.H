/*
	LOCAL.H - Interface do modulo LOCAL.C (arquivos do MSX-DOS 2)
	Os indices k vao de 0 a (numero de itens - 1), ja ordenados:
	".." primeiro, depois pastas, depois arquivos, em ordem alfabetica.
*/
int	lcload();	/* le a pasta atual; devolve o numero de itens  */
int	lcfull();	/* TRUE se a pasta tinha mais itens que cabem   */
VOID	lcline();	/* lcline(k, buf): linha de 38 colunas          */
VOID	lcinfo();	/* lcinfo(k, buf): linha de informacao          */
char	*lcname();	/* lcname(k): nome do item                      */
int	lcisdi();	/* lcisdi(k): TRUE se o item e uma pasta        */
int	lcfind();	/* lcfind(nome): indice do item (0 se nao achar)*/
int	lccd();		/* lccd(caminho): muda de pasta; 0 = ok         */
VOID	lcpath();	/* lcpath(buf): "C:\SRC"                        */
VOID	lcfree();	/* lcfree(buf): espaco livre, ex. "263K"        */
unsigned lcdrvs();	/* mapa de drives validos (bit 0 = A:)          */
int	lcdrv();	/* lcdrv(d): seleciona drive (0 = A:); 0 = ok   */
VOID	lcsave();	/* guarda drive e pasta iniciais                */
VOID	lcrest();	/* volta ao drive e pasta iniciais              */
VOID	lctime();	/* lctime(&h, &m, &s): hora do relogio          */
VOID	lcdate();	/* lcdate(&a, &m, &d): data (ano com 4 digitos) */
int	lcenv();	/* lcenv(nome, buf, n): variavel; 0 = ok        */
int	lcopen();	/* lcopen(nome, cria): handle ou -1             */
VOID	lcclos();	/* lcclos(handle)                               */
int	lcdel();	/* lcdel(nome): apaga; 0 = ok                   */
int	lcexis();	/* lcexis(nome): TRUE se o arquivo existe       */
VOID	lcsz();		/* lcsz(k, &lo, &hi): tamanho do item k         */
