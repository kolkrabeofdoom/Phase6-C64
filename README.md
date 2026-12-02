# Phase Six: NEXUS – Labyrinth für den C64

Portierung des Browserspiels [Phase6Revamped](https://github.com/kolkrabeofdoom/Phase6Revamped) auf den
Commodore 64. Geschrieben in C mit dem Compiler [Oscar64](https://github.com/drmortalwombat/oscar64).

**Das Regelwerk ist fest.** Der C64 rechnet nach denselben Regeln wie das Browserspiel – nicht „so ähnlich“,
sondern nachweislich gleich (siehe [Regelwerk-Schutz](#regelwerk-schutz)).

## Stand

| Schritt | Inhalt | Stand |
|---|---|---|
| 1 | Regelkern: Zufall, Würfel, Kampfwerte, Ebenenaufbau, Sicht, Monsterbewegung, Kampfablauf, Erkundungsablauf | ✅ fertig und geprüft |
| 2 | Karte: Zeichensatz mit Umlauten, Nebel, Bewegung | offen |
| 3 | Kampfbildschirm | offen |
| 4 | Tagebuch, Erfolge, Inkarnationen, Spielstand auf Diskette | offen |
| 5 | Musik und Effekte auf dem SID | offen |
| 6 | Probespiel auf echter Hardware | offen |

`build/phase6.prg` zeigt zurzeit fertig aufgebaute Ebenen zum Durchblättern (Labyrinth, Monster `M`,
Tagebuchseiten `?`, Ausgang `X`). Spielen kann man noch nicht.

## Bauen

Voraussetzung: Oscar64 (aus dem Quelltext mit `make -C make compiler`), für die Tests zusätzlich ein C-Compiler.

```
make                 # build/phase6.prg
make test            # Regelkern prüfen
make run             # in VICE starten
```

Liegt `oscar64` nicht im Pfad: `make OSCAR64=/pfad/zu/oscar64/bin/oscar64`.

## Regelwerk-Schutz

Der Regelkern in `src/core/` ist eine Übertragung von `src/rules/` aus dem Browserspiel. Derselbe C-Quelltext
wird zweimal übersetzt und geprüft:

1. **für den PC** – als schneller Test,
2. **für den 6502** – ausgeführt im Emulator von Oscar64, also mit genau dem Maschinencode, der auf dem C64 läuft.

Geprüft wird in drei Stufen, jeweils zeichengleich gegen eine Aufzeichnung aus dem Browserspiel
(`tests/reference/`):

| Prüflauf | Inhalt | Umfang |
|---|---|---|
| `rules` | Für die Seeds 1–500 derselbe Ablauf wie der Golden-Master-Test des Browserspiels: je drei Ebenen (Labyrinth, Monster, Tagebuch, Fallen, zwölf Schritte Sicht und Monsterbewegung), zwölf Kampfabläufe, fünf Fallen | 76 000 Zeilen |
| `combats` | 600 komplette Kämpfe, Schritt für Schritt: jede Meldung, jeder Würfel, jeder Ton, jede Animation und der komplette Zustand nach jedem Schritt | 22 891 Zeilen |
| `runs` | 150 komplette Läufe bis zum Tod (1599 Kämpfe, bis Ebene 9): jeder Schritt mit Position, Leben, Monstern, Sicht, Unterbrechung und Ereignissen | 65 573 Zeilen |

Die Kämpfe und Läufe steuert derselbe Bot wie in den Tests des Browserspiels.

**Meldungen:** Der Regelkern erzeugt keine Texte, sondern Meldungsnummern mit Zahlen (`src/core/messages.h`).
`tests/reference/messages.json` ordnet jeder Nummer das Muster des Originaltexts zu; der Vergleich stellt sicher,
dass der C64 an jeder Stelle dieselbe Meldung mit denselben Zahlen ausgibt.

### Wie der C64 ohne Gleitkomma dasselbe rechnet

- **Zufall:** derselbe Generator (mulberry32) mit 32-Bit-Ganzzahlen. `floor(random() * n)` wird exakt als
  Ganzzahlrechnung nachgebildet.
- **Wahrscheinlichkeiten:** `random() < 0.25` wird zum Vergleich mit einer vorberechneten 32-Bit-Schwelle.
- **Sicht:** Das Original wirft 361 Strahlen mit Sinus und Kosinus. `tools/gen-tables.mjs` führt genau diese
  Schleife einmal aus und legt die getroffenen Zellen als Tabelle ab (66 verschiedene Wege). Zwei Strahlen
  hängen wegen der Gleitkomma-Rundung von der Spalte des Spielers ab; auch das bildet die Tabelle ab.
- Die Tabellen stehen in `src/core/tables.h` und werden mit `make tables` neu erzeugt.

### Abweichung vom Original

Das Browserspiel kennt keine Obergrenze für die Ebene. Auf dem C64 sind die Listen fest dimensioniert und
reichen bis **Ebene 100** (125 Monster, 101 Fallen). Zähler (Schritte, Kills) laufen bis 65 535.

## Werkzeuge

- Compiler: Oscar64, in CI auf einen festen Stand gesetzt.
- Emulator für Bildschirmtests: VICE. Die Original-ROMs liegen VICE-Paketen oft nicht bei; für automatische
  Tests reichen die freien [Open ROMs](https://github.com/MEGA65/open-roms).
