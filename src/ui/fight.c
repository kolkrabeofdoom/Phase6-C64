#include "fight.h"
#include "screen.h"
#include "texts.h"
#include "input.h"
#include "storage.h"
#include "sound.h"
#include "preview_data.h"
#include "../core/run.h"
#include <c64/vic.h>
#include <string.h>

// Bildschirmaufteilung
#define CARD_TOP 2
#define CARD_H 8
#define CARD_W 20
#define DICE_ROW 10
#define MENU_TOP 11
#define LOG_TOP 16
#define LOG_LINES (SCREEN_H - LOG_TOP)

#define P (combat.player)
#define E (combat.enemy)

static const u8 log_colors[6] = {COL_CYAN, COL_LT_RED, COL_MED_GREY, COL_LT_GREEN, COL_ORANGE, COL_YELLOW};

// ---------------------------------------------------------------------------
// Protokoll (neueste Zeile unten)
// ---------------------------------------------------------------------------

static void log_scroll(void)
{
	memmove(SCREEN + LOG_TOP * SCREEN_W, SCREEN + (LOG_TOP + 1) * SCREEN_W, (LOG_LINES - 1) * SCREEN_W);
	memmove(COLORRAM + LOG_TOP * SCREEN_W, COLORRAM + (LOG_TOP + 1) * SCREEN_W, (LOG_LINES - 1) * SCREEN_W);
	scr_fill(0, SCREEN_H - 1, SCREEN_W, 1, ' ', COL_BLACK);
}

// Schreibt text_buffer umbrochen ins Protokoll.
static void log_write(u8 color)
{
	const u8 * text = text_buffer;
	while (*text != TXT_END)
	{
		// eine Zeile abmessen (wie scr_wrap)
		u8 len = 0, last_space = 0;
		while (text[len] != TXT_END && len < SCREEN_W)
		{
			if (text[len] == ' ')
				last_space = len;
			len++;
		}
		if (text[len] != TXT_END && text[len] != ' ' && last_space > 0)
			len = last_space;

		log_scroll();
		u16 at = (SCREEN_H - 1) * SCREEN_W;
		for (u8 i = 0; i < len; i++)
		{
			SCREEN[at + i] = text[i];
			COLORRAM[at + i] = color;
		}
		text += len;
		while (*text == ' ')
			text++;
	}
}

static void buf_enemy_name(void)
{
	if (E.is_elite)
	{
		buf_text(txt_elite);
		buf_char(' ');
	}
	buf_text(txt_enemy[E.type]);
}

// Setzt den Text einer Kampfmeldung aus Vorlage und Werten zusammen.
static void format_message(const Event * e)
{
	const u8 * t = txt_message[e->a];
	buf_reset();
	for (; *t != TXT_END; t++)
	{
		switch (*t)
		{
		case TXT_ENEMY:
			buf_enemy_name();
			break;
		case TXT_ARG_A:
			buf_number(e->b);
			break;
		case TXT_ARG_B:
			buf_number(e->c);
			break;
		case TXT_ITEM:
			buf_text(txt_item[e->b]);
			break;
		case TXT_WEAPON:
			buf_text(txt_weapon[P.waffe]);
			break;
		case TXT_STATUS:
			buf_text(txt_status[E.status_type]);
			break;
		case TXT_EIGENART:
			buf_text(txt_eigenart[P.eigenart]);
			break;
		case TXT_RESULT:
			buf_text(e->d == LOG_SUCCESS ? txt_check_ok : txt_check_fail);
			break;
		case TXT_INTRO:
			buf_text(txt_enemy_intro[E.type]);
			break;
		default:
			buf_char(*t);
			break;
		}
	}
}

// ---------------------------------------------------------------------------
// Karten, Würfel, Menü
// ---------------------------------------------------------------------------

static u8 stat(u8 x, u8 y, const u8 * label, u8 value, u8 color)
{
	x = scr_text(x, y, label, COL_MED_GREY);
	return scr_number(x + 1, y, value, color);
}

static u8 stat_of(u8 x, u8 y, const u8 * label, u8 value, u8 max, u8 color)
{
	x = stat(x, y, label, value, color);
	scr_put(x++, y, '/', COL_MED_GREY);
	return scr_number(x, y, max, color);
}

