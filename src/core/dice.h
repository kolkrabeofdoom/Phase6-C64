// Würfelregeln (W6, explodierende Sechsen) – entspricht src/rules/dice.ts.
#ifndef DICE_H
#define DICE_H

#include "types.h"

#define HIT_THRESHOLD 5
#define CRIT_THRESHOLD 11

// Die Einzelwürfe für die Anzeige. Bit 7 = durch eine 6 nachgewürfelt.
// Würfe werden angehängt, bis dice_reset() den Speicher leert (die Engine tut das je Schritt);
// der zuletzt gemachte Wurf beginnt bei dice_last_start.
#define MAX_ROLLS 96
#define ROLL_EXPLODED 0x80
extern u8 dice_rolls[MAX_ROLLS];
extern u8 dice_roll_count;
extern u8 dice_last_start;
void dice_reset(void);

typedef struct {
	u8 normal_hits;
	u8 critical_hits;
} AttackRoll;

typedef struct {
	bool success;
	u8 max_roll;
} CheckRoll;

// Angriffswurf: je Würfel Summe ≥ 11 → kritisch, ≥ 5 → Treffer. (≤ 0 Würfel → kein Wurf)
AttackRoll roll_attack(i8 num_dice);

// Probe: Der höchste Würfel (inkl. Explosionen) muss den Zielwert erreichen.
CheckRoll roll_check(i8 num_dice, u8 target);

#pragma compile("dice.c")

#endif
