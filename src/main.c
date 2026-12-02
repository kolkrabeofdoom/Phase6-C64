// Phase Six: NEXUS – Labyrinth für den C64.
//
// Zwischenstand: Die Karte ist spielbar (Bewegung, Nebel, Fallen, Tagebuch, Ebenenwechsel,
// Tod und Neustart). Der Kampfbildschirm fehlt noch – bis dahin gilt ein Kampf als gewonnen.
#include <c64/vic.h>
#include <c64/cia.h>
#include <c64/joystick.h>
#include "core/rng.h"
#include "core/run.h"
#include "ui/screen.h"
#include "ui/texts.h"
#include "ui/map.h"

// Vorführmodus für automatische Bildschirmtests (-dDEMO): Der Bot aus den Prüfläufen spielt,
// Meldungen bestätigen sich selbst. Mit -dDEMO_STOP=<BLOCK_*> bleibt das Programm stehen,
// sobald das entsprechende Fenster offen ist (7 = Labyrinth-Ereignis).
#ifdef DEMO
#include "core/bot.h"
#ifndef DEMO_STOP
#define DEMO_STOP 255
#endif
#ifndef DEMO_SEED
#define DEMO_SEED 1
#endif
#define STOP_SHIFT 7
static u8 demo_box;
#endif

// ---------------------------------------------------------------------------
// Eingabe: Joystick in Port 2, Cursortasten oder H/J/K/L; Feuer, RETURN oder Leertaste bestätigt
// ---------------------------------------------------------------------------

enum { IN_NONE, IN_UP, IN_DOWN, IN_LEFT, IN_RIGHT, IN_FIRE, IN_OTHER };

static u8 last_key;      // PETSCII der zuletzt gedrückten Taste (für den Cheat-Code)
static u8 joy_wait;      // Bilder bis zur nächsten Wiederholung
static bool joy_held;
static bool fire_held;

#define JOY_FIRST_DELAY 14
#define JOY_REPEAT_DELAY 7

static u8 read_key(void)
{
	return __asm {
		jsr $ffe4
		sta accu
	};
}

// Einmal pro Bild aufrufen.
static u8 input_poll(void)
{
#ifdef DEMO
	u8 d = bot_next_dir();
	return d == 255 ? IN_FIRE : IN_UP + d;
#else
	last_key = read_key();
	switch (last_key)
	{
	case 145:
	case 'K':
		return IN_UP;
	case 17:
	case 'J':
		return IN_DOWN;
	case 157:
	case 'H':
		return IN_LEFT;
	case 29:
	case 'L':
		return IN_RIGHT;
	case 13:
	case ' ':
		return IN_FIRE;
	case 0:
		break;
	default:
		return IN_OTHER;
	}

	joy_poll(0);
	if (joyb[0])
	{
		if (!fire_held)
		{
			fire_held = true;
			return IN_FIRE;
		}
	}
	else
		fire_held = false;

	u8 dir = joyy[0] < 0 ? IN_UP : joyy[0] > 0 ? IN_DOWN : joyx[0] < 0 ? IN_LEFT : joyx[0] > 0 ? IN_RIGHT : IN_NONE;
	if (dir == IN_NONE)
	{
		joy_held = false;
		joy_wait = 0;
		return IN_NONE;
	}
	if (joy_wait > 0)
	{
		joy_wait--;
		return IN_NONE;
	}
	joy_wait = joy_held ? JOY_REPEAT_DELAY : JOY_FIRST_DELAY;
	joy_held = true;
	return dir;
#endif
}

static void wait_frames(u8 n)
{
	while (n--)
		vic_waitFrame();
}

// Wartet auf Feuer/RETURN/Leertaste.
static void wait_confirm(void)
{
#ifdef DEMO
	if (demo_box == DEMO_STOP)
		for (;;) ;
	return;
#else
	// erst loslassen lassen, damit ein gehaltener Knopf nicht gleich bestätigt
	for (;;)
	{
		vic_waitFrame();
		if (input_poll() == IN_FIRE)
			return;
	}
#endif
}

// Wartet auf irgendeine Eingabe.
static void wait_any(void)
{
#ifdef DEMO
	return;
#else
	for (;;)
	{
		vic_waitFrame();
		if (input_poll() != IN_NONE)
			return;
	}
#endif
}

// ---------------------------------------------------------------------------
// Fenster über der Karte
// ---------------------------------------------------------------------------

#define BOX_X 2
#define BOX_W 36
#define BOX_INNER (BOX_W - 4)

// Fenster mit Titel und Fließtext (aus text_buffer); Rückgabe: Zeile unter dem Text.
static u8 open_box(u8 y, u8 h, const u8 * title, u8 border, u8 title_color)
{
	scr_box(BOX_X, y, BOX_W, h, border);
	scr_text_centered(y + 1, title, title_color);
	return y + 3;
}

