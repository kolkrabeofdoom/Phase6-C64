// Phase Six: NEXUS – Labyrinth für den C64.
//
#include <c64/vic.h>
#include <c64/cia.h>
#include <c64/memmap.h>
#include "core/rng.h"
#include "core/run.h"
#include "ui/screen.h"
#include "ui/texts.h"
#include "ui/map.h"
#include "ui/input.h"
#include "ui/fight.h"
#include "ui/storage.h"
#include "ui/pages.h"
#include "ui/sound.h"
#include "ui/title.h"

// Speicher: BASIC wird ausgeblendet, das Programm darf bis $C000 reichen (dahinter liegen
// Zeichensatz und Bildschirm). Der Stapel liegt im alten Bildschirmspeicher $0400–$07FF, den
// das Spiel nicht benutzt. Dynamischen Speicher braucht es nicht.
//   $C000 Zeichensatz, $C800 Bildschirm, $CC00 Fenster des Entpackers (title.c)
//   $E000 Titelbild, $FC00 dessen Farbmatrix (RAM unter dem Kernal)
#pragma region(main, 0x0880, 0xc000, , , {code, data, bss, heap})
#pragma region(lowstack, 0x0400, 0x0800, , , {stack})
#pragma heapsize(0)
#pragma stacksize(1024)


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
	save_flush(); // während das Fenster steht
	wait_confirm();
}

// ---------------------------------------------------------------------------
// Ereignisse der Erkundung abspielen (Töne folgen später)
// ---------------------------------------------------------------------------

// Ein neuer Erfolg hat in der Meldungszeile Vorrang vor Begleittexten desselben Schritts
static bool achievement_shown;

static void show_achievement(u8 id)
{
	// nur beim ersten Mal melden (und speichern)
	if (!save_unlock(id))
		return;
	achievement_shown = true;
	buf_reset();
	buf_text(txt_achievement);
	buf_char(' ');
	buf_text(txt_achievement_name[id]);
	message_show(text_buffer, COL_YELLOW);
}

static void play_events(void)
{
	achievement_shown = false;
	for (u8 i = 0; i < event_count; i++)
	{
		const Event * e = &events[i];
		switch (e->type)
		{
		case EV_SOUND:
			snd_play(e->a);
			break;
		case EV_AMBIENT_TEXT:
			if (!achievement_shown)
				message_show(txt_ambient[e->a], COL_LT_BLUE);
			break;
		case EV_ACHIEVEMENT:
			show_achievement(e->a);
			break;
		case EV_DEFEATED_TYPE:
			// „Kammerjäger“: jeden Gegnertyp einmal besiegt (über alle Leben hinweg)
			if (save_defeated(e->a))
				show_achievement(ACH_EXTERMINATOR);
			break;
		case EV_DEATH:
			save_death(e->a | ((u16)e->b << 8));
			break;
		}
	}
}

// ---------------------------------------------------------------------------
// Unterbrechungen
// ---------------------------------------------------------------------------

static void handle_shift(void)
{
#ifdef DEMO
	demo_box = DEMO_SHIFT;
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
	save_flush(); // während das Fenster steht
	wait_confirm();
	run_dismiss();
}

