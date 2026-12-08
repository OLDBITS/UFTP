# Conectar ao ftp.funet.fi: etapa 1 = abrir o dialogo Connect e capturar. Uma acao por etapa.
set ::log [open "C:/Users/nivardo/AppData/Local/Temp/claude/188b55c7d79a8423/656be679-4b58-4719-94ce-970ddd1add66/scratchpad/conn_log.txt" w]
proc L {m} { puts $::log $m; flush $::log }
proc snap {n} { set f [open "C:/Users/nivardo/AppData/Local/Temp/claude/188b55c7d79a8423/656be679-4b58-4719-94ce-970ddd1add66/scratchpad/conn_$n.txt" w]; puts $f [get_screen]; close $f; L "snap $n ok" }
proc tap {row bit secs} { keymatrixdown $row $bit; after time $secs [list keymatrixup $row $bit] }
L "inicio"
reset
after time 30 { L "30 s: cd"; type_via_keybuf "cd \\UFTP\\SRC\r" }
after time 33 { L "33 s: UFTP"; type_via_keybuf "UFTP\r" }
after time 42 { L "42 s: F2 (menu File)"; tap 6 0x40 0.1 }
after time 44 { snap 1_menu }
after time 46 { L "46 s: Right (Command)"; type_via_keybuf "\x1c" }
after time 48 { snap 2_command }
after time 50 { L "50 s: Return (Connect to server)"; type_via_keybuf "\r" }
after time 53 { snap 3_dialogo }
after time 55 { L "fim"; close $::log; exit }
