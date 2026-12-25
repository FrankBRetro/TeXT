/* HELLO.REX - TeXT's STREX port in a nutshell: a new text with three lines.
   Run it with:  RX HELLO */
options results
address 'TEXT.1'
'VERSION'
name = result
'NEW'
'TEXT Hello from STREX!'
'NEWLINE'
'TEXT This was typed by a script into' name
'NEWLINE'
'TEXT "    and quotes keep the spaces at the start."'
'ACTIVATE'
