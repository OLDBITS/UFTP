/*
	MYPRT.H - sprintf proprio do UFTP (MYPRT.C)
	Incluir depois de <string.h>, que declara o sprintf da biblioteca.
*/
#ifndef	HEADERmyprt
#define	HEADERmyprt

extern	VOID	spf(.);
#define sprintf	spf

#endif