static void show_message_box(const u8 * title, u8 border, u8 title_color)
{
	// Höhe aus der Zeilenzahl des Textes bestimmen
	u8 lines = scr_wrap(0, SCREEN_H, BOX_INNER, text_buffer, COL_BLACK); // außerhalb des Bildschirms: nur zählen
	u8 h = lines + 7;
	u8 y = (MAZE_HEIGHT - h) / 2;
	u8 ty = open_box(y, h, title, border, title_color);
	scr_wrap(BOX_X + 2, ty, BOX_INNER, text_buffer, COL_LT_GREY);
	scr_text_centered(y + h - 2, txt_continue, COL_WHITE);
	wait_confirm();
}

// ---------------------------------------------------------------------------
// Ereignisse der Erkundung abspielen (Töne folgen später)
// ---------------------------------------------------------------------------

static void play_events(void)
{
	for (u8 i = 0; i < event_count; i++)
	{
		const Event * e = &events[i];
		if (e->type == EV_AMBIENT_TEXT)
			message_show(txt_ambient[e->a], COL_LT_BLUE);
		else if (e->type == EV_ACHIEVEMENT)
		{
			buf_reset();
			buf_text(txt_achievement);
			buf_char(' ');
			buf_text(txt_achievement_name[e->a]);
			message_show(text_buffer, COL_YELLOW);
		}
	}
}

// ---------------------------------------------------------------------------
// Unterbrechungen
// ---------------------------------------------------------------------------

static void handle_shift(void)
{
#ifdef DEMO
	demo_box = STOP_SHIFT;
#endif
	buf_reset();
	buf_text(txt_shift_text);
	show_message_box(txt_shift_title, COL_RED, COL_LT_RED);
	run_close_shift();
}

static void handle_trap(void)
{
#ifdef DEMO
	demo_box = BLOCK_TRAP;
#endif
	// Erst das Fenster, nach kurzer Pause das Ergebnis der Ausweichprobe
	u8 y = 4, h = 13;
	u8 ty = open_box(y, h, txt_trap_title, COL_ORANGE, COL_ORANGE);
	u8 x = scr_text(BOX_X + 2, ty, txt_trap_check, COL_MED_GREY) + 1;
	wait_frames(30); // 600 ms

	// Würfel der Probe: Erfolge (5+) grün, nachgewürfelte gelb
	for (u8 i = 0; i < dice_roll_count && x < BOX_X + BOX_W - 2; i++)
	{
		u8 r = dice_rolls[i];
		u8 value = r & 0x7f;
		scr_put(x++, ty, '0' + value, (r & ROLL_EXPLODED) ? COL_YELLOW : value >= 5 ? COL_LT_GREEN : COL_LT_GREY);
		x++;
	}

	run_reveal_trap();
	play_events();
	buf_reset();
	if (run.trap_success)
		buf_text(txt_trap_dodged);
	else if (run.trap_absorbed)
		buf_text(txt_trap_god);
	else
	{
		buf_text(txt_trap_hit_a);
		buf_char(' ');
		buf_number(run.trap_damage);
		buf_char(' ');
		buf_text(txt_trap_hit_b);
	}
	scr_wrap(BOX_X + 2, ty + 2, BOX_INNER, text_buffer, run.trap_success ? COL_LT_GREEN : COL_LT_RED);
	hud_draw();
	scr_text_centered(y + h - 2, txt_continue, COL_WHITE);
	wait_confirm();
	run_dismiss();
}

// Platzhalter, bis der Kampfbildschirm steht: Der Kampf gilt als gewonnen.
static void handle_combat(void)
{
#ifdef DEMO
	demo_box = BLOCK_COMBAT;
#endif
	buf_reset();
	if (run.combat_elite)
	{
		buf_text(txt_elite);
		buf_char(' ');
	}
	buf_text(txt_enemy[run.combat_type]);
	buf_char(TXT_NEWLINE);
	buf_char(TXT_NEWLINE);
	buf_text(txt_combat_stub);
	show_message_box(txt_combat_title, COL_RED, COL_LT_RED);

	combat_create(&run.player, run.combat_type, run.combat_elite);
	run_end_combat(true);
}

static void handle_journal(void)
{
#ifdef DEMO
	demo_box = BLOCK_JOURNAL;
#endif
	buf_reset();
	buf_text(txt_journal_head[run.journal_id]);
	buf_char(TXT_NEWLINE);
	buf_char(TXT_NEWLINE);
	buf_char('"');
	buf_text(txt_journal_text[run.journal_id]);
	buf_char('"');
	show_message_box(txt_journal_title, COL_YELLOW, COL_YELLOW);
	run_dismiss();
}

static void handle_victory(void)
{
#ifdef DEMO
	demo_box = BLOCK_VICTORY;
#endif
	buf_reset();
	if (run.victory_level_cleared)
	{
		buf_text(txt_cleared_text);
		show_message_box(txt_cleared_title, COL_GREEN, COL_LT_GREEN);
	}
	else
	{
		buf_text(txt_victory_a);
		buf_char(' ');
		buf_number(run.victory_healed);
		buf_char(' ');
		buf_text(txt_victory_b);
		show_message_box(txt_victory_title, COL_GREEN, COL_LT_GREEN);
	}
	run_dismiss();
}

