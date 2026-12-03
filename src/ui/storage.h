// Spielstand auf Diskette: Inkarnationen, LP-Bonus, Erfolge, besiegte Gegnertypen.
// Entspricht dem dauerhaften Teil von src/systems/storage.ts des Browserspiels.
#ifndef STORAGE_H
#define STORAGE_H

#include "../core/types.h"

typedef struct {
	u8 incarnations;
	u8 kill_bonus;      // LP-Bonus fürs nächste Leben = Kills des letzten Lebens
	u16 achievements;   // Bit n = ACH_n freigeschaltet
	u8 defeated_types;  // Bit n = Gegnertyp n schon einmal besiegt
} SaveData;

extern SaveData save;
// false, wenn das Laufwerk fehlt oder die Diskette sich nicht beschreiben lässt
extern bool save_works;

// Beim Programmstart: Spielstand lesen (fehlt er, gelten Anfangswerte).
void save_load(void);

// Die folgenden Aufrufe merken die Änderung nur vor. Geschrieben wird mit save_flush – in einem
// ruhigen Moment (Meldungsfenster, Tod, Titelbild), denn solange das Laufwerk arbeitet, steht die Musik.
void save_flush(void);

// Erfolg freischalten. Rückgabe: true, wenn er neu ist.
bool save_unlock(u8 achievement);
bool save_has(u8 achievement);
// Besiegten Gegnertyp merken. Rückgabe: true, wenn inzwischen alle Typen besiegt sind.
bool save_defeated(u8 enemy_type);
// Tod: Inkarnation +1, LP-Bonus = Kills dieses Lebens.
void save_death(u16 kills);

#pragma compile("storage.c")

#endif
