@echo off
rem Compila e roda o UFTP no openMSX.
rem
rem Uso:  RODAR           Sanyo PHC-70FD2 (MSX2+) + Sunrise IDE Nextor
rem                       + 1 MB de RAM   (padrao)
rem                       HD ..\hd4gmsx.dsk (boot, A:), projeto no drive C:
rem       RODAR EXPERT    CIEL Expert Turbo (MSX2+ brasileiro)
rem                       + Microsol CDX-2 (2 drives) + MSX-DOS 2
rem                       A: = ..\MSXDOS244 (boot), projeto no drive B:
rem       RODAR NMS       Philips NMS 8245 (MSX2) + MSX-DOS 2
rem                       A: = ..\MSXDOS244 (boot), projeto no drive B:
rem
rem Cada pasta montada vira um disquete de 720 KB (dir-as-disk).

set ROOT=%~dp0..
for %%I in ("%ROOT%") do set ROOT=%%~fI
for %%I in ("%ROOT%\..\MSXDOS244") do set BOOT=%%~fI
for %%I in ("%ROOT%\..\hd4gmsx.dsk") do set HD=%%~fI
set OPENMSX=C:\Program Files\openMSX\openmsx.exe

if exist "%ROOT%\MSXDOS244" goto dentro

set MAQ=SANYO
if /i "%1"=="EXPERT" set MAQ=EXPERT
if /i "%1"=="NMS" set MAQ=NMS

if "%MAQ%"=="SANYO" goto sanyo
if not exist "%BOOT%\MSXDOS2.SYS" goto semdos
if not exist "%BOOT%\COMMAND2.COM" goto semdos
set MIDIA=-diska "%BOOT%" -diskb "%ROOT%"
if "%MAQ%"=="EXPERT" set MAQUINA=-machine CIEL_Expert-Turbo -ext Microsol_CDX-2_2D -ext msxdos2
if "%MAQ%"=="NMS" set MAQUINA=-machine Philips_NMS_8245 -ext msxdos2
goto roda

:sanyo
if not exist "%HD%" goto semhd
set MAQUINA=-machine Sanyo_PHC-70FD2 -ext SunriseIDE_Nextor -ext ram1mb
set MIDIA=-hda "%HD%" -diska "%ROOT%"

:roda
del /q "%ROOT%\SRC\UFTP.COM" 2>nul
start "" "%OPENMSX%" %MAQUINA% %MIDIA% -command "set uftp_maq %MAQ%" -script "%~dp0UFTP.TCL"
goto fim

:dentro
echo A pasta MSXDOS244 esta dentro do projeto (%ROOT%).
echo Somada ao projeto, ela passa dos 720 KB de um disquete.
echo Mova-a para %BOOT% e rode de novo.
pause
goto fim

:semdos
echo Nao achei MSXDOS2.SYS e COMMAND2.COM em %BOOT%
pause
goto fim

:semhd
echo Nao achei a imagem de HD %HD%
pause

:fim
