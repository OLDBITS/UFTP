# Teste 1: UFTP 1.11 no CIEL Expert-Turbo SEM a extensao SM-X WiFi. Espera o prompt B:> antes de digitar.
machine CIEL_Expert-Turbo
ext Microsol_CDX-2_2D
ext msxdos2
diska C:/FTP/MSXDOS244
diskb C:/FTP/UFTP
reset
set ::throttle off
proc snap {nome} {
	set f [open "C:/Users/nivardo/AppData/Local/Temp/claude/188b55c7d79a8423/656be679-4b58-4719-94ce-970ddd1add66/scratchpad/t1_$nome.txt" w]
	puts $f [get_screen]
	close $f
}
proc esperapronto {n} {
	if {[regexp {B:.>\s*$} [get_screen]] || $n > 600} {
		type_via_keybuf "UFTP\r"
		after time 12 [list snap a_splash]
		after time 14 [list snap b_depois]
		after time 40 [list snap c_final]
		puts FIM
		return
	}
	after time 1 [list esperapronto [expr {$n + 1}]]
}
after time 5 [list esperapronto 0]
