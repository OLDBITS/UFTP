# Abre o openMSX para avaliacao: boot no HD e roda o UFTP (A:\UFTP\UFTP.COM)
source C:/FTP/UFTP/EMU/INICIA.TCL
set ::throttle off
after time 400 {
	set ::throttle on
	type_via_keybuf "A:\rCD \\UFTP\rUFTP\r"
}
