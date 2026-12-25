; SpIDE form
form goto "Go to line" dialog 264 88 key=on_first_key
label l1 16 16 96 16 "Line:"
edit line 120 16 128 16 "" max=9
button ok 24 56 96 16 "Go" default click=on_goto
button close 144 56 96 16 "Close" cancel
