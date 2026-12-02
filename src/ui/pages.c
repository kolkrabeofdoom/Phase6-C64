#include "pages.h"
#include "screen.h"
#include "texts.h"
#include "input.h"
#include "storage.h"
#include "../core/run.h"
#include <c64/vic.h>

#define KEY_F1 133
#define KEY_F3 134
#define KEY_F5 135

static void page_begin(const u8 * title, u8 color)
{
	scr_clear();
	scr_text_centered(0, title, color);
	scr_fill(0, 1, SCREEN_W, 1, CH_HLINE, COL_DARK_GREY);
}

static void page_end(void)
{
	scr_text_centered(SCREEN_H - 1, txt_close, COL_WHITE);
	wait_confirm();
	scr_clear();
}

void page_help(void)
{
	page_begin(txt_help_title, COL_CYAN);
	scr_wrap(1, 3, SCREEN_W - 2, txt_help_text, COL_LT_GREY);
	page_end();
}

static u8 row(u8 y, const u8 * label, u8 value)
{
	scr_text(2, y, label, COL_MED_GREY);
	return scr_number(20, y, value, COL_WHITE);
}

void page_stats(void)
{
	const Player * p = &run.player;
	page_begin(txt_stats_title, COL_CYAN);

	scr_text(2, 3, txt_lbl_name, COL_MED_GREY);
	scr_text(20, 3, txt_player_name, COL_CYAN);
	row(4, txt_lbl_level, run.level);
	row(5, txt_lbl_incarnation, save.incarnations);
	u8 x = row(6, txt_lbl_hp, p->hp);
	scr_put(x++, 6, '/', COL_MED_GREY);
	x = scr_number(x, 6, p->max_hp, COL_WHITE);
	if (p->boost_hp)
	{
		scr_put(x + 1, 6, '+', COL_PURPLE);
		x = scr_number(x + 2, 6, p->boost_hp, COL_PURPLE);
		scr_text(x + 1, 6, txt_lbl_boost, COL_PURPLE);
	}
	x = row(7, txt_lbl_stress, p->stress);
	scr_put(x++, 7, '/', COL_MED_GREY);
	scr_number(x, 7, p->max_stress, COL_WHITE);
	x = row(8, txt_lbl_actions, p->aktionen);
	scr_put(x++, 8, '/', COL_MED_GREY);
	scr_number(x, 8, p->max_aktionen, COL_WHITE);
	i8 armor = p->schutz - (p->korrodiert > 0 ? 1 : 0);
	x = row(9, txt_lbl_armor, armor < 0 ? 0 : armor);
	if (p->korrodiert)
		scr_text(x + 1, 9, txt_lbl_corroded, COL_ORANGE);
	row(10, txt_lbl_skill, p->nahkampf_skill < 0 ? 0 : p->nahkampf_skill);
	row(11, txt_lbl_dodge, get_ausweichen_wert(p));
	row(12, txt_lbl_speed, p->schnelligkeit);
	row(13, txt_lbl_dex, p->geschick);
	row(14, txt_lbl_logic, p->logik);
	row(15, txt_lbl_will, p->willenskraft);
	scr_text(2, 16, txt_lbl_kills, COL_MED_GREY);
	scr_number(20, 16, run.total_kills, COL_WHITE);

	// Ausrüstung
	scr_text(2, 18, txt_lbl_weapon, COL_MED_GREY);
	x = scr_text(10, 18, txt_weapon[p->waffe], COL_YELLOW);
	buf_reset();
	buf_char('(');
	buf_text(txt_lbl_sp);
	buf_char(' ');
	buf_number(player_weapons[p->waffe].schadenspotential);
	buf_char(',');
	buf_char(' ');
	buf_text(txt_lbl_wounds);
	buf_char(' ');
	buf_number(player_weapons[p->waffe].wunden);
	buf_char(')');
	scr_text(x + 1, 18, text_buffer, COL_MED_GREY);
	scr_text(2, 19, txt_lbl_item, COL_MED_GREY);
	scr_text(10, 19, p->consumable == ITEM_NONE ? txt_hud_none : txt_item[p->consumable], COL_LT_GREY);

	// Zustand
	if (p->eigenart != EIGENART_NONE)
	{
		scr_text(2, 20, txt_lbl_eigenart, COL_MED_GREY);
		scr_text(12, 20, txt_eigenart[p->eigenart], COL_PURPLE);
		scr_wrap(2, 21, SCREEN_W - 4, txt_eigenart_desc[p->eigenart], COL_LT_GREY);
	}
	else
		scr_wrap(2, 21, SCREEN_W - 4, txt_lbl_stable, COL_LT_GREEN);
	page_end();
}

void page_achievements(void)
{
	page_begin(txt_ach_title, COL_YELLOW);
	u8 unlocked = 0;
	for (u8 i = 0; i < ACH_COUNT; i++)
		if (save_has(i))
			unlocked++;
	u8 x = scr_number(SCREEN_W - 5, 0, unlocked, COL_YELLOW);
	scr_put(x++, 0, '/', COL_MED_GREY);
	scr_number(x, 0, ACH_COUNT, COL_MED_GREY);
	scr_text_centered(SCREEN_H - 1, txt_close, COL_WHITE);
	scr_text_centered(SCREEN_H - 3, txt_ach_hint, COL_DARK_GREY);

	u8 pos = 0;
	for (;;)
	{
		for (u8 i = 0; i < ACH_COUNT; i++)
		{
			bool has = save_has(i);
			scr_put(1, 3 + i, i == pos ? '>' : ' ', COL_WHITE);
			scr_put(3, 3 + i, has ? '*' : '-', has ? COL_YELLOW : COL_DARK_GREY);
			scr_text(5, 3 + i, txt_achievement_name[i], has ? (i == pos ? COL_WHITE : COL_YELLOW) : (i == pos ? COL_LT_GREY : COL_DARK_GREY));
		}
		// Beschreibung des gewählten Erfolgs
		scr_fill(0, 19, SCREEN_W, 3, ' ', COL_BLACK);
		scr_wrap(2, 19, SCREEN_W - 4, txt_achievement_desc[pos], COL_LT_BLUE);

#ifdef DEMO
		wait_confirm();
		scr_clear();
		return;
#else
		for (;;)
		{
			vic_waitFrame();
			u8 in = input_poll();
			if (in == IN_FIRE)
			{
				scr_clear();
				return;
			}
			if (in == IN_UP && pos > 0)
			{
				pos--;
				break;
			}
			if (in == IN_DOWN && pos < ACH_COUNT - 1)
			{
				pos++;
				break;
			}
		}
#endif
	}
}

bool page_for_key(u8 petscii)
{
	switch (petscii)
	{
	case KEY_F1:
		page_help();
		return true;
	case KEY_F3:
		page_stats();
		return true;
	case KEY_F5:
		page_achievements();
		return true;
	}
	return false;
}
