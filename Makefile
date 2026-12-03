# Phase Six: NEXUS – C64
#
#   make          baut build/phase6.prg und das Diskettenabbild build/phase6.d64
#   make test     prüft den Regelkern gegen das Browserspiel (PC und 6502-Emulator)
#   make tables   erzeugt src/core/tables.h neu (braucht Node.js)
#   make run      startet das Programm in VICE
#
# OSCAR64 zeigt auf den Compiler (https://github.com/drmortalwombat/oscar64).

OSCAR64 ?= oscar64
CC ?= cc
X64 ?= x64sc
# Prüfläufe und Spiel werden mit denselben Schaltern übersetzt – nur so sagt der Vergleich etwas
# über den Code aus, der wirklich läuft. Warum -O1: siehe README, Abschnitt „Compiler“.
OFLAGS ?= -n -O1
SHELL := /bin/bash

CORE := src/core/rng.c src/core/dice.c src/core/combat.c src/core/level.c src/core/engine.c src/core/run.c src/core/bot.c
SOURCES := $(wildcard src/*.c src/*.h src/core/*.c src/core/*.h src/ui/*.c src/ui/*.h)

# Prüfläufe: Name, Vergleichsdatei, Beschreibung
TRACES := rules combats runs
REF_rules := tests/reference/rules-500.txt.gz
REF_combats := tests/reference/combats-600.txt.gz
REF_runs := tests/reference/runs-150.txt.gz
WHAT_rules := 500 Seeds (Ebenen, Sicht, Monster, Kampfwerte, Fallen)
WHAT_combats := 600 komplette Kämpfe
WHAT_runs := 150 komplette Läufe bis zum Tod

.PHONY: all test test-host test-6502 tables music title run clean

all: build/phase6.d64

build:
	mkdir -p build

# Ein Aufruf erzeugt beides: das Programm und eine Diskette (1541) mit dem Programm als erster Datei
build/phase6.d64 build/phase6.prg &: $(SOURCES) | build
	$(OSCAR64) $(OFLAGS) -d64=build/phase6.d64 -o=build/phase6.prg src/main.c

test: test-host test-6502

# Derselbe Quelltext, übersetzt für den PC
test-host: | build
	@for t in $(TRACES); do \
		$(CC) -std=c99 -Wall -Wextra -Werror -Wno-unknown-pragmas -O2 -o build/trace_$$t tests/trace_$$t.c $(CORE) || exit 1; \
	done
	@./build/trace_rules | cmp - <(gzip -dc $(REF_rules)) && echo "PC:   $(WHAT_rules) – zeichengleich mit dem Browserspiel"
	@./build/trace_combats | cmp - <(gzip -dc $(REF_combats)) && echo "PC:   $(WHAT_combats) – zeichengleich mit dem Browserspiel"
	@./build/trace_runs | cmp - <(gzip -dc $(REF_runs)) && echo "PC:   $(WHAT_runs) – zeichengleich mit dem Browserspiel"

# … und für den 6502, ausgeführt im Emulator von Oscar64 (dauert etwa eine Minute)
test-6502: | build
	@$(call run6502,rules) | cmp - <(gzip -dc $(REF_rules)) && echo "6502: $(WHAT_rules) – zeichengleich mit dem Browserspiel"
	@$(call run6502,combats) | cmp - <(gzip -dc $(REF_combats)) && echo "6502: $(WHAT_combats) – zeichengleich mit dem Browserspiel"
	@$(call run6502,runs) | cmp - <(gzip -dc $(REF_runs)) && echo "6502: $(WHAT_runs) – zeichengleich mit dem Browserspiel"

run6502 = $(OSCAR64) -e $(OFLAGS) -o=build/trace_$(1).prg tests/trace_$(1).c | grep -v -e "^Running emulation" -e "^Emulation result"

tables:
	node tools/gen-tables.mjs

music:
	python3 tools/gen-music.py

title:
	python3 tools/gen-title.py

run: build/phase6.d64
	$(X64) build/phase6.d64

clean:
	rm -rf build