static void draw_cards(u8 player_border, u8 enemy_border)
{
	// Spieler
	scr_box(0, CARD_TOP, CARD_W, CARD_H, player_border);
	u8 y = CARD_TOP + 1;
	scr_text(1, y, txt_player_name, P.god_mode ? COL_YELLOW : COL_CYAN);
	if (P.god_mode)
		scr_text(13, y, txt_hud_god, COL_YELLOW);
	u8 x = stat_of(1, y + 1, txt_stat_hp, P.hp, P.max_hp, P.hp * 3 <= P.max_hp ? COL_LT_RED : COL_LT_GREEN);
	if (P.boost_hp)
	{
		scr_put(x + 1, y + 1, '+', COL_PURPLE);
		scr_number(x + 2, y + 1, P.boost_hp, COL_PURPLE);
	}
	stat_of(1, y + 2, txt_stat_stress, P.stress, P.max_stress, COL_PURPLE);
	i8 armor = get_effective_protection(&P);
	x = stat(1, y + 3, txt_stat_armor, armor < 0 ? 0 : armor, P.is_braced ? COL_LT_GREEN : P.korrodiert ? COL_ORANGE : COL_WHITE);
	stat(x + 2, y + 3, txt_stat_dodge, get_ausweichen_wert(&P), COL_WHITE);
	stat_of(1, y + 4, txt_stat_actions, P.aktionen, P.max_aktionen, COL_YELLOW);
	// Zustände, so viele in die Zeile passen
	x = 1;
	if (P.is_braced)
		x = scr_text(x, y + 5, txt_state_braced, COL_LT_GREEN) + 1;
	if (P.blutend && x < 13)
		x = stat(x, y + 5, txt_state_bleed, P.blutend, COL_LT_RED) + 1;
	if (P.geschockt && x < 11)
		x = stat(x, y + 5, txt_state_shock, P.geschockt, COL_YELLOW) + 1;
	if (P.korrodiert && x < 13)
		x = stat(x, y + 5, txt_state_corrode, P.korrodiert, COL_ORANGE) + 1;
	if (x == 1 && P.eigenart != EIGENART_NONE)
		scr_text(1, y + 5, txt_eigenart[P.eigenart], COL_PURPLE);

	// Gegner
	scr_box(CARD_W, CARD_TOP, CARD_W, CARD_H, enemy_border);
	buf_reset();
	buf_enemy_name();
	u8 lines = scr_wrap(CARD_W + 1, y, CARD_W - 2, text_buffer, E.is_elite ? COL_PURPLE : COL_LT_RED);
	u8 ey = y + (lines > 1 ? 2 : 1);
	stat_of(CARD_W + 1, ey, txt_stat_hp, E.hp, E.max_hp, COL_LT_RED);
	x = stat(CARD_W + 1, ey + 1, txt_stat_armor, E.schutz, COL_WHITE);
	stat(x + 2, ey + 1, txt_stat_skill, E.skill, COL_WHITE);
	scr_text(CARD_W + 1, ey + 2, txt_enemy_weapon[E.type], E.is_disarmed ? COL_DARK_GREY : COL_YELLOW);
	if (ey + 3 < CARD_TOP + CARD_H - 1)
	{
		if (E.is_channeling)
			scr_text(CARD_W + 1, ey + 3, txt_state_channel, COL_ORANGE);
		else if (E.is_stunned)
			scr_text(CARD_W + 1, ey + 3, txt_state_stunned, COL_YELLOW);
		else if (E.is_disarmed)
			scr_text(CARD_W + 1, ey + 3, txt_state_disarmed, COL_LT_GREEN);
	}
}

static void draw_header(const u8 * turn, u8 color)
{
	scr_fill(0, 0, SCREEN_W, 2, ' ', COL_BLACK);
	scr_text(0, 0, txt_fight_title, COL_LT_RED);
	u8 w = scr_text_length(txt_fight_monsters_left) + (monster_total + 1 >= 100 ? 4 : monster_total + 1 >= 10 ? 3 : 2);
	u8 x = scr_text(SCREEN_W - w, 0, txt_fight_monsters_left, COL_MED_GREY);
	scr_number(x + 1, 0, monster_total + 1, COL_LT_RED); // das Monster im Kampf zählt mit
	if (turn)
		scr_text_centered(1, turn, color);
}

