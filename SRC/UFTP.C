/*
	UFTP - Cliente FTP para MSX2 via TCP/IP UNAPI
	Programa principal.
*/
#include <type.h>
#include <string.h>
#include <msxbios.h>
#include <bdosfunc.h>
#include "ui.h"
#include "cfg.h"

#define ARG	((char *)0xF847)	/* buffer de 16 bytes do Math-Pack */
#define HOKVLD	(*(TINY *)0xFB20)	/* bit 0 = EXTBIO inicializado */
#define EXTBIO	((NAT)0xFFCA)

/*
	Conta as implementacoes da TCP/IP UNAPI.
	Retorna -1 se o hook EXTBIO nao estiver inicializado.
*/
int	tcpcnt()
{
	XREG	r;

	if ((HOKVLD & 1) == 0)
		return -1;

	strcpy(ARG, "TCP/IP");
	r.af = (NAT)0;
	r.hl = (NAT)0;
	r.ix = (NAT)0;
	r.iy = (NAT)0;
	r.bc = (NAT)0;
	r.de = (NAT)0x2222;
	callxx(EXTBIO, &r);	/* mesma rotina usada em LOCAL.C */
	return (int)(r.bc >> 8);	/* B = numero de implementacoes */
}

int	tcpnum;		/* implementacoes TCP/IP UNAPI (-1 = sem EXTBIO) */

int	mpini();	/* MAPPER.MAC: segmentos livres (-1 = sem rotinas) */
int	mpall();
VOID	mpfre();
VOID	lsdone();	/* FTPLS.C: devolve os segmentos reservados        */

int	xfseg;		/* segmento de transferencia (14 KB) + log (2 KB)  */

#define MPMIN	2	/* segmentos livres necessarios (lista + etapa 6)  */

/* Texto direto pelo BIOS (antes do modo de 80 colunas) */
static	VOID	diz(s)
char	*s;
{
	while (*s)
		chput(*s++);
}

VOID	main()
{
	int	n;
	char	t[8];

	n = mpini();
	if (n < MPMIN) {
		diz("UFTP: ");
		if (n < 0)
			diz("MSX-DOS 2 memory mapper routines not found.\r\n");
		else {
			diz("not enough free mapped memory (");
			t[0] = (char)('0' + n);
			t[1] = '\0';
			diz(t);
			diz(" of 2 segments of 16K).\r\n");
		}
		diz("Needs MSX2 or better, MSX-DOS 2 and 128K RAM or more.\r\n");
		return;
	}
	xfseg = mpall();	/* o segmento de transferencia vem primeiro */
	tcpnum = tcpcnt();
	cfload();

	scinit();
	scheme(cfmenu, cfwin);
	splash(tcpnum);
	pnloop();
	scdone();
	lsdone();
	mpfre(xfseg);
}
