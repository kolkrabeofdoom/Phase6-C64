// Spielt alle Effekte nacheinander (je zwei Sekunden Abstand), danach vier Sekunden Musik.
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
	wait(50);
	for (unsigned char i = 0; i < 15; i++)
	{
		vic.color_border = i;
		snd_play(i);
		wait(100);
	}
	snd_set_level(1);
	snd_music(true);
	wait(200);
	snd_music(false);
	for (;;) ;
	return 0;
}
