; SpIDE form
form main "Text" document 640 336 open=main_open close=main_close draw=main_draw load=main_load save=main_save resize=main_resize front=main_front files=*.*
label status 8 28 624 16 ""
toolbar bar 0 0 640 24 "New\nOpen\nSave\n-\nFind\nFiles\n-\nWrap!" across=stretch click=main_bar_click
