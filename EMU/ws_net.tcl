# UFTP 1.11 no CIEL com a extensao Wi-Fi configurada: abre UFTP, F2 > Command > Favorites, captura a lista, conecta ao 1o favorito.
set ::throttle off
proc snap {n} { set f [open "C:/Users/nivardo/AppData/Local/Temp/claude/188b55c7d79a8423/656be679-4b58-4719-94ce-970ddd1add66/scratchpad/ws_$n.txt" w]; puts $f [get_screen]; close $f }
after time 34 { type_via_keybuf "cd \\UFTP\\SRC\r"; after time 2 { type_via_keybuf "UFTP\r"; set ::throttle on } }
after time 48 [list snap 1_splash]
after time 56 [list snap 2_painel]
after time 58 { type_via_keybuf "\xf2" }
after time 61 [list snap 3_menu]
after time 62 { type_via_keybuf "\x1c" }
after time 64 { type_via_keybuf "\x1f\x1f" }
after time 66 { type_via_keybuf "\r" }
after time 70 [list snap 4_favorites]
after time 72 { type_via_keybuf "\r" }
after time 110 [list snap 5_conectando]
after time 170 [list snap 6_depois]
