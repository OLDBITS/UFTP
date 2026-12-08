# UFTP 1.11 no CIEL Expert-Turbo + SM-X WiFi: abre o UFTP, vai a Favorites e conecta ao 1o favorito (ftp.funet.fi, anonymous)
machine CIEL_Expert-Turbo
ext SMXWiFi_local
ext Microsol_CDX-2_2D
ext msxdos2
diska C:/FTP/MSXDOS244
diskb C:/FTP/UFTP
reset
set ::throttle off
proc snap {nome} {
	set f [open "C:/Users/nivardo/AppData/Local/Temp/claude/188b55c7d79a8423/656be679-4b58-4719-94ce-970ddd1add66/scratchpad/ufp_$nome.txt" w]
	puts $f [get_screen]
	close $f
}
proc seq {lst} {
	if {[llength $lst] == 0} { puts FIM; return }
	set c [lindex $lst 0]
	set rest [lrange $lst 1 end]
	eval [lindex $c 1]
	after time [lindex $c 0] [list seq $rest]
}
seq {
	{40 {type_via_keybuf "B:\rUFTP\r"}}
	{10 {snap 1_splash}}
	{2 {type_via_keybuf " "}}
	{4 {snap 2_painel}}
	{2 {type_via_keybuf "\xf2"}}
	{2 {type_via_keybuf "\x1c"}}
	{2 {type_via_keybuf "\x1f\x1f"}}
	{2 {type_via_keybuf "\r"}}
	{3 {snap 3_favorites}}
	{2 {type_via_keybuf "\r"}}
	{30 {snap 4_conectando}}
	{60 {snap 5_depois}}
}
