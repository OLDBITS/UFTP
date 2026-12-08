set out "C:/Users/nivardo/AppData/Local/Temp/claude/C--FTP-UFTP/7c102c84-acfa-40db-93de-b456d76510e6/scratchpad"
proc dump {n} {
	global out
	set f [open "$out/run_$n.txt" w]
	puts $f [get_screen]
	close $f
}
source C:/FTP/UFTP/EMU/INICIA.TCL
after time 400 {
	type_via_keybuf "A:\rCD \\UFTP\rUFTP\r"
	after time 25 { dump 1
		type_via_keybuf " "
		after time 8 { dump 2
			type_via_keybuf "\xf2"
			after time 3 { dump 3
				type_via_keybuf "\x1c"
				after time 2 { type_via_keybuf "\x1c"
					after time 2 { type_via_keybuf "\x1c"
						after time 2 { type_via_keybuf "\x1f"
							after time 2 { type_via_keybuf "\r"
								after time 4 { dump 4; puts FIM }
							}
						}
					}
				}
			}
		}
	}
}
