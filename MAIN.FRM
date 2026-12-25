; SpIDE form
form main "Text" document 640 336 open=main_open close=main_close draw=main_draw load=main_load save=main_save resize=main_resize front=main_front files=*.*
label status 8 28 624 16 ""
toolbar bar 0 0 640 24 "=NEW.IMG ~New\n=OPEN.IMG ~Open\n=SAVE.IMG ~Save\n-\n=FIND.IMG ~Find and replace\n=FINDIN.IMG ~Find in files\n-\n=WRAP.IMG ~Wrap lines!" across=stretch click=main_bar_click
