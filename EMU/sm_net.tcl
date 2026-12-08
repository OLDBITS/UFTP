# Teste: maquina padrao (CIEL) + extensao SMXWiFi_local + link emulado; so o UFTP. Checa a abertura.
set ::throttle off
ext SMXWiFi_local
catch {set smxwifi-emulatedesp32-link-enabled true}
reset
proc snap {n} { set f [open "C:/Users/nivardo/AppData/Local/Temp/claude/188b55c7d79a8423/656be679-4b58-4719-94ce-970ddd1add66/scratchpad/sm_$n.txt" w]; puts $f [get_screen]; close $f }
after time 34 { type_via_keybuf "cd \\UFTP\\SRC\r"; after time 2 { type_via_keybuf "UFTP\r"; set ::throttle on } }
after time 48 [list snap 1_splash]
