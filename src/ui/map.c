#include "map.h"
#include "screen.h"
#include "texts.h"
#include "../core/run.h"
#include <string.h>

// Die Karte entsteht erst in einem Zwischenspeicher und wird dann zeilenweise auf den Bildschirm
// kopiert – sonst würde bei jedem Schritt kurz die leere Karte ohne Figuren aufblitzen.
// Die beiden Puffer liegen im Speicher des ausgepackten Titelbilds (siehe screen.h)
#define map_code ((u8 (*)[MAZE_WIDTH])(title_blob + WORK_MAP_CODE))
#define map_color ((u8 (*)[MAZE_WIDTH])(title_blob + WORK_MAP_COLOR))

static void map_set(u8 x, u8 y, u8 code, u8 color)
{
	map_code[y][x] = code;
	map_color[y][x] = color;
}

void map_draw(void)
{
	// Boden und Wände: sichtbar = hell, schon gesehen = dunkel, unbekannt = schwarz
	for (u8 y = 0; y < MAZE_HEIGHT; y++)
	{
		for (u8 x = 0; x < MAZE_WIDTH; x++)
		{
			u8 c = cells[y][x];
			u8 code = ' ', color = COL_BLACK;
			if (c & CELL_REVEALED)
			{
				if (c & CELL_WALL)
				{
					code = CH_WALL;
					color = (c & CELL_VISIBLE) ? COL_LT_BLUE : COL_BLUE;
				}
				else if (c & CELL_VISIBLE)
				{
					code = CH_FLOOR;
					color = COL_DARK_GREY;
				}
			}
			map_code[y][x] = code;
			map_color[y][x] = color;
		}
	}

	// Ausgelöste Fallen, Tagebuchseiten und Ausgang bleiben sichtbar, sobald man sie gesehen hat
	for (u8 i = 0; i < trap_total; i++)
		if (traps[i].triggered && (cells[traps[i].y][traps[i].x] & CELL_REVEALED))
			map_set(traps[i].x, traps[i].y, CH_TRAP, COL_ORANGE);
	for (u8 i = 0; i < journal_total; i++)
		if (cells[journals[i].y][journals[i].x] & CELL_REVEALED)
			map_set(journals[i].x, journals[i].y, CH_JOURNAL, COL_YELLOW);
	if (cells[EXIT_Y][EXIT_X] & CELL_REVEALED)
		map_set(EXIT_X, EXIT_Y, CH_EXIT, monster_total == 0 ? COL_LT_GREEN : COL_GREEN);

	// Monster nur, solange man sie sieht
	for (u8 i = 0; i < monster_total; i++)
		if (cells[monsters[i].y][monsters[i].x] & CELL_VISIBLE)
			map_set(monsters[i].x, monsters[i].y, monsters[i].is_elite ? CH_ELITE : CH_MONSTER, monsters[i].is_elite ? COL_PURPLE : COL_RED);

	map_set(run.player.x, run.player.y, CH_PLAYER, run.player.god_mode ? COL_YELLOW : COL_WHITE);

	// Auf den Bildschirm; die Ränder neben der Karte leeren (dort können Reste eines Fensters stehen)
	for (u8 y = 0; y < MAZE_HEIGHT; y++)
	{
		u16 at = y * SCREEN_W + MAP_LEFT;
		memcpy(SCREEN + at, map_code[y], MAZE_WIDTH);
		memcpy(COLORRAM + at, map_color[y], MAZE_WIDTH);
	}
	scr_fill(0, 0, MAP_LEFT, MAZE_HEIGHT, ' ', COL_BLACK);
	scr_fill(MAP_LEFT + MAZE_WIDTH, 0, SCREEN_W - MAP_LEFT - MAZE_WIDTH, MAZE_HEIGHT, ' ', COL_BLACK);
}

void hud_draw(void)
{
	const Player * p = &run.player;
	scr_fill(0, HUD_TOP, SCREEN_W, 2, ' ', COL_BLACK);

	u8 x = scr_text(0, HUD_TOP, txt_hud_level, COL_MED_GREY);
	x = scr_number(x + 1, HUD_TOP, run.level, COL_CYAN);

	x = scr_text(x + 2, HUD_TOP, txt_hud_hp, COL_MED_GREY);
	x = scr_number(x + 1, HUD_TOP, p->hp, p->hp * 3 <= p->max_hp ? COL_LT_RED : COL_LT_GREEN);
	scr_put(x++, HUD_TOP, '/', COL_MED_GREY);
	x = scr_number(x, HUD_TOP, p->max_hp, COL_LT_GREEN);

	x = scr_text(x + 2, HUD_TOP, txt_hud_stress, COL_MED_GREY);
	x = scr_number(x + 1, HUD_TOP, p->stress, COL_PURPLE);
	scr_put(x++, HUD_TOP, '/', COL_MED_GREY);
	x = scr_number(x, HUD_TOP, p->max_stress, COL_PURPLE);

	if (p->god_mode)
		scr_text(SCREEN_W - 5, HUD_TOP, txt_hud_god, COL_YELLOW);

	x = scr_text(0, HUD_TOP + 1, txt_weapon[p->waffe], COL_YELLOW);
	x = scr_text(x + 2, HUD_TOP + 1, txt_hud_item, COL_MED_GREY);
	x = scr_text(x + 1, HUD_TOP + 1, p->consumable == ITEM_NONE ? txt_hud_none : txt_item[p->consumable], COL_LT_GREY);

	// Monsterzahl rechtsbündig
	u8 w = scr_text_length(txt_hud_monsters) + (monster_total >= 100 ? 4 : monster_total >= 10 ? 3 : 2);
	x = scr_text(SCREEN_W - w, HUD_TOP + 1, txt_hud_monsters, COL_MED_GREY);
	scr_number(x + 1, HUD_TOP + 1, monster_total, COL_LT_RED);
}

void message_clear(void)
{
	scr_fill(0, MESSAGE_TOP, SCREEN_W, 2, ' ', COL_BLACK);
}

void message_show(const u8 * text, u8 color)
{
	message_clear();
	scr_wrap(0, MESSAGE_TOP, SCREEN_W, text, color);
}
