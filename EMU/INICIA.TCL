# INICIA.TCL - prepara o openMSX por dentro
# Uso no console do openMSX (F10):
#   source C:/FTP/UFTP/EMU/INICIA.TCL
#        Sanyo PHC-70FD2 (MSX2+) + Sunrise IDE Nextor + 1 MB      (padrao)
#        HD: ..\hd4gmsx.dsk (boot, drive A:). Sem disquete do projeto:
#        a compilacao e no HD (A:\UFTP), pelo HD.TCL, carregado aqui.
#        Depois do boot (prompt A:\>): uftp_hd_all e uftp_hd_export.
#   set uftp_maq EXPERT; source C:/FTP/UFTP/EMU/INICIA.TCL
#        CIEL Expert Turbo (MSX2+ BR) + Microsol CDX-2 (2 drives) + MSX-DOS 2
#        A: = ..\MSXDOS244 (boot)  projeto: drive B: (compila no disquete
#        pelo UFTP.TCL: o projeto ja passa de 720 KB, nao cabe mais)
#   set uftp_maq NMS; source C:/FTP/UFTP/EMU/INICIA.TCL
#        Philips NMS 8245 (MSX2) + MSX-DOS 2
#        A: = ..\MSXDOS244 (boot)  projeto: drive B: (idem)
#
# Versao 1.2: o padrao nao monta mais o projeto como drive C:, nao apaga
# o SRC\UFTP.COM do PC e nao roda o UFTP.TCL (que digitava MAKE no
# disquete virtual cheio).

set uftp_raiz [file normalize [file join [file dirname [info script]] ..]]
set uftp_boot [file normalize [file join $uftp_raiz .. MSXDOS244]]
set uftp_hd   [file normalize [file join $uftp_raiz .. hd4gmsx.dsk]]

if {![info exists uftp_maq]} {
	set uftp_maq SANYO
}

switch -- $uftp_maq {
	NMS {
		file delete [file join $uftp_raiz SRC UFTP.COM]
		machine Philips_NMS_8245
		ext msxdos2
		diska $uftp_boot
		diskb $uftp_raiz
		reset
		source [file join $uftp_raiz EMU UFTP.TCL]
	}
	EXPERT {
		file delete [file join $uftp_raiz SRC UFTP.COM]
		machine CIEL_Expert-Turbo
		ext Microsol_CDX-2_2D
		ext msxdos2
		diska $uftp_boot
		diskb $uftp_raiz
		reset
		source [file join $uftp_raiz EMU UFTP.TCL]
	}
	default {
		set uftp_maq SANYO
		machine Sanyo_PHC-70FD2
		ext SunriseIDE_Nextor
		ext ram1mb
		set power off
		hda $uftp_hd
		set power on
		source [file join $uftp_raiz EMU HD.TCL]
		puts "Sanyo + HD. Depois do boot: uftp_hd_all, e no fim uftp_hd_export"
	}
}
