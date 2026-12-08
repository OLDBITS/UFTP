/*
	CONN.C - Dialogos Command > Connect to server e Favorites
	(separados do MENU.C na versao 0.10: o CF estourava a tabela de
	simbolos com o MENU.C inteiro). As rotinas de janela (dlwin, dlprt,
	dlclr, dlhint e mdx/mdy/mdw/mdh) ficam no MENU.C.
*/
#include <type.h>
#include <string.h>
#include "myprt.h"
#include <stdlib.h>
#include "ui.h"
#include "cfg.h"
#include "menu.h"

static	char	cbuf[82];

/* ---------- Connect to server ---------- */

#define F_HOST	0
#define F_PORT	1
#define F_PATH	2		/* versao 1.3: pasta ao conectar */
#define F_USER	3
#define F_PASS	4
#define F_ANON	5
#define F_FAV	6
#define F_TMO	7
#define F_OK	8
#define F_CANC	9
#define NFLD	10

static	FAV	cur;			/* ultimos dados usados  */
static	int	cini = FALSE;
static	int	cfav;			/* ( ) Favorite          */
static	int	csrc = -1;			/* favorito editado (-1 = novo) */
static	char	pbuf[6], tbuf[3];	/* porta e timeout       */

/* linha, coluna e tamanho de cada campo na janela */
static	int	fl[NFLD] = { 2, 3, 4, 5, 6, 8, 9, 10, 12, 12 };
static	int	fc[NFLD] = { 15, 15, 15, 15, 15, 3, 3, 4, 18, 34 };
static	int	fn[NFLD] = { HOSTL, 5, PATHL, USERL, PASSL, 19, 12, 2, 11, 10 };

static	char	*fval(i)
int	i;
{
	if (i == F_HOST)
		return cur.host;
	if (i == F_PORT)
		return pbuf;
	if (i == F_PATH)
		return cur.path;
	if (i == F_USER)
		return cur.user;
	if (i == F_PASS)
		return cur.pass;
	return tbuf;
}

static	int	flim(i)
int	i;
{
	if (i == F_PORT)
		return 5;
	if (i == F_TMO)
		return 2;
	return fn[i];
}

static	int	fdis(i)
int	i;
{
	return cur.anon && (i == F_USER || i == F_PASS);
}

/* Desenha o campo i; foco = destacado */
static	VOID	fdraw(i, foco)
int	i, foco;
{
	int	n, k, x, y;
	char	*s;
	char	t[44];

	x = mdx + fc[i];
	y = mdy + fl[i];
	n = fn[i];
	hilite(FALSE, y, x, x + n - 1);
	if (i == F_ANON) {
		sprintf(t, "(%c) Anonymous login", cur.anon ? '*' : ' ');
		prtat(x, y, t);
	} else if (i == F_FAV) {
		sprintf(t, "(%c) Favorite", cfav ? '*' : ' ');
		prtat(x, y, t);
	} else if (i == F_OK) {
		prtat(x, y, "< Connect >");
	} else if (i == F_CANC) {
		prtat(x, y, "< Cancel >");
	} else {
		fillch(x, y, n, ' ');
		if (fdis(i))
			fillch(x, y, n, '-');
		else {
			s = fval(i);
			k = (int)strlen(s);
			if (k > n)		/* mostra o final */
				s += k - n;
			prtat(x, y, s);		/* senha visivel (pedido do usuario) */
			k = (int)strlen(s);
			if (foco && k < n)	/* cursor no fim do texto */
				fillch(x + k, y, 1, '_');
		}
	}
	if (foco)
		hilite(TRUE, y, x, x + n - 1);
}

static	VOID	cdraw()
{
	int	i;

	dlwin(60, 16, "Connect to server");
	dlprt(3, 2, "Host:");
	dlprt(3, 3, "Port:");
	dlprt(3, 4, "Path:");
	dlprt(3, 5, "Username:");
	dlprt(3, 6, "Password:");
	dlprt(7, 10, "Timeout (minutes, 0 = never)");
	dlprt(3, 10, "[");
	dlprt(6, 10, "]");
	for (i = F_HOST; i <= F_PASS; i++) {
		dlprt(fc[i] - 1, fl[i], "[");
		dlprt(fc[i] + fn[i], fl[i], "]");
	}
	for (i = 0; i < NFLD; i++)
		fdraw(i, FALSE);
	dlhint("TAB/arrows: move  SPACE: mark  ESC: cancel");
}

