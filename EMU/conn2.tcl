# Conectar: etapa 2 = preencher host, marcar Anonymous login, capturar ANTES de Connect.
set ::log [open "C:/Users/nivardo/AppData/Local/Temp/claude/188b55c7d79a8423/656be679-4b58-4719-94ce-970ddd1add66/scratchpad/conn2_log.txt" w]
proc L {m} { puts $::log $m; flush $::log }
proc snap {n} { set f [open "C:/Users/nivardo/AppData/Local/Temp/claude/188b55c7d79a8423/656be679-4b58-4719-94ce-970ddd1add66/scratchpad/conn2_$n.txt" w]; puts $f [get_screen]; close $f; L "snap $n ok" }
L "inicio"
reset
after time 30 { L "30 s: cd"; type_via_keybuf "cd \\UFTP\\SRC\r" }
after time 33 { L "33 s: UFTP"; type_via_keybuf "UFTP\r" }
after time 42 { L "42 s: F2"; keymatrixdown 6 0x40; after time 0.1 { keymatrixup 6 0x40 } }
after time 44 { L "44 s: Right"; type_via_keybuf "\x1c" }
after time 46 { L "46 s: Return (Connect)"; type_via_keybuf "\r" }
after time 49 { L "49 s: host"; type_via_keybuf "ftp.funet.fi" }
after time 51 { snap 1_host }
after time 53 { L "53 s: Tab x5 ate Anonymous"; type_via_keybuf "\x09\x09\x09\x09\x09" }
after time 55 { L "55 s: espaco marca Anonymous"; type_via_keybuf " " }
after time 57 { snap 2_anon }
after time 59 { L "fim"; close $::log; exit }
