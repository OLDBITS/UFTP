# Teste de rede: CIEL Expert-Turbo + SM-X WiFi (ESPUNAPI_IO.rom) + UNAPITST.COM ftp.funet.fi 21
machine CIEL_Expert-Turbo
ext SMXWiFi_local
ext Microsol_CDX-2_2D
ext msxdos2
diska C:/FTP/MSXDOS244
diskb C:/FTP/UFTP
reset
set ::throttle off
after time 40 {
	type_via_keybuf "B:\rUNAPITST ftp.funet.fi 21\r"
	after time 60 {
		set f [open "/net_1.txt" w]
		puts $f [get_screen]
		close $f
		puts "FIM"
	}
}
