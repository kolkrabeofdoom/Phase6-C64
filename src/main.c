// Phase Six: NEXUS – Labyrinth für den C64.
//
// Zwischenstand: Der Regelkern steht. Dieses Programm zeigt zum Ausprobieren fertig
// aufgebaute Ebenen (Labyrinth, Monster, Tagebuchseiten, Ausgang). Spielbar wird es
// mit den nächsten Schritten: Karte mit Nebel und Bewegung, dann der Kampf.
#include <c64/vic.h>
#include <c64/cia.h>
#include <conio.h>
#include <string.h>
#include "core/rng.h"
#include "core/level.h"

#define SCREEN ((u8 *)0x0400)
#define COLOR ((u8 *)0xd800)
#define MAP_LEFT 4  // 31 Spalten mittig auf 40

static void put(u8 x, u8 y, u8 code, u8 color)
{
	u16 at = y * 40 + x;
	SCREEN[at] = code;
	COLOR[at] = color;
}

// Text in Großbuchstaben als Bildschirmcodes schreiben
static void print_at(u8 x, u8 y, const char * text, u8 color)
{
	while (*text)
	{
		u8 c = *text++;
		put(x++, y, c >= 'A' && c <= 'Z' ? c - 64 : c, color);
	}
}

static void print_number(u8 x, u8 y, u8 value, u8 color)
{
	put(x, y, '0' + value / 100, color);
	put(x + 1, y, '0' + value / 10 % 10, color);
	put(x + 2, y, '0' + value % 10, color);
}

static void show_level(u8 level)
{
	level_generate(level);
	for (u8 y = 0; y < MAZE_HEIGHT; y++)
		for (u8 x = 0; x < MAZE_WIDTH; x++)
		{
			if (cells[y][x] & CELL_WALL)
				put(MAP_LEFT + x, y, 0xa0, VCOL_DARK_GREY);
			else
				put(MAP_LEFT + x, y, ' ', VCOL_BLACK);
		}
	for (u8 i = 0; i < journal_total; i++)
		put(MAP_LEFT + journals[i].x, journals[i].y, '?', VCOL_YELLOW);
	for (u8 i = 0; i < monster_total; i++)
		put(MAP_LEFT + monsters[i].x, monsters[i].y, 13 /* M */, monsters[i].is_elite ? VCOL_LT_RED : VCOL_RED);
	put(MAP_LEFT + EXIT_X, EXIT_Y, 24 /* X */, VCOL_GREEN);
	put(MAP_LEFT + START_X, START_Y, 0 /* @ */, VCOL_CYAN);

	print_at(4, 22, "PHASE SIX: NEXUS", VCOL_CYAN);
	print_at(22, 22, "EBENE", VCOL_LT_GREY);
	print_number(28, 22, level, VCOL_WHITE);
	print_at(4, 23, "MONSTER", VCOL_LT_GREY);
	print_number(12, 23, monster_total, VCOL_WHITE);
	print_at(4, 24, "TASTE: NAECHSTE EBENE", VCOL_MED_GREY);
}

int main(void)
{
	vic.color_border = VCOL_BLACK;
	vic.color_back = VCOL_BLACK;
	memset(SCREEN, ' ', 1000);

	print_at(12, 11, "PHASE SIX: NEXUS", VCOL_CYAN);
	print_at(14, 13, "TASTE DRUECKEN", VCOL_MED_GREY);
	getch();

	// Startwert aus dem Zeitpunkt des Tastendrucks: Zeitgeber A der CIA 1 und Rasterzeile
	rng_seed(((u32)cia1.ta << 8) ^ vic.raster);

	u8 level = 1;
	for (;;)
	{
		show_level(level);
		getch();
		if (level < 100)
			level++;
	}
	return 0;
}
