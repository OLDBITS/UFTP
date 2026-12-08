/*
	SPLASH.C - Tela de abertura do UFTP
	Logo desenhada a mao, em maiusculas retas, no estilo FIGlet bold.
	\333 = bloco cheio, \334 = metade de baixo, \337 = metade de cima

	Cores: texto no par da janela de arquivos; logo na cor de fundo do
	destaque (HI_LOGO), sobre o fundo da janela. Com o esquema padrao:
	branco sobre preto e logo laranja.
	Espera ate 5 segundos com contagem regressiva; uma tecla pula.
*/
#include <type.h>
#include <string.h>
#include "myprt.h"
#include <msxbios.h>
#include "ui.h"
#include "local.h"

#define LOGOW	50
#define LOGOH	8
#define LOGOY	2
#define ESPERA	5		/* segundos */

static	char	*logo[LOGOH] = {
	"\333\333\333    \333\333\333   \333\333\333\333\333\333\333\333\333\333   \333\333\333\333\333\333\333\333\333\333\333   \333\333\333\333\333\333\333\333\333\334",
	"\333\333\333    \333\333\333   \333\333\333              \333\333\333       \333\333\333    \333\333\333",
	"\333\333\333    \333\333\333   \333\333\333              \333\333\333       \333\333\333    \333\333\333",
	"\333\333\333    \333\333\333   \333\333\333\333\333\333\333\333         \333\333\333       \333\333\333\333\333\333\333\333\333\337",
	"\333\333\333    \333\333\333   \333\333\333              \333\333\333       \333\333\333",
	"\333\333\333    \333\333\333   \333\333\333              \333\333\333       \333\333\333",
	"\333\333\333    \333\333\333   \333\333\333              \333\333\333       \333\333\333",
	"\337\333\333\333\333\333\333\333\333\337   \333\333\333              \333\333\333       \333\333\333"
};

static	VOID	cont(n)
int	n;
{
	char	buf[24];

	sprintf(buf, "Press any key (%ds)", n);
	prtctr(SCRH - 2, buf);
}

VOID	splash(ntcp)
int	ntcp;
{
	int	i, x, n, h, m, s, s0;
	char	buf[60];

	clrscr();
	setclr(HI_LOGO);
	x = (SCRW - LOGOW) / 2;
	for (i = 0; i < LOGOH; i++) {
		prtat(x, LOGOY + i, logo[i]);
		hilite(TRUE, LOGOY + i, x, x + LOGOW - 1);
	}

	prtctr(LOGOY + LOGOH + 2, "FTP client for MSX2 - TCP/IP UNAPI");
	sprintf(buf, "Version %s", UFTPVER);
	prtctr(LOGOY + LOGOH + 3, buf);

	if (ntcp > 0)
		sprintf(buf, "TCP/IP UNAPI implementations found: %d", ntcp);
	else if (ntcp == 0)
		strcpy(buf, "No TCP/IP UNAPI implementation found");
	else
		strcpy(buf, "No UNAPI installed (EXTBIO not set)");
	prtctr(LOGOY + LOGOH + 6, buf);

	/* contagem regressiva pelo relogio do MSX2 */
	n = ESPERA;
	cont(n);
	lctime(&h, &m, &s0);
	for (;;) {
		if (chsns()) {
			chget();
			break;
		}
		lctime(&h, &m, &s);
		if (s != s0) {
			s0 = s;
			if (--n == 0)
				break;
			cont(n);
		}
	}
	/* fim da contagem ou tecla: a linha vira "Loading..." (a leitura do
	   disco do painel leva alguns segundos). Apaga a linha toda antes,
	   porque o texto novo e mais curto que "Press any key (5s)" */
	fillch(0, SCRH - 2, SCRW, ' ');
	prtctr(SCRH - 2, "Loading...");
	kilbuf();
}
