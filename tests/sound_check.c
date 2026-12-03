// Spielt alle Effekte nacheinander (je zwei Sekunden Abstand), danach die Musik des Spiels.
// Mit -dSONG=n nur das Stück n, ohne Effekte.
// Zum Aufnehmen im Emulator: x64sc -sounddev wav -soundarg aufnahme.wav …
#include <c64/vic.h>
#include "../src/ui/sound.h"

static void wait(unsigned char frames)
{
	while (frames--)
		vic_waitFrame();
}

int main(void)
{
	snd_init();
#ifndef SONG
#define SONG 1
	wait(50);
	for (unsigned char i = 0; i < 15; i++)
	{
		vic.color_border = i;
		snd_play(i);
		wait(100);
	}
	snd_set_level(1);
#endif
	// SONG wählt das Stück (0 Intro, 1 Spiel, 2 Game Over); es läuft, bis der Emulator endet
	snd_music(SONG);
	for (;;) ;
	return 0;
}
