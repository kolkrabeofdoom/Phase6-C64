// Ein kompletter Lauf als Zustandsmaschine – entspricht src/rules/explorationEngine.ts.
//
// Ablauf eines Schritts (Reihenfolge ist Teil der Regeln):
//   Wand? → Zähler „Wand-Umarmer“ · sonst: Bewegung → Schrittzähler (Ebene 1, Schritt 10:
//   Labyrinth-Ereignis) → Ambient-Ereignis (5 %) → Sicht → Monster ziehen → Falle (hat Vorrang,
//   beendet die Prüfung) → Monster (Kampf) → Tagebuch → Ausgang (nur wenn alle Monster besiegt).
#ifndef RUN_H
#define RUN_H

#include "types.h"
#include "combat.h"
#include "level.h"
#include "engine.h"

#define WALL_HUG_ACHIEVEMENT_AT 50
#define SHIFT_EVENT_STEP 10
#define TRAP_REVEAL_DELAY 600

// Was die Erkundung gerade unterbricht (Bewegung ist dann gesperrt)
enum { BLOCK_NONE, BLOCK_TRAP, BLOCK_COMBAT, BLOCK_JOURNAL, BLOCK_VICTORY, BLOCK_LEVEL_COMPLETE, BLOCK_DEATH };

enum { DIR_UP, DIR_DOWN, DIR_LEFT, DIR_RIGHT };

// Ambient-Ereignisse: zwei Geräusche, vier Texte
enum { AMBIENT_SCRAPE, AMBIENT_WHISPER, AMBIENT_TEXT_FIRST, AMBIENT_COUNT = 6, AMBIENT_GOD_ON = 6, AMBIENT_GOD_OFF, AMBIENT_KONAMI };

typedef struct {
	bool started;
	u8 level;
	Player player;
	u8 found_journals;         // Anzahl gefundener Tagebuchseiten dieser Ebene
	u8 initial_journal_count;
	u16 step_counter;          // Schritte im ganzen Lauf
	u16 wall_hug_counter;
	bool shift_event_triggered;
	bool shift_overlay;        // Labyrinth-Ereignis (Ebene 1, Schritt 10) wird angezeigt
	u8 killed_this_level;
	u16 total_kills;
	u8 incarnation;

	u8 blocker;
	// BLOCK_TRAP
	bool trap_revealed;
	bool trap_success;
	bool trap_absorbed;        // IDDQD: zugeschnappt, aber nicht verletzt
	u8 trap_damage;
	// BLOCK_COMBAT
	u8 combat_type;
	bool combat_elite;
	// BLOCK_JOURNAL
	u8 journal_id;
	// BLOCK_VICTORY
	u8 victory_healed;
	bool victory_level_cleared;
	// BLOCK_LEVEL_COMPLETE
	u8 cleared_level;
} RunState;

extern RunState run;
// true: Nach TRAP_REVEAL_DELAY ms run_reveal_trap() aufrufen.
extern bool run_reveal_pending;

// Neuer Lauf: Basiswerte + LP-Bonus aus dem letzten Leben. Noch keine Ebene erzeugt.
void run_create(u8 incarnation, u8 kill_bonus);
// Spielstart: Ebene 1 erzeugen.
void run_start(void);
bool run_can_move(void);
// Ein Schritt in Richtung DIR_*.
void run_move(u8 dir);
// Falle aufdecken: Schaden anwenden bzw. Erfolg „Glück im Unglück“.
void run_reveal_trap(void);
void run_close_shift(void);
// Aktuelle Meldung bestätigen (Falle, Tagebuch, Sieg, Ebenenwechsel).
void run_dismiss(void);
// Kampfende übernehmen: Spielerwerte aus `combat`.
void run_end_combat(bool won);
// IDDQD: Unverwundbarkeit an/aus.
void run_toggle_god_mode(void);
// Konami-Code: Der Lauf beginnt unverwundbar.
void run_activate_konami(void);

#pragma compile("run.c")

#endif
