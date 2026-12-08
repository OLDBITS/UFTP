# Igual ao avalia.tcl (throttle normal ao digitar) + teste das F-teclas com capturas PNG
set out "C:/Users/nivardo/AppData/Local/Temp/claude/188b55c7d79a8423/7c102c84-acfa-40db-93de-b456d76510e6/scratchpad"
proc logm {m} { global out; set f [open "$out/key_log.txt" a]; puts $f $m; close $f }
proc shot {nome} { global out; catch {screenshot "$out/key_$nome.png"} r; logm "shot $nome" }
proc press {row mask} { keymatrixdown $row $mask; after time 0.5 [list keymatrixup $row $mask] }
proc step {} {
	if {[llength $::q] == 0} { logm FIM; return }
	set c [lindex $::q 0]
	set ::q [lrange $::q 1 end]
	if {[catch {eval [lindex $c 1]} err]} { logm "ERRO: $err" }
	after time [lindex $c 0] step
}
set ::q {
	{6 {press 8 1}}
	{8 {shot 01_bar_noshift}}
	{1 {keymatrixdown 6 1}}
	{3 {shot 02_bar_shift}}
	{1 {keymatrixup 6 1}}
	{2 {press 6 0x80}}
	{3 {shot 03_F3}}
	{1 {press 7 4}}
	{2 {shot 04_F3_esc}}
	{1 {press 7 1}}
	{3 {shot 05_F4}}
	{1 {press 7 4}}
	{2 {shot 06_F4_esc}}
	{1 {keymatrixdown 6 1; press 6 0x80}}
	{3 {shot 07_F8; keymatrixup 6 1}}
	{2 {keymatrixdown 6 1; press 7 1}}
	{3 {shot 08_F9; keymatrixup 6 1}}
	{2 {press 6 0x20}}
	{3 {shot 09_F1_help}}
	{1 {press 7 4}}
	{2 {shot 10_final}}
}
source C:/FTP/UFTP/EMU/INICIA.TCL
set ::throttle off
after time 400 {
	set ::throttle on
	type_via_keybuf "A:\rCD \\UFTP\rUFTP\r"
	after time 14 step
}
