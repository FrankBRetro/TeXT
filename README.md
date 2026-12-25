# TeXT

A plain text editor for Atari compatible computers: GEM, MultiTOS, and fonts
and printing from XGDOS.

Copyright (c) 2026 Francis C Bullen. MIT licence (see `LICENSE`).

- As many windows as the AES has, each with its own text.
- Nothing blocks. Dialogs, alerts and file selectors are windows; other
  programs go on beside them, and you can go on typing beside most of them.
  With nothing to do TeXT takes no processor time.
- Find and replace, and a search in files that runs in the background.
- Long file names, with spaces, where the system and the drive have them;
  8.3 names elsewhere.
- Files with CR/LF, LF or CR line ends keep them; each can be changed.
- A toolbar for what is used most; a preference leaves it out of new windows.
- Word wrap to the width of the window. It changes the display, never the
  file.
- Fonts from XGDOS, SpeedoGDOS or another GDOS, and printing in the
  background: with XGDOS each print is a PDF file.
- A STREX port, `TEXT.1`.

## Programs

| Program | For |
|---|---|
| `TEXT.PRG` | every Atari |
| `TXT030.PRG` | 68030 and up: Falcon, TT, 68040 |

TeXT calculates with whole numbers only, so an FPU would not help it.
One file is all that is needed. The preferences go into `TEXT.INF` beside it.
The screen has to be 640 pixels wide or more.

## Keys

| Key | |
|---|---|
| arrows; with Shift | move; select |
| Control left, right | a word |
| Control up, down | a page (also Page Up and Down on PC keyboards) |
| Clr Home; with Shift | start; end of the text |
| Control Backspace, Delete | erase a word |
| Undo or ^Z; Shift Undo or ^Y | undo; redo |
| F3, ^G; Shift F3, ^D | find the next, the previous one |
| Esc | give up the selection |
| ^F, ^E, ^L | find and replace, find in files, go to line |
| ^T, ^K | word wrap, font |
| ^W, ^U | next window, close |

A double click selects a word; Shift and a click selects up to there.

The line below the title shows the cursor's line and column, the line ends,
and whether the text is wrapped. `(mixed)` means that the file had more than
one kind of line end: saving gives it the one that is shown.

In the file selector you can type a name of up to 40 letters, or a folder, a
path or a mask. Longer names can be clicked.
Files dropped on TeXT's icon are opened.

## Find in files

Give a folder and one or more masks (`*.C *.H`). *Choose* opens a file
selector: any file in the folder you want will do. Double-click a line that
was found to go there. Files with zero bytes in them (programs, pictures) are
passed over. A text that is open and has unsaved changes is searched as it is
in its window. The search stops after 2000 lines.

## STREX

With MultiTOS, MagiC or another multitasking system and STREX's `REXXD.PRG`,
scripts talk to `ADDRESS 'TEXT.1'`. Where EdWord has the same command it has
the same name. RC is 0, 5 (not possible now, or not found), 10 (it failed) or
20 (no such command); `ERROR` gives the reason.

| Command | |
|---|---|
| `NEW`, `OPEN name` | |
| `SAVE`, `SAVEAS name` | without asking, also over a file that exists. Names with spaces go `"in quotes"` |
| `CLOSE [FORCE]`, `QUIT [FORCE]` | FORCE: changes are given up |
| `TEXTS`, `USE name` | the open texts; brings one to the front |
| `FILENAME`, `MODIFIED`, `VERSION` | |
| `TEXT words` | types them; in quotes, spaces at the start count. `'0a'x` is a new line |
| `NEWLINE`, `ERASE` | ERASE: the selection |
| `CUT`, `COPY`, `PASTE`, `SELECTALL`, `UNDO`, `REDO` | |
| `CURSOR [START\|END\|LINESTART\|LINEEND]` | without a word: line and column |
| `GOTOLINE n`, `LINES`, `LINE [n]` | LINE gives the text of a line |
| `SELECTION`, `GETTEXT` | |
| `FINDTEXT words`, `FINDNEXT`, `FINDPREV` | selects it; RC 5 if there is none |
| `REPLACEALL /old/new/` | any sign for `/`; gives how many |
| `MATCHCASE ON\|OFF`, `WHOLEWORDS ON\|OFF` | for scripts' searches |
| `FINDFILES text folder [files] [BELOW]` | answers when it is done: how many lines. `"in quotes"` if there are spaces |
| `FOUND` | those lines: `path:line:text` |
| `EOL [CRLF\|LF\|CR]`, `WRAP [ON\|OFF]` | |
| `FONT ["name" [points]]` | the start of a name is enough |
| `PRINT`, `ACTIVATE` | |

`MENU`, `KEY`, `TYPE`, `FORMS`, `CONTROLS`, `GET`, `SET` and `CLICK` work the
menus and dialogs, as in every program made with SpIDE's form library.

Examples are in `strex`: `HELLO.REX`, `LINEENDS.REX` (other line ends for a
list of files) and `TODO.REX` (a search in files, written into a new text).

## Building

    make            both programs
    make test       tests TEXT.PRG on the simulated Atari (needs python3)

TeXT is a SpIDE project, built with spcc and spasm from `../spasm` (`SPASM=`
to change that), so it needs only this computer's C compiler. `TEXT.PRJ`
opens in SpIDE too.

| File | |
|---|---|
| `TEXT.C` | start, menus, preferences, the status line, files from the desktop |
| `BUFFER.C` | the text, with a gap where it is changed; undo |
| `LAYOUT.C` | rows and word wrap |
| `VIEW.C` | a window: drawing, cursor, keys, mouse, loading and saving |
| `FONT.C`, `PRINT.C` | GDOS |
| `SEARCH.C`, `FILES.C` | find and replace; find in files |
| `CLIP.C`, `REXX.C`, `LOW.S` | clipboard (`SCRAP.TXT`), STREX port, assembler |
| `*.FRM` | the forms, as SpIDE's designer has them |

## What has been tested

On 25 December 2026, on the simulated Atari of the spasm project only
(a 68000 with simulated GEMDOS and GEM), with a simulated GDOS that has two
outline fonts and a printer:

- `make test`: 25 tests, among them random editing compared with a model of
  the text and with a complete new drawing of the window, in colour,
  monochrome, with 8x8, 8x16 and 10x20 system fonts and with an outline font;
  and that no dialog stops other programs.
- `test/PORT.REX`, 47 checks of the port, and the example scripts, with
  STREX's own interpreter (`test/bridge.py`).

**Not tried yet:** a real AES (Hatari, MagiC or a real Atari), the real XGDOS
and SpeedoGDOS, printing to a PDF file, and files dropped by a desktop.
`RX PORT.REX C:\TEMP` runs the port's test there.
