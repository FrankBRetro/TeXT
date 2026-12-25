# TeXT in BASIC

The editor again in one BASIC file for spcc, to compare it with the C version.
Copyright (c) 2026 Francis C Bullen. MIT licence, see `../LICENSE`.

`make basic` in the folder above builds `TEXTBAS.PRG`. Files whose names it is given at
the start are opened, and ^O opens others.

It has windows, the three kinds of line ends, word wrap, selecting with the
mouse, the clipboard, find and replace, and go to line. It does not have undo,
selecting with the keyboard, find in files, GDOS fonts, printing, preferences
or a STREX port, and it writes over a file directly when it saves. A file with
mixed line ends counts as CR/LF if it has any.

## Speed

Instructions in thousands on the simulated 68000, 25 December 2026, with a
file of 100 KB in 1588 lines. The work of the VDI and AES is not in them: on
a real machine both versions need the same time for that on top, so what one
sees differs less than this.

| | C | BASIC | |
|---|---|---|---|
| load and wrap | 1340 | 4712 | 3.5 x |
| type a letter at the top | 14 | 35 | 2.5 x |
| type a letter at the end | 14 | 30 | 2.1 x |
| Return at the top | 30 | 440 | 15 x |
| cursor down | 15 | 34 | 2.2 x |
| the same, scrolling | 23 | 48 | 2.1 x |
| draw the whole window | 31 | 81 | 2.6 x |
| wrap off | 492 | 259 | 0.5 x |
| find the last word | 1418 | 6006 | 4.2 x |
| replace 1741 words | 4214 | 17522 | 4.2 x |
| save | 676 | 8575 | 12.7 x |

With lines of 400 letters, typing takes 7 times as long as in C and Return
47 times.

The same loop over an array of bytes in both languages: BASIC needs 2.7 times
the instructions of C, and 1.6 times with `OPTION CHECK OFF`. The rest of the
difference is the design: BASIC keeps an array of lines, so a new line moves
all lines below it, where the C version has a gap in its text.
