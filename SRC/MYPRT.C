/*
	MYPRT.C - sprintf do UFTP (versao 1.3): funcao spf()

	Substitui o sprintf da biblioteca do MSX-C (CLIB.REL), que traz junto
	todo o printf com long, double e a camada stdio (FFLUSH, WRITE, CLOSE,
	ISATTY...): cerca de 2,5 KB que o UFTP nao usa. O MYPRT.H troca
	"sprintf" por "spf" nos modulos (o nome sprintf nao pode ser
	redefinido: o FPC acusa conflito com a MLIB.TCO) e, ligado antes da
	ULIB.REL, o ligador nao puxa o modulo da biblioteca.

	Formatos aceitos (os que o UFTP usa): %d %u %s %c %%, com largura e
	"-" (esquerda) ou "0" (zeros): %5d %02d %04d %-14s %8s ...
	Nao ha %x, %l, %f nem precisao (%.3s).

	Como o sprintf original, o compilador passa o numero de argumentos
	como primeiro parametro (declaracao "sprintf(.)" no STDIO.H) e os
	argumentos ficam em sequencia na pilha a partir de &format.
*/
#ifndef ARGT
#include <type.h>
#include "myprt.h"	/* spf(.): lista de argumentos (o FPC confere) */
#define ARGT	int
#endif

#ifndef NOSTRL
extern	int	strlen();
#endif

/* Escreve a conversao em d; devolve o fim */
static	char	*fmt1(d, f, param)
char	*d, *f;
ARGT	*param;
{
	char	t[8], *p, c, pad;
	int	field, left, neg, n, k;
	unsigned u;

	while ((c = *f++) != '\0') {
		if (c != '%') {
			*d++ = c;
			continue;
		}
		left = 0;
		if (*f == '-') {
			f++;
			left = 1;
		}
		pad = (*f == '0') ? '0' : ' ';
		field = 0;
		while (*f >= '0' && *f <= '9')
			field = field * 10 + (*f++ - '0');
		c = *f++;
		neg = 0;
		if (c == 'd' || c == 'u') {
			n = (int)*param++;
			if (c == 'd' && n < 0) {
				neg = 1;
				u = (unsigned)(-n);
			} else
				u = (unsigned)n;
			p = t + 7;
			*p = '\0';
			do {
				*--p = (char)('0' + (int)(u % 10));
				u = u / 10;
			} while (u != 0);
		} else if (c == 's') {
			p = (char *)*param++;
		} else if (c == 'c') {
			t[0] = (char)*param++;
			t[1] = '\0';
			p = t;
		} else if (c == '\0')
			break;
		else {				/* "%%" e desconhecidos */
			*d++ = c;
			continue;
		}
		n = (int)strlen(p) + neg;
		k = field - n;
		if (!left) {
			if (neg && pad == '0') {
				*d++ = '-';
				neg = 0;
			}
			while (k-- > 0)
				*d++ = pad;
		}
		if (neg)
			*d++ = '-';
		while (*p)
			*d++ = *p++;
		if (left)
			while (k-- > 0)
				*d++ = ' ';
	}
	*d = '\0';
	return d;
}

VOID	spf(nargs, buffer, format)
int	nargs;
char	*buffer, *format;
{
	ARGT	*param;

	param = (ARGT *)&format;
	param++;
	fmt1(buffer, format, param);
}
