# Refresh: conecta ao ftp.funet.fi, foca o painel remoto e testa File > Refresh (item 7 do menu File). Captura antes e depois.
set ::log [open "C:/Users/nivardo/AppData/Local/Temp/claude/188b55c7d79a8423/656be679-4b58-4719-94ce-970ddd1add66/scratchpad/refr_log.txt" w]
proc L {m} { puts $::log $m; flush $::log }
proc snap {n} { set f [open "C:/Users/nivardo/AppData/Local/Temp/claude/188b55c7d79a8423/656be679-4b58-4719-94ce-970ddd1add66/scratchpad/refr_$n.txt" w]; puts $f [get_screen]; close $f; L "snap $n ok" }
L "inicio"
reset
after time 30 { L "30 s: cd"; type_via_keybuf "cd \\UFTP\\SRC\r" }
after time 33 { L "33 s: UFTP"; type_via_keybuf "UFTP\r" }
after time 42 { L "42 s: F2"; keymatrixdown 6 0x40; after time 0.1 { keymatrixup 6 0x40 } }
after time 44 { L "44 s: Right"; type_via_keybuf "\x1c" }
after time 46 { L "46 s: Return (Connect)"; type_via_keybuf "\r" }
after time 49 { L "49 s: host"; type_via_keybuf "ftp.funet.fi" }
after time 51 { L "51 s: Tab x5 (Anonymous)"; type_via_keybuf "\x09\x09\x09\x09\x09" }
after time 53 { L "53 s: espaco"; type_via_keybuf " " }
after time 55 { L "55 s: Tab x3 (Connect)"; type_via_keybuf "\x09\x09\x09" }
after time 59 { L "59 s: Return (conectar)"; type_via_keybuf "\r" }
after time 75 { snap 1_conectado }
after time 77 { L "77 s: Return (fecha boas-vindas)"; type_via_keybuf "\r" }
after time 79 { L "79 s: Tab (foco no remoto)"; type_via_keybuf "\x09" }
after time 81 { snap 2_antes }
after time 83 { L "83 s: F2 (menu File)"; keymatrixdown 6 0x40; after time 0.1 { keymatrixup 6 0x40 } }
after time 85 { L "85 s: Down x6 (ate Refresh)"; type_via_keybuf "\x1f\x1f\x1f\x1f\x1f\x1f" }
after time 87 { snap 3_menu_refresh }
after time 89 { L "89 s: Return (Refresh)"; type_via_keybuf "\r" }
after time 92 { snap 4_depois }
after time 94 { L "fim"; close $::log; exit }
