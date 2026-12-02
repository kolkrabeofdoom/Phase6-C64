// Ton auf dem SID: Musik und Effekte des Browserspiels.
//   Stimme 1: Bass (Sägezahn)
//   Stimme 2: Melodie (Rechteck) – oder der Ton eines Effekts
//   Stimme 3: Schlagzeug (Rauschen) – oder das Rauschen eines Effekts
// Der Abspieler hängt am 60-Hz-Interrupt des Kernals.
#ifndef SOUND_H
#define SOUND_H

#include "../core/types.h"

void snd_init(void);
// Effekt SND_* abspielen. Mehrere Effekte kurz hintereinander werden nacheinander gespielt.
void snd_play(u8 effect);
// Musik an/aus (beginnt immer am Anfang).
void snd_music(bool on);
// Die Musik wird mit jeder Ebene schneller.
void snd_set_level(u8 level);
// Ton insgesamt an/aus; Rückgabe: neuer Zustand.
bool snd_toggle(void);
extern bool snd_enabled;

#pragma compile("sound.c")

#endif
