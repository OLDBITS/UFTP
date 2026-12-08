# Compilacao completa no HD (clean, import, make, espera o marcador, export)
set out "C:/Users/nivardo/AppData/Local/Temp/claude/188b55c7d79a8423/656be679-4b58-4719-94ce-970ddd1add66/scratchpad"
proc logscr {} {
	global out
	set f [open "$out/build.log" a]
	puts $f "-----"
	puts $f [get_screen]
	close $f
}
set ::lastscr ""
proc poll {n} {
	set s [get_screen]
	if {$s ne $::lastscr} { set ::lastscr $s; logscr }
	if {[regexp -line {^\s*MAKE complete} $s] || $n > 1000} {
		uftp_hd_export
		after time 60 { logscr; set f [open "$::out/build.done" w]; puts $f ok; close $f }
		return
	}
	after time 30 [list poll [expr {$n + 1}]]
}
source C:/FTP/UFTP/EMU/INICIA.TCL
set ::throttle off
after time 500 {
	uftp_hd_clean
	after time 120 {
		uftp_hd_import
		after time 120 {
			uftp_hd_make
			after time 60 [list poll 0]
		}
	}
}