static	int	fnext(i, d)
int	i, d;
{
	do
		i = (i + d + NFLD) % NFLD;
	while (fdis(i));
	return i;
}

/* Tecla num campo de texto ou numero */
static	VOID	fedit(i, k)
int	i, k;
{
	char	*s;
	int	n;

	s = fval(i);
	n = (int)strlen(s);
	if (k == K_BS) {
		if (n > 0)
			s[n - 1] = '\0';
		return;
	}
	if (i == F_PORT || i == F_TMO) {
		if (k < '0' || k > '9')
			return;
	} else if (k < ' ' || k > '~' || k == ',')
		return;
	else if (k == ' ' && i != F_PASS && i != F_PATH)
		return;
	if (n < flim(i)) {
		s[n] = (char)k;
		s[n + 1] = '\0';
	}
}

/* Host digitado como URL ("ftp://usuario@host/pasta"): fica so o host;
   a pasta, se o campo Path estava vazio, vai para ele */
static	VOID	cnhost()
{
	char	*s, *p;
	int	i;

	s = cur.host;
	if (strncmp(s, "ftp://", 6) == 0 || strncmp(s, "FTP://", 6) == 0)
		for (i = 0; (s[i] = s[i + 6]) != '\0'; i++)
			;
	p = strchr(s, '@');
	if (p != NULL)
		for (i = 0; (s[i] = p[i + 1]) != '\0'; i++)
			;
	p = strchr(s, '/');
	if (p != NULL) {
		if (cur.path[0] == '\0' && p[1] != '\0') {
			strncpy(cur.path, p, PATHL);
			cur.path[PATHL] = '\0';
		}
		*p = '\0';
	}
}

VOID	dlconn(f)
FAV	*f;
{
	int	i, k, j;
	unsigned p;
	char	*q;

	if (!cini) {
		cur.host[0] = '\0';
		cur.port = 21;
		cur.user[0] = '\0';
		cur.pass[0] = '\0';
		cur.path[0] = '\0';
		cur.anon = FALSE;
		cur.tmo = cftmo;
		cini = TRUE;
	}
	cfav = FALSE;
	csrc = -1;
	if (f != NULL) {
		csrc = (int)(f - cffav);
		strcpy(cur.host, f->host);
		cur.port = f->port;
		strcpy(cur.user, f->user);
		strcpy(cur.pass, f->pass);
		strcpy(cur.path, f->path);
		cur.anon = f->anon;
		cur.tmo = f->tmo;
		cfav = TRUE;
	}
	sprintf(pbuf, "%u", cur.port);
	sprintf(tbuf, "%d", cur.tmo);

	scsave();
	cdraw();
	i = F_HOST;
	fdraw(i, TRUE);
	for (;;) {
		k = waitk();
		j = i;
		if (k == K_ESC || (k == K_RET && i == F_CANC)) {
			screst();
			return;
		}
		if (k == K_RET && i == F_OK) {
			for (p = 0, q = pbuf; *q; q++)
				p = p * 10 + (unsigned)(*q - '0');
			cnhost();
			if (cur.host[0] == '\0') {
				dlhint("Host is required");
				continue;
			}
			if (p == 0) {
				dlhint("Invalid port");
				continue;
			}
			cur.port = p;
			cur.tmo = atoi(tbuf);
			if (cur.path[0] && cur.path[0] != '/') {	/* absoluta */
				if ((int)strlen(cur.path) >= PATHL)
					cur.path[PATHL - 1] = '\0';
				for (j = (int)strlen(cur.path); j >= 0; j--)
					cur.path[j + 1] = cur.path[j];
				cur.path[0] = '/';
			}
			break;
		}
		if (k == K_TAB || k == K_DOWN || k == K_RET)
			j = fnext(i, 1);
		else if (k == K_UP)
			j = fnext(i, -1);
		else if (k == ' ' && i == F_ANON) {
			cur.anon = !cur.anon;
			fdraw(F_USER, FALSE);
			fdraw(F_PASS, FALSE);
		} else if (k == ' ' && i == F_FAV)
			cfav = !cfav;
		else if (i <= F_PASS || i == F_TMO)
			fedit(i, k);
		if (j != i) {
			fdraw(i, FALSE);
			i = j;
		}
		fdraw(i, TRUE);
	}

	screst();
	if (cfav) {
		if (csrc >= 0) {			/* edicao: atualiza no lugar */
			cfupd(csrc, &cur);
			k = 0;
		} else
			k = cfadd(&cur);
		if (k != 0) {
			msgln("Favorites full: not saved (press any key)");
			waitk();
		} else if (cfsave() != 0)
			msgln("Cannot write UFTP.CFG");
	}
	pnconn(&cur);
}