static void handle_level_complete(void)
{
#ifdef DEMO
	demo_box = BLOCK_LEVEL_COMPLETE;
#endif
	u8 title[24];
	buf_reset();
	buf_text(txt_level_done_a);
	buf_char(' ');
	buf_number(run.cleared_level);
	buf_char(' ');
	buf_text(txt_level_done_b);
	u8 n = 0;
	while (text_buffer[n] != TXT_END && n < 23)
	{
		title[n] = text_buffer[n];
		n++;
	}
	title[n] = TXT_END;

	buf_reset();
	buf_text(txt_level_done_text);
	show_message_box(title, COL_CYAN, COL_CYAN);
	run_dismiss(); // erzeugt die nächste Ebene
	message_clear();
}

static void handle_death(void)
{
#ifdef DEMO
	demo_box = BLOCK_DEATH;
#endif
	buf_reset();
	buf_text(txt_death_text);
	buf_char(TXT_NEWLINE);
	buf_char(TXT_NEWLINE);
	buf_text(txt_death_bonus_a);
	buf_number(run.total_kills);
	buf_char(' ');
	buf_text(txt_death_bonus_b);
	show_message_box(txt_death_title, COL_RED, COL_LT_RED);
}

// ---------------------------------------------------------------------------
// Spiel
// ---------------------------------------------------------------------------

// Cheat-Code IDDQD: die letzten fünf Tasten
static const u8 cheat[5] = {'I', 'D', 'D', 'Q', 'D'};
static u8 cheat_pos;

static bool cheat_typed(u8 key)
{
	if (key == cheat[cheat_pos])
		cheat_pos++;
	else
		cheat_pos = key == cheat[0] ? 1 : 0;
	if (cheat_pos == 5)
	{
		cheat_pos = 0;
		return true;
	}
	return false;
}

static void title_screen(u8 incarnation)
{
	scr_clear();
	scr_text_centered(8, txt_title, COL_CYAN);
	scr_text_centered(10, txt_subtitle, COL_LT_BLUE);
	if (incarnation > 0)
	{
		u8 x = scr_text(13, 14, txt_hud_incarnation, COL_MED_GREY);
		scr_number(x + 1, 14, incarnation, COL_PURPLE);
	}
	scr_text_centered(18, txt_press_key, COL_LT_GREY);
	wait_any();
}

// Ein Lauf bis zum Tod. Rückgabe: Kills (= LP-Bonus fürs nächste Leben).
static u16 play_run(u8 incarnation, u8 kill_bonus)
{
	run_create(incarnation, kill_bonus);
	run_start();
	scr_clear();
	cheat_pos = 0;

	for (;;)
	{
		map_draw();
		hud_draw();

		if (run.shift_overlay)
		{
			handle_shift();
			continue;
		}
		switch (run.blocker)
		{
		case BLOCK_TRAP:
			handle_trap();
			play_events();
			continue;
		case BLOCK_COMBAT:
			handle_combat();
			play_events();
			continue;
		case BLOCK_JOURNAL:
			handle_journal();
			continue;
		case BLOCK_VICTORY:
			handle_victory();
			play_events();
			continue;
		case BLOCK_LEVEL_COMPLETE:
			handle_level_complete();
			continue;
		case BLOCK_DEATH:
			handle_death();
			return run.total_kills;
		}

		// Auf einen Schritt warten
		u8 in;
		do
		{
			vic_waitFrame();
			in = input_poll();
			if (in == IN_OTHER && cheat_typed(last_key))
			{
				run_toggle_god_mode();
				play_events();
				map_draw();
				hud_draw();
			}
		} while (in < IN_UP || in > IN_RIGHT);

		message_clear();
		run_move(in - IN_UP); // IN_UP..IN_RIGHT entsprechen DIR_UP..DIR_RIGHT
		play_events();
	}
}

int main(void)
{
	scr_init();

	u8 incarnation = 0;
	u8 kill_bonus = 0;
	for (;;)
	{
		title_screen(incarnation);
		// Startwert aus dem Zeitpunkt des Tastendrucks: Zeitgeber A der CIA 1 und Rasterzeile
		u32 seed = cia1.ta;
		seed = (seed << 8) ^ vic.raster;
		u32 life = incarnation;
		seed ^= life << 24;
#ifdef DEMO
		seed = DEMO_SEED;
#endif
		rng_seed(seed);

		u16 kills = play_run(incarnation, kill_bonus);
		// Wie im Browserspiel: Inkarnation +1, LP-Bonus = Kills des letzten Lebens
		if (incarnation < 255)
			incarnation++;
		kill_bonus = kills > 200 ? 200 : (u8)kills;
	}
	return 0;
}