// Zuletzt geworfene Würfel: Erfolge (5+) grün, nachgewürfelte gelb
static void draw_dice(u8 start, u8 count)
{
	scr_fill(0, DICE_ROW, SCREEN_W, 1, ' ', COL_BLACK);
	u8 x = scr_text(0, DICE_ROW, txt_dice, COL_MED_GREY) + 1;
	for (u8 i = 0; i < count && x < SCREEN_W - 1; i++)
	{
		u8 r = dice_rolls[start + i];
		u8 value = r & 0x7f;
		scr_put(x, DICE_ROW, '0' + value, (r & ROLL_EXPLODED) ? COL_YELLOW : value >= 5 ? COL_LT_GREEN : COL_LT_GREY);
		x += 2;
	}
}

// ---------------------------------------------------------------------------
// Vorschau wie im Browserspiel: mittlerer Schaden und Trefferchance (nur Anzeige, aus Tabellen)
// ---------------------------------------------------------------------------

static u8 clamp_dice(i8 dice)
{
	return dice < 0 ? 0 : dice > PREVIEW_MAX_DICE ? PREVIEW_MAX_DICE : dice;
}

// Schreibt „85%“, „<1%“ oder „>99%“ rechtsbündig bis Spalte `right`; Rückgabe: linke Spalte.
static u8 put_percent(u8 right, u8 y, u8 percent, u8 color)
{
	u8 value = percent;
	u8 prefix = 0;
	if (percent == PERCENT_LESS_THAN_1)
	{
		value = 1;
		prefix = '<';
	}
	else if (percent == PERCENT_MORE_THAN_99)
	{
		value = 99;
		prefix = '>';
	}
	u8 x = right - (value >= 100 ? 3 : value >= 10 ? 2 : 1) - (prefix ? 1 : 0);
	u8 left = x;
	if (prefix)
		scr_put(x++, y, prefix, color);
	x = scr_number(x, y, value, color);
	scr_put(x, y, '%', color);
	return left;
}

// „1,7 71%“ rechtsbündig bis Spalte `right`
static void put_forecast(u8 right, u8 y, i8 dice, u8 color)
{
	u8 wunden = get_player_wunden(&P);
	if (wunden > PREVIEW_MAX_WUNDEN)
		wunden = PREVIEW_MAX_WUNDEN;
	u8 prot = E.schutz > PREVIEW_MAX_PROT ? PREVIEW_MAX_PROT : E.schutz;
	u8 row = ((E.ability == ABILITY_PASSIVE_DODGE ? 1 : 0) * PREVIEW_MAX_WUNDEN + (wunden - 1)) * (PREVIEW_MAX_PROT + 1) + prot;
	u16 at = (u16)row * ATTACK_ROW + clamp_dice(dice);
	u8 tenths = preview_damage[at];
	u8 left = put_percent(right, y, preview_chance[at], color);
	// davor der mittlere Schaden mit einer Nachkommastelle
	u8 whole = tenths / 10;
	u8 x = left - 2 - (whole >= 10 ? 4 : 3);
	x = scr_number(x + 1, y, whole, color);
	scr_put(x++, y, ',', color);
	scr_put(x, y, '0' + tenths % 10, color);
}

// Menüplätze: zwei Spalten, darunter „Runde beenden“. Tasten 1–6 wie im Browserspiel.
#define MENU_ITEMS 7
static const u8 menu_action[MENU_ITEMS] = {ACT_ATTACK, ACT_BRACE, ACT_DISARM, ACT_AIM, ACT_MIGHTY, ACT_ITEM, ACT_END_TURN};
static u8 menu_pos;

static void menu_clear(void)
{
	scr_fill(0, MENU_TOP, SCREEN_W, 4, ' ', COL_BLACK);
}

