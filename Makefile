# Phase Six: NEXUS – C64
#
#   make          baut build/phase6.prg
#   make test     prüft den Regelkern gegen das Browserspiel (PC und 6502-Emulator)
#   make tables   erzeugt src/core/tables.h neu (braucht Node.js)
#   make run      startet das Programm in VICE
#
# OSCAR64 zeigt auf den Compiler (https://github.com/drmortalwombat/oscar64).

OSCAR64 ?= oscar64
CC ?= cc
X64 ?= x64sc

CORE := src/core/rng.c src/core/dice.c src/core/combat.c src/core/level.c
SOURCES := $(wildcard src/*.c src/*.h src/core/*.c src/core/*.h)
REFERENCE := tests/reference/rules-500.txt.gz

.PHONY: all test test-host test-6502 tables run clean

all: build/phase6.prg

build:
	mkdir -p build

build/phase6.prg: $(SOURCES) | build
	$(OSCAR64) -n -O2 -o=$@ src/main.c

test: test-host test-6502

# Derselbe Quelltext, übersetzt für den PC
test-host: | build
	$(CC) -std=c99 -Wall -Wextra -Wno-unknown-pragmas -O2 -o build/trace_rules tests/trace_rules.c $(CORE)
	./build/trace_rules > build/rules-host.txt
	gzip -dc $(REFERENCE) | cmp - build/rules-host.txt
	@echo "PC:   500 Seeds zeichengleich mit dem Browserspiel"

# … und für den 6502, ausgeführt im Emulator von Oscar64
test-6502: | build
	$(OSCAR64) -e -n -O2 -o=build/trace_rules.prg tests/trace_rules.c | grep -v -e "^Running emulation" -e "^Emulation result" > build/rules-6502.txt
	gzip -dc $(REFERENCE) | cmp - build/rules-6502.txt
	@echo "6502: 500 Seeds zeichengleich mit dem Browserspiel"

tables:
	node tools/gen-tables.mjs

run: build/phase6.prg
	$(X64) -autostartprgmode 1 build/phase6.prg

clean:
	rm -rf build
