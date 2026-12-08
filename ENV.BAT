REM Prepara o ambiente de compilacao do UFTP
REM Uso: ENV pasta   (onde esta o projeto, sem barra no final)
REM   ENV A:\UFTP    projeto na pasta \UFTP do drive A
REM   ENV B:         projeto na raiz do drive B (ex.: dir-as-disk no openMSX)
PATH +%1\BIN
SET INCLUDE=%1\INCLUDE\