static void handle_combat(void)
{
	bool won = fight_play();
	run_end_combat(won);
	scr_clear();
	play_events();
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
	snd_set_level(run.level);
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

// Konami-Code auf dem Titelbild: ↑ ↑ ↓ ↓ ← → ← → B A. Mit dem Joystick stehen zwei Feuerknopf-
// Drücke für B und A. Richtungen starten das Spiel nie – sonst ließe sich der Code nicht eingeben.
static const u8 konami[8] = {IN_UP, IN_UP, IN_DOWN, IN_DOWN, IN_LEFT, IN_RIGHT, IN_LEFT, IN_RIGHT};

// Rückgabe: true, wenn das Spiel mit dem Konami-Code gestartet wurde.
static void title_texts(u8 incarnation)
{
	title_show();
	scr_text_centered(TITLE_TEXT_ROW, txt_press_key, COL_LT_GREY);
	if (!save_works)
		scr_text_centered(TITLE_TEXT_ROW + 1, txt_save_failed, COL_ORANGE);
	else if (incarnation > 0)
	{
		u8 x = scr_text(13, TITLE_TEXT_ROW + 1, txt_hud_incarnation, COL_MED_GREY);
		scr_number(x + 1, TITLE_TEXT_ROW + 1, incarnation, COL_PURPLE);
	}
	scr_text_centered(TITLE_TEXT_ROW + 2, txt_keys_hint, COL_MED_GREY);
}

static bool title_screen(u8 incarnation)
{
	save_flush();
	title_texts(incarnation);
	snd_music(MUSIC_INTRO);

#ifdef DEMO
	return false;
#else
	u8 pos = 0; // wie viele Schritte des Codes schon stimmen (8 Richtungen, dann B, dann A)
	for (;;)
	{
		title_frame();
		u8 in = input_poll();
		if (in == IN_NONE)
			continue;
		if (in == IN_OTHER)
		{
			if (input_key == 136) // F7: Ton an/aus
			{
				snd_toggle();
				continue;
			}
			if (input_key == 134) // F3: Charakterwerte gibt es erst im Spiel
				continue;
			if (page_for_key(input_key)) // F1 Anleitung, F5 Erfolge
			{
				title_texts(incarnation);
				continue;
			}
		}
		if (in >= IN_UP && in <= IN_RIGHT)
		{
			if (pos < 8 && in == konami[pos])
				pos++;
			else
				pos = in == IN_UP ? 1 : 0;
			continue;
		}
		// Feuer oder Taste: Fortsetzung des Codes oder Spielstart
		bool fire = in == IN_FIRE && input_key == 0; // Joystick-Knopf (nicht RETURN/Leertaste)
		if (pos == 8 && (fire || input_key == 'B'))
		{
			pos = 9;
			continue;
		}
		if (pos == 9 && (fire || input_key == 'A'))
			return true;
		return false;
	}
#endif
}

// Ein Lauf bis zum Tod. Mit dem Konami-Code beginnt er unverwundbar.
static void play_run(u8 incarnation, u8 kill_bonus, bool with_konami)
{
	run_create(incarnation, kill_bonus);
	run_start();
	scr_clear();
	snd_set_level(run.level);
	snd_music(MUSIC_GAME);
	if (with_konami)
	{
		run_activate_konami();
		play_events();
	}
	cheat_reset();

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
			save_flush(); // vor der neuen Musik, damit sie nicht gleich wieder stockt
			snd_music(MUSIC_OVER);
			handle_death();
			return;
		}

		// Auf einen Schritt warten
		u8 in;
		do
		{
			vic_waitFrame();
			in = input_poll();
			if (in == IN_OTHER && cheat_typed(input_key))
			{
				run_toggle_god_mode();
				play_events();
				map_draw();
				hud_draw();
			}
			else if (in == IN_OTHER && input_key == 136) // F7: Ton an/aus
			{
				snd_toggle();
			}
			else if (in == IN_OTHER && page_for_key(input_key))
			{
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
	mmap_set(MMAP_NO_BASIC);
	// Bild aus, solange ausgepackt wird: Der Stapel liegt im Bildschirmspeicher von BASIC
	vic.color_border = COL_BLACK;
	vic.ctrl1 = 0x0b;
	title_init(); // zuerst: gibt den Arbeitsspeicher im gepackten Bild frei
	scr_init();
	snd_init();
	save_load();

	for (;;)
	{
		bool with_konami = title_screen(save.incarnations);
		// Startwert aus dem Zeitpunkt des Tastendrucks: Zeitgeber A der CIA 1 und Rasterzeile
		u32 seed = cia1.ta;
		seed = (seed << 8) ^ vic.raster;
		u32 life = save.incarnations;
		seed ^= life << 24;
#ifdef DEMO
#ifndef DEMO_SEED
#define DEMO_SEED 1
#endif
		seed = DEMO_SEED;
#endif
		rng_seed(seed);

		// Inkarnation und LP-Bonus kommen aus dem Spielstand; der Tod schreibt sie fort
		play_run(save.incarnations, save.kill_bonus, with_konami);
	}
	return 0;
}
