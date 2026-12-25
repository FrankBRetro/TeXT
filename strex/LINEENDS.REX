/* LINEENDS.REX - gives files other line ends.
   RX LINEENDS LF C:\SRC\MAIN.C C:\SRC\MAIN.H
   The first word is CRLF (Atari, DOS), LF (Unix, macOS) or CR (old Mac). */
options results
parse upper arg kind files
if kind \= 'CRLF' & kind \= 'LF' & kind \= 'CR' then do
   say 'Usage: LINEENDS CRLF|LF|CR file file ...'
   exit 10
end
address 'TEXT.1'
do while files \= ''
   parse var files name files
   'OPEN' name
   if rc \= 0 then do
      'ERROR'
      say name':' result
      iterate
   end
   'EOL'
   old = result
   if old = kind then say name 'has' kind 'already'
   else do
      'EOL' kind
      'SAVE'
      if rc = 0 then say name':' old '->' kind
      else say name 'could not be saved'
   end
   'CLOSE FORCE'
end
