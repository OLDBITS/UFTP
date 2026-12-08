REM Compila tudo e gera UFTP.COM
REM Rode ENV.BAT antes (uma vez por sessao)
REM Para recompilar um modulo so: CC nome  e depois  LINK
REM CG -r1600: tabela de simbolos maior (varios modulos passam do padrao 1299)
REM MENU, PANEL, XFER, OPS e FTP usam -r2000 (passaram de 1600)
REM CG -K apaga o .TCO depois de gerar o .MAC; cada .MAC e apagado
REM logo depois do M80 (economiza espaco em disquete).
REM Os .TCO de todos os modulos precisam existir juntos so para o FPC.
REM MAPPER vem logo depois do CK: precisa ficar fora da pagina 2.
CF UFTP
CF UI
CF SPLASH
CF PANEL
CF LOCAL
CF MENU
CF CONN
CF XFER
CF OPS
CF CFG
CF NET
CF FTP
CF FTPLS
CF BLINKD
CF MYPRT
FPC MLIB LIB UFTP UI SPLASH PANEL LOCAL MENU CONN XFER OPS CFG NET FTP FTPLS BLINKD MYPRT
CG -K -r1600 UFTP
M80 =UFTP/Z
DEL UFTP.MAC
CG -K -r1600 UI
M80 =UI/Z
DEL UI.MAC
CG -K -r1600 SPLASH
M80 =SPLASH/Z
DEL SPLASH.MAC
CG -K -r2000 PANEL
M80 =PANEL/Z
DEL PANEL.MAC
CG -K -r1600 LOCAL
M80 =LOCAL/Z
DEL LOCAL.MAC
CG -K -r2000 MENU
M80 =MENU/Z
DEL MENU.MAC
CG -K -r1600 CONN
M80 =CONN/Z
DEL CONN.MAC
CG -K -r2000 XFER
M80 =XFER/Z
DEL XFER.MAC
CG -K -r2000 OPS
M80 =OPS/Z
DEL OPS.MAC
CG -K -r1600 CFG
M80 =CFG/Z
DEL CFG.MAC
CG -K -r1600 NET
M80 =NET/Z
DEL NET.MAC
CG -K -r2000 FTP
M80 =FTP/Z
DEL FTP.MAC
CG -K -r1600 FTPLS
M80 =FTPLS/Z
DEL FTPLS.MAC
CG -K -r1600 MYPRT
M80 =MYPRT/Z
DEL MYPRT.MAC
M80 =BLINK/Z
M80 =FONT/Z
M80 =MAPPER/Z
M80 =MAINU/Z
REM Ligacao (versao 1.1): DRLINK = LINK-80 1.31 da Digital Research
REM (BIN\DRLINK.COM). O L80 da "?Out of memory" com o UFTP inteiro;
REM o [A] faz o DRLINK usar arquivos temporarios (XXPROG/YYPROG.$$$).
REM ULIB.REL = MLIB + CLIB + CRUN num arquivo so (a linha de comando
REM do MSX-DOS tem no maximo 127 caracteres). Ordem: CK primeiro (entrada
REM em 0100h) e MAPPER logo depois (precisa ficar fora da pagina 2).
DRLINK UFTP[A]=CK,MAPPER,UFTP,UI,SPLASH,PANEL,LOCAL,MENU,CONN,XFER,OPS,CFG,NET,FTP,FTPLS,BLINK,FONT,MYPRT,MAINU,ULIB[S],CEND
COPY UFTP.COM ..\
ECHO MAKE complete