/* ---------- Favorites ---------- */

/* Versao 1.3 (7.2): colunas Host, User e Path, com titulos */
#define FVH	22		/* host:porta */
#define FVU	12		/* usuario    */
#define FVP	19		/* pasta      */
#define FVL	2		/* linha do primeiro favorito (titulos na 1) */

static	VOID	fvcol(d, s, n)
char	*d, *s;
int	n;
{
	strncpy(d, s, n);
	d[n] = '\0';
	if ((int)strlen(s) > n)
		d[n - 1] = '~';
}

static	VOID	fvlin(i, foco)
int	i, foco;
{
	FAV	*f;
	char	t[50], h[FVH + 1], u[FVU + 1], q[FVP + 1];

	f = &cffav[i];
	sprintf(t, "%s:%u", f->host, f->port);
	fvcol(h, t, FVH);
	fvcol(u, f->anon ? "(anonymous)" : f->user, FVU);
	fvcol(q, f->path[0] ? f->path : "/", FVP);
	sprintf(cbuf, "%-22s %-12s %s", h, u, q);
	dlclr(i + FVL);
	dlprt(3, i + FVL, cbuf);
	if (foco)
		hilite(TRUE, mdy + i + FVL, mdx + 1, mdx + mdw - 2);
}

VOID	dlfav()
{
	int	i, k;

	scsave();
	i = 0;
	for (;;) {
		dlwin(60, NFAV + 5, "Favorites");
		if (cfnfav == 0) {
			dlprt(4, 3, "No favorites yet. Mark \"Favorite\" in");
			dlprt(4, 4, "Command > Connect to server.");
			dlhint("Press any key");
			waitk();
			screst();
			return;
		}
		if (i >= cfnfav)
			i = cfnfav - 1;
		sprintf(cbuf, "%-22s %-12s %s", "Host", "User", "Path");
		dlprt(3, FVL - 1, cbuf);
		hilite(TRUE, mdy + FVL - 1, mdx + 1, mdx + mdw - 2);	/* cor do menu */
		for (k = 0; k < cfnfav; k++)
			fvlin(k, (int)(k == i));
		dlhint("RETURN: connect  DEL: remove  ESC: close");
		for (;;) {
			k = waitk();
			if (k == K_UP && i > 0) {
				fvlin(i, FALSE);
				fvlin(--i, TRUE);
			} else if (k == K_DOWN && i < cfnfav - 1) {
				fvlin(i, FALSE);
				fvlin(++i, TRUE);
			} else if (k == K_ESC) {
				screst();
				return;
			} else if (k == K_RET) {
				screst();
				dlconn(&cffav[i]);
				return;
			} else if (k == K_DEL) {
				dlhint("Remove this favorite? (Y/N)");
				k = waitk();
				if (k == 'y' || k == 'Y') {
					cfdel(i);
					cfsave();
					break;		/* redesenha */
				}
				dlhint("RETURN: connect  DEL: remove  ESC: close");
			}
		}
	}
}

