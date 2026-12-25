# TeXT - Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE)
#
#   make            TEXT.PRG (68000) and TXT030.PRG (68030 to 68060)
#   make TEXT.PRG   only that one
#   make test       runs test/run.py on the simulated Atari
#   make basic      basic/TEXTBAS.PRG, the BASIC version, to compare
#   make clean
#
# TeXT is a SpIDE project. It is built with spcc and spasm from the spasm
# project beside this folder (SPASM to change that), so that all it needs is
# this computer's C compiler. TEXT.PRJ opens in SpIDE on the Atari too.

SPASM  ?= ../spasm
PYTHON ?= python3
BIN     = $(abspath $(SPASM))/bin
LIB     = $(abspath $(SPASM))/lib
SRC     = $(wildcard *.C *.H *.S *.FRM *.IMG) TEXT.PRJ
STACK   = 16384
PRGS    = TEXT.PRG TXT030.PRG

all: $(PRGS)

FLAGS_TEXT   =
FLAGS_TXT030 = -m68030

%.PRG: $(SRC)
	@test -x $(BIN)/spcc || $(MAKE) -C $(SPASM) tools library
	@mkdir -p build/$*
	@cp $(SRC) build/$*/
	cd build/$* && $(BIN)/spform "-L$(LIB)" TEXT.PRJ
	cd build/$* && $(BIN)/spcc $(FLAGS_$*) @BUILD.RSP
	$(BIN)/spasm -quiet -nosym -DSTACK=$(STACK) -Ftos -tos-flags=7 -o $@ build/$*/BUILD.S
	@ls -l $@

test: TEXT.PRG
	$(PYTHON) -W ignore test/run.py "$(abspath $(SPASM))" TEXT.PRG

basic:
	@mkdir -p build/basic
	@cp basic/*.BAS basic/*.FRM basic/*.PRJ build/basic/
	cd build/basic && $(BIN)/spform "-L$(LIB)" TEXTBAS.PRJ && $(BIN)/spcc @BUILD.RSP
	$(BIN)/spasm -quiet -nosym -DSTACK=$(STACK) -Ftos -tos-flags=7 -o basic/TEXTBAS.PRG build/basic/BUILD.S
	@ls -l basic/TEXTBAS.PRG

clean:
	rm -rf build $(PRGS)

.PHONY: all test basic clean