static void draw_menu(void)
{
	menu_clear();
	for (u8 i = 0; i < 6; i++)
	{
		u8 x = (i & 1) ? CARD_W : 0;
		u8 right = x + CARD_W - 2; // letzte Spalte für den Hinweis
		u8 y = MENU_TOP + (i >> 1);
		u8 action = menu_action[i];
		bool ok = combat_can_perform(action);
		u8 color = !ok ? COL_DARK_GREY : i == menu_pos ? COL_WHITE : COL_LT_GREY;
		u8 hint = ok ? COL_CYAN : COL_DARK_GREY;
		scr_put(x, y, i == menu_pos ? '>' : ' ', COL_WHITE);
		scr_put(x + 1, y, '1' + i, ok ? COL_YELLOW : COL_DARK_GREY);
		if (action == ACT_ITEM && P.consumable != ITEM_NONE)
			scr_text(x + 3, y, txt_item[P.consumable], color);
		else
			scr_text(x + 3, y, txt_action[action], color);

		// Hinweis rechts: was die Aktion voraussichtlich bringt
		switch (action)
		{
		case ACT_ATTACK:
			put_forecast(right, y, get_attack_dice(&P, combat.aim_bonus), hint);
			break;
		case ACT_MIGHTY:
			put_forecast(right, y, get_mighty_attack_dice(&P), hint);
			break;
		case ACT_DISARM:
		{
			u8 prot = E.schutz > PREVIEW_MAX_PROT ? PREVIEW_MAX_PROT : E.schutz;
			put_percent(right, y, preview_disarm[prot * ATTACK_ROW + clamp_dice(get_disarm_dice(&P, combat.aim_bonus))], hint);
			break;
		}
		case ACT_BRACE:
		{
			// Schutz, den das Verschanzen ergäbe
			i8 armor = (P.schutz - (P.korrodiert > 0 ? 1 : 0)) * 2;
			u8 hx = scr_text(right - (armor >= 10 ? 3 : 2), y, txt_hint_armor, hint);
			scr_number(hx, y, armor < 0 ? 0 : armor, hint);
			break;
		}
		case ACT_AIM:
			scr_text(right - 3, y, txt_hint_aim, hint);
			break;
		}
	}
	scr_put(0, MENU_TOP + 3, menu_pos == 6 ? '>' : ' ', COL_WHITE);
	u8 x = scr_text(1, MENU_TOP + 3, txt_act_end_key, COL_YELLOW);
	scr_text(x + 1, MENU_TOP + 3, txt_act_end, menu_pos == 6 ? COL_WHITE : COL_LT_GREY);
}

static void draw_reaction(bool dodge_selected)
{
	menu_clear();
	bool can_dodge = !P.is_braced;
	u8 target = get_dodge_target(combat.pending_normal, combat.pending_critical);
	u8 dice = get_ausweichen_wert(&P);
	scr_put(0, MENU_TOP, dodge_selected ? '>' : ' ', COL_WHITE);
	scr_put(1, MENU_TOP, 1 /* A */ + 64, can_dodge ? COL_YELLOW : COL_DARK_GREY);
	u8 x = scr_text(3, MENU_TOP, txt_act_dodge, !can_dodge ? COL_DARK_GREY : dodge_selected ? COL_WHITE : COL_LT_GREY);
	if (can_dodge)
	{
		// Würfel gegen Zielwert, rechts die Erfolgschance
		x = scr_number(x + 2, MENU_TOP, dice, COL_MED_GREY);
		x = scr_text(x + 1, MENU_TOP, txt_hint_dice_vs, COL_MED_GREY);
		x = scr_number(x + 1, MENU_TOP, target, COL_MED_GREY);
		scr_put(x, MENU_TOP, '+', COL_MED_GREY);
		u8 percent = PERCENT_LESS_THAN_1;
		if (dice <= PREVIEW_MAX_DODGE_DICE && target <= PREVIEW_MAX_TARGET)
			percent = preview_dodge[dice * DODGE_ROW + (target - PREVIEW_MIN_TARGET)];
		put_percent(SCREEN_W - 2, MENU_TOP, percent, COL_CYAN);
	}
	else
		scr_text(x + 1, MENU_TOP, txt_act_no_dodge, COL_DARK_GREY);

	scr_put(0, MENU_TOP + 1, dodge_selected ? ' ' : '>', COL_WHITE);
	scr_put(1, MENU_TOP + 1, 20 /* T */ + 64, COL_YELLOW);
	scr_text(3, MENU_TOP + 1, txt_act_take, dodge_selected ? COL_LT_GREY : COL_WHITE);
	// sicherer Schaden beim Einstecken
	i8 protection = E.ability == ABILITY_ARMOR_PIERCING ? 0 : get_effective_protection(&P);
	u8 damage = calculate_damage(combat.pending_normal, combat.pending_critical, combat.pending_wunden, protection);
	if (damage > 0)
	{
		u8 w = scr_text_length(txt_hint_hp) + (damage >= 10 ? 4 : 3);
		scr_put(SCREEN_W - 1 - w, MENU_TOP + 1, '-', COL_LT_RED);
		u8 hx = scr_number(SCREEN_W - w, MENU_TOP + 1, damage, COL_LT_RED);
		scr_text(hx + 1, MENU_TOP + 1, txt_hint_hp, COL_LT_RED);
	}
	else
		scr_text(SCREEN_W - 1 - scr_text_length(txt_hint_armor_holds), MENU_TOP + 1, txt_hint_armor_holds, COL_LT_GREEN);
}

