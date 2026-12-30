# Oscar64 uses its own runtime and headers. Keep them with the compiler.
OSCAR_BIN := $(realpath $(shell command -v oscar64))
ifneq ($(wildcard $(HOME)/opt/oscar64/bin/oscar64),)
OSCAR ?= $(HOME)/opt/oscar64
else
OSCAR ?= $(patsubst %/bin/oscar64,%,$(OSCAR_BIN))
endif
OSCAR_INC = $(OSCAR)/include$(if $(wildcard $(OSCAR)/include/oscar64/crt.h),/oscar64)
VICE ?= x64sc
PYTHON ?= python3
PY = $(PYTHON) -I -B
OSC = "$(OSCAR)/bin/oscar64" -i="$(OSCAR_INC)" -i=src -i=assets -i=build/gen
FLAGS = -tm=c64 -dNUM_IRQS=20 -O1 -Oi -Oa
CART = -tf=crt -dBANKI -dJEST_TLO -dTLO_SEKCJE
LOGIC = $(sort $(wildcard src/logic/*.c))
SOURCES = src/main.c $(LOGIC) $(wildcard src/logic/*.h src/c64/*.h src/c64/*.c assets/*.h assets/*.inc)
IMAGE = build/pooyan.crt
ARTIFACTS = $(IMAGE) build/pooyan.asm build/pooyan.lbl build/pooyan.map

.PHONY: all check-oscar resources test check verify package smoke clean test-tables test-sprites test-logic test-sound test-code
.DELETE_ON_ERROR:

all: $(ARTIFACTS)
	$(PY) tools/layout.py build/pooyan

check-oscar:
	@test -n "$(OSCAR)" && test -x "$(OSCAR)/bin/oscar64" && test -f "$(OSCAR_INC)/crt.h" || \
		{ echo "Set OSCAR to the directory containing bin/oscar64 and include/ (see docs/build.md)." >&2; exit 1; }

build:
	mkdir -p $@

$(ARTIFACTS) &: $(SOURCES) src/c64/banki.tsv tools/banks.py Makefile | build check-oscar resources
	$(PY) tools/banks.py
	$(OSC) $(FLAGS) $(CART) -o=$(IMAGE) src/main.c

test-code: all
	$(PY) tests/register_x.py build/pooyan.asm
	$(PY) tests/temporaries.py build/pooyan.asm
	$(PY) tests/zero_page.py build/pooyan.asm
	$(PY) tests/checks.py

test-logic: build/game-tests
	./build/game-tests

build/game-tests: tests/game.c tests/rom_test.h $(LOGIC) $(wildcard src/logic/*.h) assets/tables.inc Makefile | build
	$(CC) -std=c99 -O1 -DHOST -Isrc/logic -Iassets tests/game.c $(LOGIC) -o $@

test-tables: | build check-oscar
	$(OSC) $(FLAGS) -i=tests -e -o=build/tables.prg tests/tables.c
	! $(OSC) $(FLAGS) -i=tests -e -dSKIP_BYTE -o=build/skip.prg tests/tables.c > build/skip.log 2>&1
	grep -q 'Emulation result 1$$' build/skip.log
	grep -q 'R 29982, ROMW 29444, expected 29444' build/skip.log

test-sound: | build check-oscar
	$(CC) -std=c99 -O1 -DHOST -Isrc -Iassets tests/sound.c src/c64/dzwiek.c -o build/sound-tests
	./build/sound-tests
	$(OSC) $(FLAGS) -e -dDZW_TEST -o=build/sound.prg tests/sound.c
	! $(OSC) $(FLAGS) -e -dDZW_TEST -dEXTRA_WRITE -o=build/extra.prg tests/sound.c > build/extra.log 2>&1
	grep -q 'SID checksum 49376, expected 57455' build/extra.log
	grep -q 'Emulation result 1$$' build/extra.log

test-sprites: | build check-oscar
	$(OSC) $(FLAGS) -e -o=build/sprites.prg tests/sprites.c > build/sprites.log
	$(PY) tests/sprites.py assets/sprites.h build/sprites.log
	$(OSC) $(FLAGS) -e -dMOVE_ONE_SPRITE -o=build/shifted.prg tests/sprites.c > build/shifted.log
	$(PY) tests/sprites.py assets/sprites.h build/shifted.log --expect-change

test: test-code test-logic test-sound test-tables test-sprites

# These two work without the compiler or the game resources.
verify package: | build
	$(PY) tools/release.py $@

check: test
	$(PY) tools/release.py check

resources:
	$(PY) tools/resources.py

smoke: all
	$(PY) tests/vice.py "$(VICE)"

clean:
	rm -rf build
