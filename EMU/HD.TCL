# HD.TCL - Compila o UFTP no HD do openMSX (A:\UFTP), sem o limite de
# 720 KB do disquete virtual (a pasta do projeto montada como drive C:).
#
# A pasta do PC (C:\FTP\UFTP) continua sendo o original:
#   uftp_hd_import  copia BIN, INCLUDE, LIBSRC, SRC e ENV.BAT para A:\UFTP
#                   (desliga o MSX, copia com o diskmanipulator e liga)
#   uftp_hd_make    digita no MSX: A: / CD \UFTP / ENV A:\UFTP / CD SRC / MAKE
#   uftp_hd_export  traz A:\UFTP\SRC\UFTP.COM (e UFTP.LOG/UNAPITST.COM, se
#                   existirem) para C:\FTP\UFTP (desliga e liga o MSX)
#   uftp_hd_clean   digita no MSX os DEL que esvaziam A:\UFTP\SRC (o import
#                   do diskmanipulator NAO substitui arquivos que ja existem)
#   uftp_hd_all     clean + import + make; depois rodar uftp_hd_export
#
# Uso no console do openMSX (F10):  source C:/FTP/UFTP/EMU/HD.TCL
# O MSX precisa estar com o HD (Sunrise IDE + Nextor) como no INICIA.TCL.
# Desligar antes de mexer no HD evita que o MSX-DOS fique com dados
# antigos da FAT em memoria.

set uftp_pc  "C:/FTP/UFTP"
set uftp_tmp "$env(USERPROFILE)/Documents/openMSX/uftp_hd_out"

# O "import" do diskmanipulator copia o CONTEUDO de uma pasta do PC
# para a pasta atual do disco; por isso cada subpasta e criada antes.
proc uftp_hd_dir {nome pc} {
	diskmanipulator chdir hda1 /UFTP
	catch {diskmanipulator mkdir hda1 $nome}
	diskmanipulator chdir hda1 /UFTP/$nome
	diskmanipulator import hda1 $pc
}

proc uftp_hd_import {} {
	global uftp_pc
	set ::power off
	diskmanipulator chdir hda1 /
	catch {diskmanipulator mkdir hda1 UFTP}
	foreach d {BIN INCLUDE LIBSRC SRC} {
		uftp_hd_dir $d $uftp_pc/$d
	}
	diskmanipulator chdir hda1 /UFTP
	diskmanipulator import hda1 $uftp_pc/ENV.BAT $uftp_pc/LEIAME.TXT
	diskmanipulator chdir hda1 /
	set ::power on
	puts "UFTP copiado para A:\\UFTP"
}

proc uftp_hd_make {} {
	set ::throttle off
	type_via_keybuf "A:\rCD \\UFTP\rENV A:\\UFTP\rCD SRC\rMAKE\r"
}

proc uftp_hd_clean {} {
	# caminho completo: se o CD falhar, o DEL nunca atinge a raiz do HD
	set k "A:\r"
	foreach e {C H BAT MAC REL TCO COM SYM OVL} {
		append k "DEL A:\\UFTP\\SRC\\*.$e\r"
	}
	type_via_keybuf $k
}

proc uftp_hd_all {} {
	uftp_hd_clean
	after realtime 15 {
		uftp_hd_import
		after time 25 uftp_hd_make
	}
}

proc uftp_hd_export {} {
	global uftp_pc uftp_tmp
	set ::throttle on
	set ::power off
	file delete -force $uftp_tmp
	file mkdir $uftp_tmp
	diskmanipulator chdir hda1 /UFTP/SRC
	diskmanipulator export hda1 $uftp_tmp
	diskmanipulator chdir hda1 /
	set ::power on
	foreach f [glob -nocomplain -directory $uftp_tmp *] {
		set n [string toupper [file tail $f]]
		if {$n eq "UFTP.COM" || $n eq "UNAPITST.COM" || [string match "UFTP?.OVL" $n]} {
			file copy -force $f $uftp_pc/$n
			puts "Copiado: $n"
		}
	}
}
