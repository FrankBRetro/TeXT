; SpIDE form
form find "Find and replace" dialog 424 168 remember key=on_first_key
label l1 16 16 72 16 "Find:"
edit text 96 16 312 16 "" max=39
label l2 16 40 72 16 "Replace:"
edit with 96 40 312 16 "" max=39
check exact 16 72 136 16 "Match case"
check words 168 72 136 16 "Whole words"
button prev 16 104 120 16 "Previous" click=on_find_prev
button next 152 104 120 16 "Find next" default click=on_find_next
button close 288 104 120 16 "Close" cancel
button one 16 136 120 16 "Replace" click=on_replace
button all 152 136 120 16 "Replace all" click=on_replace_all
label told 288 136 120 16 ""
