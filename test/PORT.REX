/* PORT.REX - tests TeXT's STREX port. With TeXT and REXXD running:
   RX PORT folder      a folder this script may write a few files into */
options results
parse arg dir
if dir = '' then dir = 'C:'
address 'TEXT.1'
good = 0; bad = 0
f = dir'\PORT.TXT'

'NEW';                               call want 'NEW', 0
'TEXT one two three';                call want 'TEXT', 0
'NEWLINE';                           call want 'NEWLINE', 0
'TEXT "  four"';                     call want 'TEXT in quotes', 0
'LINE 2';                            call is 'LINE 2', '  four'
'LINES';                             call is 'LINES', '2'
'CURSOR';                            call is 'CURSOR', '2 7'
'CURSOR START';                      call want 'CURSOR START', 0
'FINDTEXT TWO';                      call want 'FINDTEXT', 0
'SELECTION';                         call is 'SELECTION', 'two'
'TEXT 2';                            call want 'TEXT replaces the selection', 0
'LINE 1';                            call is 'LINE 1', 'one 2 three'
'UNDO';                              call want 'UNDO', 0
'LINE 1';                            call is 'LINE 1 after UNDO', 'one two three'
'REDO';                              call want 'REDO', 0
'LINE 1';                            call is 'LINE 1 after REDO', 'one 2 three'
'FINDTEXT nowhere';                  call want 'FINDTEXT of what is not there', 5
'REPLACEALL ,e,EE,';                 call is 'REPLACEALL', '3'
'GETTEXT';                           call is 'GETTEXT', 'onEE 2 thrEEEE'||'0a'x||'  four'
'EOL LF';                            call want 'EOL', 0
'EOL';                               call is 'EOL?', 'LF'
'EOL XX';                            call want 'EOL with nonsense', 10
'WRAP OFF';                          call want 'WRAP OFF', 0
'WRAP ON';                           call want 'WRAP ON', 0
'MODIFIED';                          call is 'MODIFIED', '1'
'SAVEAS' f;                          call want 'SAVEAS', 0
'MODIFIED';                          call is 'MODIFIED after SAVEAS', '0'
'FILENAME';                          call is 'FILENAME', f
'CLOSE';                             call want 'CLOSE', 0
'OPEN' f;                            call want 'OPEN', 0
'EOL';                               call is 'EOL of the file', 'LF'
'LINES';                             call is 'LINES of the file', '2'
'FINDFILES four' dir'\ PORT.TXT';    call is 'FINDFILES', '1'
'FOUND';                             call is 'FOUND', f':2:four'
'FINDFILES x' dir'\NOSUCH.DIR';      call want 'FINDFILES in no folder', 10
'OPEN' dir'\NOSUCH.TXT';             call want 'OPEN of nothing', 10
'ERROR';                             call is 'ERROR', 'There is no such file.'
'GOTOLINE 2';                        call want 'GOTOLINE', 0
'GOTOLINE 99';                       call want 'GOTOLINE 99', 5
'MENU Find and replace';             call want 'MENU', 0
'FORMS';                             call is 'FORMS', 'find'||'0a'x||'main'
'SET find.text thr';                 call want 'SET', 0
'CLICK Find next';                   call want 'CLICK', 0
'SELECTION';                         call want 'SELECTION', 0
'CLICK Close';                       call want 'CLICK Close', 0
'NONSENSE';                          call want 'NONSENSE', 20
'CLOSE FORCE';                       call want 'CLOSE FORCE', 0
say good 'good,' bad 'bad'
if bad > 0 then exit 10
exit 0

want:
   if rc = arg(2) then good = good + 1
   else do; bad = bad + 1; say 'BAD' arg(1)': RC is' rc', not' arg(2); end
   return
is:
   if rc = 0 & result == arg(2) then good = good + 1
   else do; bad = bad + 1; say 'BAD' arg(1)': RC' rc', RESULT <'result'>, not <'arg(2)'>'; end
   return
