#include "title.h"
#include "screen.h"
#include <c64/vic.h>

#ifdef DEMO
// Der Vorführmodus für Bildschirmtests überspringt das Titelbild; der Spielbot braucht den Platz.
// Übrig bleibt nur der Arbeitsspeicher, der sonst im gepackten Bild liegt.
u8 title_blob[WORK_TEXT + TEXT_BUFFER_SIZE];

void title_init(void)
{
}

void title_show(void)
{
	scr_clear();
}

void title_frame(void)
{
}
#else
#include "title_data.h"

// Wohin das Bild ausgepackt wird: RAM unter dem Kernal. Schreiben geht dorthin ohne Umschalten,
// und der Videochip liest immer das RAM. Gelesen wird von dort nie – der Entpacker merkt sich
// die letzten 256 Bytes in einem eigenen Fenster.
#define BITMAP ((u8 *)0xe000)
#define MATRIX ((u8 *)0xfc00)
#define WINDOW ((u8 *)0xcc00)   // frei: hinter Zeichensatz und Bildschirm

// Videochip-Register für die beiden Modi
#define CTRL1_BITMAP 0x3b
#define CTRL1_TEXT 0x1b
#define CTRL2_MULTICOLOR 0x18
#define CTRL2_TEXT 0x08
#define MEMPTR_BITMAP 0xf8      // Farbmatrix $FC00, Bitmap $E000

// Die leere Zeile zwischen Bild und Text beginnt bei Rasterzeile 51 + 8 * TITLE_ROWS
#define SPLIT_LINE (51 + 8 * TITLE_ROWS + 2)

static u8 memptr_text;

// Format wie oscar_expand_lzo, aber mit Fenster statt Rückgriff auf das Ziel
static const u8 * expand(u8 * dp, const u8 * sp)
{
	u8 b = 0;
	u8 cmd = sp[0];
	do
	{
		u8 n = 0;
		if (cmd & 0x80)
		{
			u8 i = b - sp[1];
			cmd &= 0x7f;
			sp += 2;
			do
			{
				u8 c = WINDOW[i];
				WINDOW[b] = c;
				dp[n] = c;
				b++;
				i++;
				n++;
			} while (n != cmd);
		}
		else
		{
			sp += 1;
			do
			{
				u8 c = sp[n];
				WINDOW[b] = c;
				dp[n] = c;
				b++;
				n++;
			} while (n != cmd);
			sp += cmd;
		}
		dp += cmd;
		cmd = sp[0];
	} while (cmd);
	return sp + 1;
}

void title_init(void)
{
	const u8 * matrix = expand(BITMAP, title_blob);
	expand(MATRIX, matrix);
}

void title_show(void)
{
	memptr_text = vic.memptr;
	scr_clear();
	// Farben der Bildzeilen; die leere Zeile darunter ist schwarz
	expand(COLORRAM, title_color);
}

// Das Umschalten nach unten muss in der leeren Zeile passieren. Damit es dort kein Flackern gibt,
// ist jeder Zwischenzustand schwarz:
//   1. Grafik aus: Der Chip zeigt kurz Text aus der Farbmatrix mit der Bitmap als Zeichensatz –
//      die Matrix ist in dieser Zeile 0, und Zeichen 0 ist die (leere) Zelle oben links im Bild.
//   2. Zeiger auf Bildschirm und Zeichensatz: Die Textzeile 21 besteht aus Leerzeichen.
//   3. Mehrfarbenmodus aus.
// Der Interrupt (Ton, Tastatur) dauert länger als die Zeile hoch ist; deshalb wird er rechtzeitig
// vorher gesperrt und gleich danach wieder freigegeben.
void title_frame(void)
{
	// unterer Rand: Grafik für das nächste Bild einschalten (im Rand ist der Zeitpunkt egal)
	while (!(vic.ctrl1 & 0x80) && vic.raster < 251)
		;
	vic.memptr = MEMPTR_BITMAP;
	vic.ctrl2 = CTRL2_MULTICOLOR;
	vic.ctrl1 = CTRL1_BITMAP;

	// warten, bis das nächste Bild oben begonnen hat, dann auf die Mitte
	while ((vic.ctrl1 & 0x80) || vic.raster >= 100)
		;
	while (vic.raster < 160)
		;
	__asm { sei }
	while (vic.raster < SPLIT_LINE)
		;
	vic.ctrl1 = CTRL1_TEXT;
	vic.memptr = memptr_text;
	vic.ctrl2 = CTRL2_TEXT;
	__asm { cli }
}
#endif
