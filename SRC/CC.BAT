REM Compila um modulo C: CC nome  (sem extensao). Depois rode LINK.
REM Nao use com BLINK nem FONT (fontes em assembly).
REM Sem FPC: os .TCO dos outros modulos sao apagados pelo MAKE (falta
REM de espaco no disquete do openMSX). Para conferir os parametros,
REM rode o MAKE completo.
CF %1
CG -K -r1600 %1
M80 =%1/Z
DEL %1.MAC