// ---------------------------------------------------------------------------
// Ereignisse abspielen
// ---------------------------------------------------------------------------

static void play_events(void)
{
	u8 player_border = COL_CYAN, enemy_border = COL_RED;
	bool shake = false;
	for (u8 i = 0; i < event_count; i++)
	{
		const Event * e = &events[i];
		switch (e->type)
		{
		case EV_LOG:
			format_message(e);
			log_write(log_colors[e->d]);
			break;
		case EV_SOUND:
			snd_play(e->a);
			break;
		case EV_DICE:
			draw_dice(e->a, e->b);
			break;
		case EV_ANIM:
			// Treffer lassen den Rahmen der getroffenen Karte aufleuchten
			if (e->b == ANIM_HIT)
			{
				if (e->a == WHO_PLAYER)
					player_border = COL_WHITE;
				else
					enemy_border = COL_WHITE;
			}
			break;
		case EV_SHAKE:
			shake = true;
			break;
		case EV_ACHIEVEMENT:
			// nur beim ersten Mal melden (und speichern)
			if (!save_unlock(e->a))
				break;
			buf_reset();
			buf_text(txt_achievement);
			buf_char(' ');
			buf_text(txt_achievement_name[e->a]);
			log_write(COL_YELLOW);
			break;
		case EV_TURN:
			if (e->a == WHO_PLAYER)
				draw_header(txt_fight_your_turn, COL_CYAN);
			break;
		}
	}

	if (player_border != COL_CYAN || enemy_border != COL_RED || shake)
	{
		// kurzes Aufblitzen: Kartenrahmen hell, bei kritischen Treffern auch der Bildschirmrand
		draw_cards(player_border, enemy_border);
		if (shake)
			vic.color_border = COL_RED;
		wait_frames(6);
		vic.color_border = COL_BLACK;
	}
	draw_cards(COL_CYAN, COL_RED);
}

// ---------------------------------------------------------------------------
// Eingabe
// ---------------------------------------------------------------------------

#ifdef DEMO
#ifndef DEMO_FIGHT_STEP
#define DEMO_FIGHT_STEP 65535
#endif
static u16 demo_inputs;
static u16 demo_k;
static const u8 demo_order[7] = {ACT_AIM, ACT_ATTACK, ACT_MIGHTY, ACT_DISARM, ACT_BRACE, ACT_ITEM, ACT_ATTACK};
#endif

// IDDQD wirkt auch im Kampf
static void check_cheat(void)
{
	if (input_key && cheat_typed(input_key))
	{
		run_toggle_god_mode();
		P.god_mode = run.player.god_mode;
		draw_cards(COL_CYAN, COL_RED);
	}
}

