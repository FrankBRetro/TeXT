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
sees differs less than this. "Before" is the BASIC version as it was before
spasm got its faster BASIC.

| | C | BASIC | | before |
|---|---|---|---|---|
| load and wrap | 1189 | 1805 | 1.5 x | 4705 |
| type a letter at the top | 15 | 31 | 2.1 x | 42 |
| type a letter at the end | 12 | 22 | 1.8 x | 29 |
| Return at the top | 30 | 193 | 6.4 x | 448 |
| cursor down | 16 | 23 | 1.4 x | 33 |
| the same, scrolling | 24 | 34 | 1.4 x | 48 |
| draw the whole window | 42 | 58 | 1.4 x | 81 |
| wrap off | 520 | 188 | 0.4 x | 259 |
| find the last word | 1414 | 1656 | 1.2 x | 6018 |
| replace 1741 words | 3714 | 10943 | 2.9 x | 18877 |
| save | 484 | 781 | 1.6 x | 8573 |
| type a letter, lines of 400 letters | 15 | 49 | 3.3 x | 107 |
| Return, lines of 400 letters | 32 | 740 | 23.1 x | 1417 |

Return is the slow one: the version in BASIC works out the rows of the whole
text again after each new line, where the C version does that for the lines
that changed. The array itself no longer matters, since `INSERT` and `DELETE`
move the lines below in one go.

A loop that fills an array of bytes and adds them up takes 1.9 times the
instructions of the same loop in C, and 1.3 times with `OPTION CHECK OFF`.
