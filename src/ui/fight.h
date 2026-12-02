// Kampfbildschirm: spielt den Kampf gegen das Monster aus run.combat_type / run.combat_elite.
// Die Regeln stecken in core/engine.c – hier werden nur Ereignisse abgespielt und Eingaben
// entgegengenommen.
#ifndef FIGHT_H
#define FIGHT_H

#include "../core/types.h"

// Rückgabe: true = Sieg. Der Endzustand des Spielers steht danach in combat.player.
bool fight_play(void);

#pragma compile("fight.c")

#endif
