/*
	BLINKD.C - Declaracao das rotinas em assembly para o FPC:
	Blink (BLINK.MAC), fntset (FONT.MAC) e as rotinas da mapper
	(MAPPER.MAC).
	So passa pelo CF (gera BLINKD.TCO); nao e compilado nem ligado.
	Sem isso o FPC acusa "Blink: undefined" e, no MSX-DOS 2,
	o erro interrompe o MAKE.BAT.
*/
#include <stdio.h>

VOID	Blink(setrst, pos1, pos2)
char	setrst;
int	pos1, pos2;
{
}

VOID	fntset()
{
}

int	mpini()
{
	return 0;
}

int	mptot()
{
	return 0;
}

int	mpall()
{
	return 0;
}

VOID	mpfre(seg)
int	seg;
{
}

VOID	mprd(seg, off, n)
int	seg;
unsigned off;
int	n;
{
}

VOID	mpwr(seg, off, n)
int	seg;
unsigned off;
int	n;
{
}

char	*mpbuf()
{
	return (char *)0;
}

VOID	mpofs(off)
int	off;
{
}

int	mprdf(seg, fh, n)
int	seg, fh, n;
{
	return 0;
}

int	mpwrf(seg, fh, n)
int	seg, fh, n;
{
	return 0;
}

int	mperr()
{
	return 0;
}
