# Tentativa (padrao DASHBRD): UFTP 1.11 com SMXWiFi_local, so 1 acao por etapa, captura antes da proxima.
set ::log [open "C:/Users/nivardo/AppData/Local/Temp/claude/188b55c7d79a8423/656be679-4b58-4719-94ce-970ddd1add66/scratchpad/tent_log.txt" w]
proc L {m} { puts $::log $m; flush $::log }
proc snap {n} { set f [open "C:/Users/nivardo/AppData/Local/Temp/claude/188b55c7d79a8423/656be679-4b58-4719-94ce-970ddd1add66/scratchpad/tent_$n.txt" w]; puts $f [get_screen]; close $f; L "snap $n ok" }
set ::throttle off
L "inicio"
ext SMXWiFi_local
catch {set smxwifi-emulatedesp32-link-enabled true}
L "ext e link ok"
reset
L "reset"
after time 30 { L "30 s: cd e UFTP"; type_via_keybuf "cd \\UFTP\\SRC\r" }
after time 34 { L "34 s: UFTP"; type_via_keybuf "UFTP\r" }
after time 40 { snap 1_splash }
after time 60 { snap 2_depois }
after time 62 { L "fim"; close $::log; exit }
