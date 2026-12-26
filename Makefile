# TeXT - Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE)
#
#   make            TEXT.PRG (68000) and TXT030.PRG (68030 to 68060)
#   make TEXT.PRG   only that one
#   make test       runs test/run.py on the simulated Atari
#   make basic      basic/TEXTBAS.PRG, the BASIC version, to compare
#   make spide      spide/TEXT.PRG, for SpriNTtoMac: keyboard control and the looks of other systems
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
	@$(MAKE) -s -C $(SPASM) tools library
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

# for SpriNTtoMac: a 68030, everything with the keyboard, and the looks of other systems (Theme...). It has the same name as the other one
SPIDE = spide/TEXT.PRG
SPIDE_CPU = 68030
spide: $(SPIDE)
$(SPIDE): $(SRC) $(wildcard $(LIB)/*.c $(LIB)/*.h)
	@$(MAKE) -s -C $(SPASM) tools library
	@mkdir -p build/spide spide
	@cp $(SRC) build/spide/
	cd build/spide && $(BIN)/spform "-L$(LIB)" -with=hints,keyboard,themes,looks,glass TEXT.PRJ
	cd build/spide && $(BIN)/spcc -m$(SPIDE_CPU) @BUILD.RSP
	$(BIN)/spasm -quiet -nosym -DSTACK=$(STACK) -Ftos -tos-flags=7 -o $@ build/spide/BUILD.S
	@ls -l $@

clean:
	rm -rf build $(PRGS)

.PHONY: all test spide basic clean
