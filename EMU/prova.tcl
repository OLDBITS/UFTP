# Prova: UFTP no CIEL, uma acao por etapa, captura antes da proxima. Sem ext, throttle ligado.
set ::log [open "C:/Users/nivardo/AppData/Local/Temp/claude/188b55c7d79a8423/656be679-4b58-4719-94ce-970ddd1add66/scratchpad/prova_log.txt" w]
proc L {m} { puts $::log $m; flush $::log }
proc snap {n} { set f [open "C:/Users/nivardo/AppData/Local/Temp/claude/188b55c7d79a8423/656be679-4b58-4719-94ce-970ddd1add66/scratchpad/prova_$n.txt" w]; puts $f [get_screen]; close $f; L "snap $n ok" }
L "inicio"
reset
L "reset feito"
after time 30 { L "30 s: cd"; type_via_keybuf "cd \\UFTP\\SRC\r" }
after time 33 { snap 1_cd }
after time 35 { L "35 s: UFTP"; type_via_keybuf "UFTP\r" }
after time 47 { snap 2_uftp }
after time 49 { screenshot "C:/Users/nivardo/AppData/Local/Temp/claude/188b55c7d79a8423/656be679-4b58-4719-94ce-970ddd1add66/scratchpad/prova_uftp.png"; L "49 s: png salvo" }
after time 51 { L "fim"; close $::log; exit }
