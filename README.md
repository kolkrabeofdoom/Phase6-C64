# Phase Six: NEXUS – Labyrinth für den C64

![Phase Six: NEXUS – Labyrinth, Diskettenedition für den Commodore 64: Spielschachtel und 5¼-Zoll-Diskette](docs/images/diskettenedition.png)

Portierung des Browserspiels [Phase6Revamped](https://github.com/kolkrabeofdoom/Phase6Revamped) auf den
Commodore 64. Geschrieben in C mit dem Compiler [Oscar64](https://github.com/drmortalwombat/oscar64).

**Das Regelwerk ist fest.** Der C64 rechnet nach denselben Regeln wie das Browserspiel – nicht „so ähnlich“,
sondern nachweislich gleich (siehe [Regelwerk-Schutz](#regelwerk-schutz)).

## Stand

| Schritt | Inhalt | Stand |
|---|---|---|
| 1 | Regelkern: Zufall, Würfel, Kampfwerte, Ebenenaufbau, Sicht, Monsterbewegung, Kampfablauf, Erkundungsablauf | ✅ fertig und geprüft |
| 2 | Karte: Zeichensatz mit Umlauten, Nebel, Bewegung, Fallen, Tagebuch, Ebenenwechsel, Tod und Neustart | ✅ spielbar (im Emulator geprüft) |
| 3 | Kampfbildschirm: Karten, Würfel, Aktionen, Reaktion, Protokoll | ✅ spielbar (im Emulator geprüft) |
| 4 | Spielstand auf Diskette (Inkarnationen, LP-Bonus, Erfolge), Seiten für Hilfe, Charakterwerte und Erfolge | ✅ in VICE geprüft, auch das Speichern |
| 5 | Effekte des Browserspiels und eigene Musik (drei Stücke) auf dem SID | ✅ im Emulator gemessen · Effekte in VICE probegehört |
| 6 | Titelbild als Mehrfarben-Grafik mit Textzeilen darunter | ✅ im Emulator geprüft |
| 7 | Probespiel auf echter Hardware | offen (bisher nur VICE; Joystick ungetestet) |

Das Spiel ist von Anfang bis Tod spielbar, mit Ton und mit der Vorschau an den Kampfaktionen (mittlerer Schaden,
Trefferchance, Chance fürs Entwaffnen und Ausweichen – als Tabellen aus den Formeln des Browserspiels, 460 Werte
gegen dessen Funktionen verglichen).
Nicht übernommen sind das Kampfprotokoll-Archiv und die Liste der besiegten Monster einer Ebene.

**Spielstand:** Die Datei `P6SAVE` auf der Diskette hält Inkarnationen, LP-Bonus, Erfolge und besiegte
Gegnertypen. Vorgemerkt wird bei einem neuen Erfolg, einem erstmals besiegten Gegnertyp und beim Tod; geschrieben wird,
sobald das nächste Meldungsfenster steht (bzw. beim Tod und auf dem Titelbild). Die Musik pausiert so lange. Ohne
Laufwerk oder mit schreibgeschützter Diskette läuft das Spiel ohne Spielstand weiter (Hinweis im Titelbild).
Das Lesen und Schreiben ist in VICE mit Original-ROMs von Hand geprüft. Die automatischen Tests decken es
nicht ab (kein lauffähiges Laufwerk im Emulator ohne Original-ROMs).

### Herunterladen

Fertige Dateien liegen unter [Releases](https://github.com/kolkrabeofdoom/Phase6-C64/releases):

| Datei | Wofür |
|---|---|
| `phase6-c64-<version>.d64` | Diskettenabbild – die empfohlene Fassung, denn nur mit Diskette gibt es einen Spielstand |
| `phase6-c64-<version>.prg` | Das Programm allein, zum direkten Starten (VICE-Autostart, Ultimate, SD2IEC). Der Spielstand landet auf dem Laufwerk 8, falls dort ein beschreibbarer Datenträger liegt – sonst läuft das Spiel ohne |

Den jeweils neuesten Stand von `main` gibt es zusätzlich an jedem CI-Lauf unter „Artifacts“.
Was sich von Version zu Version ändert, steht im [CHANGELOG](CHANGELOG.md).

### Starten

- **Diskette:** `phase6.d64` ins Laufwerk (oder im Emulator/Ultimate einbinden), dann `LOAD"*",8,1` und `RUN`.
- **Programmdatei:** `LOAD"PHASE6",8,1` und `RUN` – oder in VICE einfach aufs Fenster ziehen.

Gedacht ist das Spiel für PAL-Geräte; auf NTSC läuft es, die Musik klingt dort aber etwas höher und schneller.

### Steuerung

- **Bewegen:** Joystick in Port 2, Cursortasten oder `H` `J` `K` `L`
- **Bestätigen:** Feuerknopf, `RETURN` oder Leertaste
- **Kampf:** `1` Angriff, `2` Verschanzen, `3` Entwaffnen, `4` Zielen, `5` Gewaltig, `6` Item, Leertaste beendet
  die Runde; bei einem Angriff `A` ausweichen oder `T` Treffer einstecken. Mit dem Joystick: Aktion wählen, Feuer.
  Pausen zwischen den Zügen lassen sich mit einer Taste abkürzen.
- **IDDQD** eintippen: Unverwundbarkeit an/aus
- **Konami-Code** auf dem Titelbild: ↑ ↑ ↓ ↓ ← → ← → B A – mit dem Joystick zweimal Feuer statt B und A.
  Der Lauf beginnt dann unverwundbar.
- **Seiten:** `F1` Spielanleitung, `F3` Charakterwerte (nur im Spiel), `F5` Erfolge
- **Ton an/aus:** `F7` (auf dem Titelbild und auf der Karte)

## Bauen

Voraussetzung: Oscar64 (aus dem Quelltext mit `make -C make compiler`), für die Tests zusätzlich ein C-Compiler.

```
make                 # build/phase6.d64 und build/phase6.prg
make test            # Regelkern prüfen
make run             # in VICE starten
make music           # Musiktabellen neu erzeugen (braucht Python 3)
make title           # Titelbild neu umwandeln (braucht Python 3 mit Pillow und numpy)
```

### Veröffentlichen

Ein Tag `v…` auf `main` genügt: Der Workflow „Release“ prüft den Regelkern, baut beide Dateien und legt das
Release mit den Notizen aus `docs/releases/<tag>.md` an. Alternativ lässt er sich unter „Actions“ von Hand
starten (Versionsnummer eingeben, das Tag entsteht dann von selbst).

Liegt `oscar64` nicht im Pfad: `make OSCAR64=/pfad/zu/oscar64/bin/oscar64`. Die Texte (`src/ui/texts.c`) erzeugt `node tools/gen-texts.mjs`.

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
reichen bis **Ebene 100** (125 Monster, 101 Fallen). Zähler (Schritte, Kills) laufen bis 65 535, Inkarnationen bis 255,
der LP-Bonus aus dem letzten Leben ist auf 200 begrenzt.

## Titelbild

![Das Titelbild, umgerechnet auf die Farben und die Auflösung des C64](docs/images/titelbild-c64.png)

`tools/gen-title.py` rechnet die Vorlage (`docs/images/titelbild-vorlage.png`) in ein Mehrfarben-Bitmap um:
160 × 168 Punkte, 16 Farben, je Zelle Schwarz und drei weitere. Das Ergebnis liegt gepackt im Programm
(`src/ui/title_data.h`, rund 6,5 KB).

- **Bild und Text zugleich:** Oben steht die Grafik, die drei Zeilen darunter sind normaler Text. Umgeschaltet
  wird in jedem Bild in einer schwarzen Zeile dazwischen (`src/ui/title.c`).
- **Speicher:** Ausgepackt liegt das Bild im RAM unter dem Kernal (`$E000`). Der Platz des gepackten Bilds wird
  nach dem Start als Arbeitsspeicher weiterverwendet (Kartenpuffer, Textpuffer), der Stapel liegt im
  ungenutzten Bildschirmspeicher von BASIC – sonst hätte das Bild nicht mehr ins Programm gepasst.
- Auf dem Titelbild gehen `F1` (Anleitung), `F5` (Erfolge) und `F7` (Ton).

## Ton

**Effekte** stammen aus dem Browserspiel (`src/systems/Synth.ts` dort): dieselben Tonfolgen und Dauern der
15 Effekte, von `tools/gen-sound.mjs` in SID-Registerwerte umgerechnet (`src/ui/sound_data.h`).

**Die Musik ist eigens für den C64 geschrieben** – die acht Sekunden lange Schleife des Browserspiels trägt auf
dem SID nicht weit. Es gibt drei Stücke:

| Stück | Wo | Art |
|---|---|---|
| „Tiefe“ (41 s, d-Moll) | Titelbild | langsam und dunkel: gefilterter Bordun, Dreiecksmelodie mit Echo, flirrende Akkorde |
| „Sequenz“ (61 s, a-Moll) | im Spiel | Berliner Schule: laufende Sechzehntel-Sequenz mit Filterfahrt und Echo, darüber ein langsames Thema |
| „Vorstoß“ (61 s, e-Moll) | Game Over | treibend: Oktavbass, Schlagzeug, eingängiges Thema |

- **Quelle:** `tools/gen-music.py` enthält die Noten und Instrumente und erzeugt daraus `src/ui/music_data.h`
  (`make music`). Mit `python3 tools/gen-music.py --sid <ordner>` entstehen die Stücke zum Probehören als `.sid`.
- **Abspieler:** `src/ui/sound.c`, am 60-Hz-Interrupt. Er kann Pulsbreiten-Modulation, Vibrato, ein Arpeggio,
  Schlagzeug-Klangtabellen, einen Filterverlauf je Stück und setzt die Hüllkurve vor jeder Note zurück.
- **Tempo:** Das Spielstück wird wie im Original mit jeder Ebene schneller (Zeilenlänge 125 ms − 5 ms je Ebene,
  hier mindestens 67 ms). Titel- und Game-Over-Musik haben ein festes Tempo.
- **Effekte und Musik:** Effekte leihen sich Stimme 2 (Ton) und 3 (Rauschen); die Musik schweigt dort bis zu
  ihrer nächsten Note. Stimme 1 läuft durch.
- **Filter:** „Tiefe“ und „Sequenz“ leben vom Filter, und der klingt auf einem 6581 anders als auf einem 8580.
  Die Verläufe stehen in `gen-music.py` (`cutoff`). Frequenzen gelten für PAL.
- **Geprüft** ist per Aufnahme im Emulator, dass der Abspieler im Spiel dieselben Töne spielt wie die Hörproben
  und dass alle 15 Effekte mit passender Dauer und Tonhöhe erklingen (`tests/sound_check.c`).

## Compiler

Gebaut wird mit Oscar64 auf einem festen Stand (Commit `22408f2`, siehe `.github/workflows/ci.yml`) und mit
`-O1`. Beides hat einen Grund – die Prüfläufe haben zwei Compilerfehler aufgedeckt:

- Die letzte Version mit Versionsnummer (v1.32.273) erzeugt ab `-O1` falschen Code für die Kampf-Engine: Bei zwei
  aufeinanderfolgenden, ähnlichen Aufrufen landet ein Argument des zweiten im ersten. Aufgefallen ist es, weil der
  6502-Prüflauf der Kämpfe in 88 von 22 891 Zeilen abwich, während das PC-Programm stimmte.
- Der neuere Stand `22408f2` übersetzt die Engine richtig, stürzt aber bei `-O2` beim Übersetzen des Spiels ab
  (automatisches Inlining). Mit `-O1` läuft er durch.

Deshalb gilt: **Prüfläufe und Spiel werden mit demselben Compiler und denselben Schaltern übersetzt** (`OFLAGS`
im Makefile). Wer Compiler oder Schalter ändert, lässt zuerst `make test` laufen.

## Werkzeuge

- **Vorführmodus für Bildschirmtests:** `oscar64 -n -O1 -dDEMO -dDEMO_STOP=3 -dDEMO_SEED=3 src/main.c` baut ein
  Programm, in dem der Bot aus den Prüfläufen spielt und beim ersten Fenster der angegebenen Art stehen bleibt
  (1 Falle, 3 Tagebuch, 4 Sieg, 5 Ebene geschafft, 6 Tod, 7 Labyrinth-Ereignis); `-dDEMO_FIGHT_STEP=n` hält im Kampf vor der n-ten Eingabe an. In VICE mit
  `-limitcycles` und `-exitscreenshot` entsteht daraus ohne Zutun ein Bildschirmfoto.
- **Emulator:** VICE. Die Original-ROMs liegen VICE-Paketen oft nicht bei; für automatische
  Tests reichen die freien [Open ROMs](https://github.com/MEGA65/open-roms).

## Lizenz

Alles hier ist Open Source:

- **Code** (`src/`, `tests/`, `tools/`, Makefile): **GPL 3** oder später – Volltext in [COPYING](COPYING)
- **Musik, Grafiken, Spieltexte und Dokumentation:** **Creative Commons BY-NC-SA 4.0**

Namensnennung: „Kolkrabe of Doom“. Einzelheiten und die Abgrenzung stehen in [LICENSE.md](LICENSE.md).

![Werbeanzeige im Stil der Achtziger: „Das Abenteuer liegt unterm Weihnachtsbaum!“ – Phase Six: NEXUS – Labyrinth für den Commodore 64](docs/images/weihnachtswerbung.png)
