# TeXT: handover, 25 December 2026

From the agent that wrote TeXT. Work goes on in https://github.com/FrankBRetro/TeXT.
The owner wants to be asked before every commit or push.

## Where things are

| | |
|---|---|
| `TEXT.PRJ`, `*.C`, `*.H`, `*.FRM`, `LOW.S` | the C version, a SpIDE project |
| `TEXT.PRG`, `TXT030.PRG` | built, current |
| `basic/` | the BASIC version: `TEXTBAS.PRJ`, `TEXTBAS.BAS`, forms, `TEXTBAS.PRG` |
| `README.md`, `basic/README.md` | keys, STREX commands, source files, speed |
| `strex/` | example scripts |
| `test/run.py`, `test/run_basic.py` | tests on the simulator (`make test` runs the first) |
| `test/PORT.REX`, `test/bridge.py` | test of the STREX port |
| `handover/basic-speed.patch` | old: a prototype of what is in spasm now |
| `handover/speed.sh`, `SPEED.TXT` | the timings in `basic/README.md` |

`build/` is scratch: `make clean` deletes it.

## Finished

- C version 1.0: several windows, dialogs that do not block, find and
  replace, find in files in the background, CR/LF, LF and CR, word wrap to
  the window, GDOS fonts and printing, undo, clipboard, STREX port `TEXT.1`,
  long file names.
- Toolbar in the text window (New, Open, Save, Find, Files, Wrap), with a
  preference to do without it in new windows.
- BASIC version, a smaller editor for comparing speed. What it lacks is in
  its README.
- Both are built with the spasm that has the faster BASIC (INSERT and DELETE
  for arrays), the version after commit 7e12236. The BASIC version needs it.
- Tests, all on the simulator: 27 of 27 for `TEXT.PRG` and `TXT030.PRG`, 12
  of 12 for BASIC, 47 of 47 for the port.

## Never tried

Everything on a real AES. First: files dropped on the icons, sizing the
"Found" window, wrapping when a text window is sized, the real XGDOS (fonts,
and printing to PDF), and files dropped on a window by a desktop (VA_START and
VA_DRAGACCWIND are there, MultiTOS's own AP_DRAGDROP is not).

## Suggested, not asked for

- TeXT in package-scripts (build-all.sh, release-all.sh).
- The Files object in "Find in files", to choose a folder.

## Good to know

- The Makefile does not notice changes in spasm: `touch TEXT.PRJ`, then make.
- C style: braces on lines of their own, lined up. Drawing only through the
  VDI. No Line-A.
- `doc_event` in VIEW.C stands in front of the library's document hook, since
  a Key routine does not get the Shift state. `view_clean` writes the path
  into the library's document through `doc_path`, as there is no call for it.
  A change in lib/doc.c can break both.
- SpeedoGDOS answers vqt_fontinfo with more words than the manuals say:
  `big_vdi` in FONT.C has room for them. The library's own call has not.
