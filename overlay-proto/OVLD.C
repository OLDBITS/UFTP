/*
	OVLD.C - Carregador de overlays do UFTP (prototipo 1.4)

	Overlay n = arquivo UFTPn.OVL na pasta do UFTP.COM (variavel
	PROGRAM, como o UFTP.CFG), ligado com [P015E] pelo LINK.BAT: o arquivo
	e a imagem a partir de 0100h, entao os primeiros OVBASE-0100h bytes
	sao enchimento e pulados. O codigo vai para a area OVREG (OVL.MAC).

	A leitura passa por um buffer na pilha (pagina 3): o _READ do MSX-DOS
	nao grava direto nas paginas 0/1.

	int ovld(n)  carrega o overlay n se ainda nao esta na area; 0 = ok,
	             -1 = arquivo ausente ou ilegivel.
*/
#include <type.h>
#include <string.h>
#include <bdosfunc.h>
#include "local.h"

#define OVBASE	0x015E		/* OVREG: igual ao P do LINK.BAT        */
#define OVSZ	0x0440		/* igual a OVL.MAC                      */
#define OVNOME	"UFTP1.OVL"	/* o 5o caractere e o numero do overlay */

static	XREG	r;
static	int	ovcur = 0;	/* overlay hoje na area (0 = nenhum)    */
static	char	ovnam[72];

/* Pasta de PROGRAM + nome do overlay n */
static	VOID	ovpath(n)
int	n;
{
	char	*p, *q;

	q = ovnam;
	if (lcenv("PROGRAM", ovnam, 64) == 0 && ovnam[0] != '\0') {
		for (p = ovnam; *p; p++)
			if (*p == '\\' || *p == ':')
				q = p + 1;
	}
	strcpy(q, OVNOME);
	q[4] = (char)('0' + n);
}

/* Le ate k bytes do handle h; devolve quantos leu (-1 = erro) */
static	int	rdov(h, buf, k)
int	h, k;
char	*buf;
{
	int	e;

	r.bc = ((unsigned)h << 8) | (unsigned)_READ;
	r.de = (unsigned)buf;
	r.hl = (unsigned)k;
	callxx((unsigned)BDOS, &r);
	e = (int)((r.af >> 8) & 0xFF);
	if (e != 0 && e != 0xC7)	/* C7h = fim do arquivo */
		return -1;
	return (int)r.hl;
}

int	ovld(n)
int	n;
{
	char	buf[256], *d;
	int	h, k, i, tot, skip;

	if (n == ovcur)
		return 0;
	ovcur = 0;
	ovpath(n);
	h = lcopen(ovnam, FALSE);
	if (h < 0)
		return -1;

	skip = OVBASE - 0x100;		/* enchimento do inicio do arquivo */
	while (skip > 0) {
		k = skip > 256 ? 256 : skip;
		if (rdov(h, buf, k) != k) {
			lcclos(h);
			return -1;
		}
		skip -= k;
	}

	d = (char *)OVBASE;
	tot = 0;
	for (;;) {
		k = rdov(h, buf, 256);
		if (k <= 0)
			break;
		if (tot + k > OVSZ) {
			lcclos(h);
			return -1;
		}
		for (i = 0; i < k; i++)
			*d++ = buf[i];
		tot += k;
		if (k < 256)
			break;
	}
	lcclos(h);
	if (tot == 0)
		return -1;
	ovcur = n;
	return 0;
}