// Wartet auf eine Aktion des Spielers (ACT_*).
static u8 choose_action(void)
{
#ifdef DEMO
	draw_menu();
	if (demo_inputs++ == DEMO_FIGHT_STEP)
		demo_halt();
	for (u8 i = 0; i < 7; i++)
	{
		u8 a = demo_order[(demo_k + i) % 7];
		if (combat_can_perform(a))
		{
			demo_k++;
			return a;
		}
	}
	demo_k++;
	return ACT_END_TURN;
#else
	draw_menu();
	for (;;)
	{
		vic_waitFrame();
		u8 in = input_poll();
		if (in == IN_NONE)
			continue;
		if (input_key >= '1' && input_key <= '6')
		{
			u8 action = menu_action[input_key - '1'];
			if (combat_can_perform(action))
				return action;
			continue;
		}
		if (input_key == ' ')
			return ACT_END_TURN;
		check_cheat();

		u8 before = menu_pos;
		switch (in)
		{
		case IN_UP:
			if (menu_pos == 6)
				menu_pos = 4;
			else if (menu_pos >= 2)
				menu_pos -= 2;
			break;
		case IN_DOWN:
			if (menu_pos < 4)
				menu_pos += 2;
			else
				menu_pos = 6;
			break;
		case IN_LEFT:
			if (menu_pos < 6 && (menu_pos & 1))
				menu_pos--;
			break;
		case IN_RIGHT:
			if (menu_pos < 6 && !(menu_pos & 1))
				menu_pos++;
			break;
		case IN_FIRE:
			if (combat_can_perform(menu_action[menu_pos]))
				return menu_action[menu_pos];
			break;
		}
		if (menu_pos != before)
			draw_menu();
	}
#endif
}

// Wartet auf die Reaktion: true = ausweichen.
static bool choose_reaction(void)
{
	bool dodge = !P.is_braced;
#ifdef DEMO
	draw_reaction(dodge);
	if (demo_inputs++ == DEMO_FIGHT_STEP)
		demo_halt();
	return (demo_k++ % 2) == 0;
#else
	draw_reaction(dodge);
	for (;;)
	{
		vic_waitFrame();
		u8 in = input_poll();
		if (in == IN_NONE)
			continue;
		if (input_key == 'A' && !P.is_braced)
			return true;
		if (input_key == 'T')
			return false;
		check_cheat();
		if (in == IN_FIRE)
			return dodge;
		if ((in == IN_UP || in == IN_DOWN) && !P.is_braced)
		{
			dodge = !dodge;
			draw_reaction(dodge);
		}
	}
#endif
}

// ---------------------------------------------------------------------------
// Kampf
// ---------------------------------------------------------------------------

bool fight_play(void)
{
	scr_clear();
	menu_pos = 0;
	cheat_reset();
#ifdef DEMO
	demo_k = 0;
#endif

	combat_create(&run.player, run.combat_type, run.combat_elite);
	draw_header(0, 0);
	scr_fill(0, LOG_TOP - 1, SCREEN_W, 1, CH_HLINE, COL_DARK_GREY);
	play_events();

	for (;;)
	{
		u8 next = combat_next;
		u16 delay = combat_delay;
		if (next != NEXT_NONE)
		{
			menu_clear();
			wait_ms(delay);
		}
		switch (next)
		{
		case NEXT_END_WIN:
			return true;
		case NEXT_END_LOSE:
			return false;
		case NEXT_INTRO:
			combat_resolve_intro();
			break;
		case NEXT_ENEMY_TURN:
			draw_header(txt_fight_enemy_turn, COL_LT_RED);
			wait_ms(ENEMY_TURN_ANNOUNCE_DELAY);
			combat_begin_enemy_turn();
			break;
		case NEXT_CONTINUE_ENEMY_TURN:
			combat_continue_enemy_turn();
			break;
		case NEXT_START_PLAYER_TURN:
			combat_start_player_turn();
			break;
		default:
			if (combat.phase == PHASE_REACTION)
			{
				draw_header(txt_fight_react, COL_YELLOW);
				combat_resolve_reaction(choose_reaction());
			}
			else
			{
				u8 action = choose_action();
				if (action == ACT_END_TURN)
					combat_end_turn();
				else
					combat_player_action(action);
			}
			break;
		}
		play_events();
	}
}
