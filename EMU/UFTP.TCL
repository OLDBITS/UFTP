# UFTP.TCL - roteiro do openMSX para compilar e rodar o UFTP
# Chamado por INICIA.TCL ou RODAR.CMD.
#
# Drive do projeto:
#   SANYO  (boot pelo HD Nextor ..\hd4gmsx.dsk): projeto no drive C:
#   EXPERT e NMS (boot pelo disquete ..\MSXDOS244): projeto no drive B:
#
# 1. Liga em velocidade maxima (throttle off) para o boot e a compilacao.
# 2. Digita: <drive>  /  ENV <drive>  /  CD \SRC  /  MAKE
# 3. Espera o UFTP.COM aparecer na pasta do PC (ate 15 minutos).
# 4. Volta a velocidade normal, roda UFTP e tira uma captura da tela
#    (Documentos\openMSX\screenshots\uftp*.png).

set uftp_com [file join [file dirname [info script]] .. SRC UFTP.COM]
set uftp_espera 0
if {![info exists uftp_maq]} {
	set uftp_maq SANYO
}
if {$uftp_maq eq "SANYO"} {
	set uftp_drv "C:"
} else {
	set uftp_drv "B:"
}

set throttle off

proc uftp_aguarda {} {
	global uftp_com uftp_espera
	if {[file exists $uftp_com]} {
		after realtime 3 uftp_roda
	} elseif {[incr uftp_espera] > 900} {
		uplevel #0 {set throttle on}
		message "UFTP: o MAKE nao gerou UFTP.COM (veja os erros na tela)" error
	} else {
		after realtime 1 uftp_aguarda
	}
}

proc uftp_roda {} {
	uplevel #0 {set throttle on}
	type_via_keybuf "UFTP\r"
	after realtime 10 {screenshot -prefix uftp}
}

after time 25 {
	type_via_keybuf "${uftp_drv}\rENV ${uftp_drv}\rCD \\SRC\rMAKE\r"
	after realtime 2 uftp_aguarda
}
