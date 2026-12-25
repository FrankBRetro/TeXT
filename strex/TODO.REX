/* TODO.REX - looks for a word in all files of a folder and those inside it,
   and writes the places into a new text.
   RX TODO C:\SRC\MYPROG            looks for TODO in *.C *.H *.S
   RX TODO C:\SRC\MYPROG FIXME *.*  looks for FIXME in all of them */
options results
parse arg folder word files
if folder = '' then do
   say 'Usage: TODO folder [word] [files]'
   exit 10
end
if word = '' then word = 'TODO'
if files = '' then files = '*.C *.H *.S'
address 'TEXT.1'
'FINDFILES "'word'"' folder '"'files'" BELOW'
if rc \= 0 then do
   'ERROR'
   say result
   exit 10
end
many = result
'FOUND'
list = result
'NEW'
'TEXT' word 'in' folder':' many 'lines'
'NEWLINE'
'NEWLINE'
'TEXT "'list'"'
'CURSOR START'
'ACTIVATE'
say many 'lines'
