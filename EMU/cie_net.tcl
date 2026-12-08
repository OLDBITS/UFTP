# UFTP 1.11 no CIEL com o HD e a SM-X WiFi (mesmo padrao do test_unapi.tcl). Nao importa nada: so roda o que ja esta no HD.
set ::throttle off
catch {set smxwifi-emulatedesp32-link-enabled true}
proc snap {n} {
	set f [open "C:/Users/nivardo/AppData/Local/Temp/claude/188b55c7d79a8423/656be679-4b58-4719-94ce-970ddd1add66/scratchpad/cie_$n.txt" w]
	puts $f [get_screen]
	close $f
}
after time 34 { type_via_keybuf "cd \\UFTP\\SRC\r"; after time 2 { type_via_keybuf "UFTP\r" ; set ::throttle on } }
after time 45 [list snap 1_splash]
after time 60 [list snap 2_painel]
after time 70 { type_via_keybuf "\xf2"; after time 2 { type_via_keybuf "\x1c"; after time 2 { type_via_keybuf "\x1f\x1f"; after time 2 { type_via_keybuf "\r" } } } }
after time 80 [list snap 3_favorites]
after time 85 { type_via_keybuf "\r" }
after time 120 [list snap 4_conectando]
after time 180 [list snap 5_depois]
