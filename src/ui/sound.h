// Ton auf dem SID: eigene Musik der C64-Fassung und die Effekte des Browserspiels.
// Die Musik nutzt alle drei Stimmen; Effekte leihen sich Stimme 2 (Ton) und Stimme 3 (Rauschen),
// die Musik schweigt dort dann bis zur nächsten Note.
// Der Abspieler hängt am 60-Hz-Interrupt des Kernals.
#ifndef SOUND_H
#define SOUND_H

#include "../core/types.h"

void snd_init(void);
// Effekt SND_* abspielen. Mehrere Effekte kurz hintereinander werden nacheinander gespielt.
void snd_play(u8 effect);
// Musikstücke (Reihenfolge wie in tools/gen-music.py)
enum { MUSIC_INTRO, MUSIC_GAME, MUSIC_OVER, MUSIC_NONE = 255 };
// Stück wählen; ein laufendes Stück spielt weiter, ein anderes beginnt am Anfang.
void snd_music(u8 song);
// Das Spielstück wird mit jeder Ebene schneller.
void snd_set_level(u8 level);
// Musik anhalten (die Töne klingen aus) bzw. weiterspielen – für die Zeit, in der das Laufwerk
// arbeitet. Beim Anhalten wird gewartet, bis laufende Effekte verklungen sind.
void snd_pause(bool on);
// Ton insgesamt an/aus (das gewählte Stück setzt beim Einschalten neu ein); Rückgabe: neuer Zustand.
bool snd_toggle(void);
extern bool snd_enabled;

#pragma compile("sound.c")

#endif
