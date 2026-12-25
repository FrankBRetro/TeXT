; SpIDE form
form prefs "Preferences" dialog 408 252
box b1 16 16 376 104 "New documents"
check wrap 32 32 344 16 "Wrap long lines at the window's edge"
label l1 32 60 120 16 "Lines end with"
radio crlf 160 60 216 16 "CR/LF  (Atari, DOS)"
radio lf 160 76 216 16 "LF  (Unix, macOS)"
radio cr 160 92 216 16 "CR  (old Mac)"
label l2 16 136 144 16 "A tab is as wide as"
combo tab 176 136 64 16 "2\n3\n4\n8" max=2
label l3 256 136 72 16 "spaces"
check soft 16 160 376 16 "The Tab key types spaces instead"
check indent 16 180 376 16 "New lines start below the last one"
check bar 16 200 376 16 "New windows have a toolbar"
button ok 88 228 96 16 "OK" default click=on_prefs
button cancel 224 228 96 16 "Cancel" cancel
