; SpIDE form
form seek "Find in files" dialog 488 200 remember key=on_first_key
label l1 16 16 64 16 "Find:"
edit text 88 16 384 16 "" max=48
label l2 16 40 64 16 "Folder:"
edit folder 88 40 296 16 "" max=78
button browse 400 40 72 16 "Choose" click=on_browse
label l3 16 64 64 16 "Files:"
edit mask 88 64 384 16 "*.*" max=48
label l4 88 80 384 16 "Several: *.C *.H *.S"
check below 16 112 200 16 "Folders inside it too" checked
check exact 232 112 112 16 "Match case"
check words 352 112 120 16 "Whole words"
label told 16 136 456 16 ""
button go 104 168 120 16 "Search" default click=on_search
button close 264 168 120 16 "Close" cancel
