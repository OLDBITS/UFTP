# Refresh no remoto: conecta, fecha boas-vindas, seta direita pela matriz (linha 8 bit 7) para o remoto, captura, depois File > Refresh.
set ::log [open "C:/Users/nivardo/AppData/Local/Temp/claude/188b55c7d79a8423/656be679-4b58-4719-94ce-970ddd1add66/scratchpad/refr5_log.txt" w]
proc L {m} { puts $::log $m; flush $::log }
proc snap {n} { set f [open "C:/Users/nivardo/AppData/Local/Temp/claude/188b55c7d79a8423/656be679-4b58-4719-94ce-970ddd1add66/scratchpad/refr5_$n.txt" w]; puts $f [get_screen]; close $f; L "snap $n ok" }
proc tap {row bit secs} { keymatrixdown $row $bit; after time $secs [list keymatrixup $row $bit] }
L "inicio"
reset
after time 30 { L "30 s: cd"; type_via_keybuf "cd \\UFTP\\SRC\r" }
after time 33 { L "33 s: UFTP"; type_via_keybuf "UFTP\r" }
after time 42 { L "42 s: F2"; tap 6 0x40 0.1 }
after time 44 { L "44 s: Right"; type_via_keybuf "\x1c" }
after time 46 { L "46 s: Return (Connect)"; type_via_keybuf "\r" }
after time 49 { L "49 s: host"; type_via_keybuf "ftp.funet.fi" }
after time 51 { L "51 s: Tab x5"; type_via_keybuf "\x09\x09\x09\x09\x09" }
after time 53 { L "53 s: espaco"; type_via_keybuf " " }
after time 55 { L "55 s: Tab x3"; type_via_keybuf "\x09\x09\x09" }
after time 59 { L "59 s: Return (conectar)"; type_via_keybuf "\r" }
after time 75 { L "75 s: Return (fecha boas-vindas)"; tap 7 0x80 0.1 }
after time 77 { L "77 s: seta direita (matriz 8 0x80)"; tap 8 0x80 0.1 }
after time 79 { snap 1_foco }
after time 81 { L "81 s: F2"; tap 6 0x40 0.1 }
after time 83 { L "83 s: Down x6"; tap 8 0x20 0.1 }
after time 84 { tap 8 0x20 0.1 }
after time 85 { tap 8 0x20 0.1 }
after time 86 { tap 8 0x20 0.1 }
after time 87 { tap 8 0x20 0.1 }
after time 88 { tap 8 0x20 0.1 }
after time 90 { snap 2_menu }
after time 92 { L "92 s: Return (Refresh)"; tap 7 0x80 0.1 }
after time 95 { snap 3_depois }
after time 97 { L "fim" }
