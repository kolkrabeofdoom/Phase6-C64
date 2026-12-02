#include "run.h"
#include "rng.h"
#include "tables.h"

RunState run;
bool run_reveal_pending;

static const i8 step_x[4] = {0, 0, -1, 1};
static const i8 step_y[4] = {-1, 1, 0, 0};

static void begin_step(void)
{
	event_count = 0;
	run_reveal_pending = false;
}

static void emit(u8 type, u8 a, u8 b)
{
	if (event_count < MAX_EVENTS)
	{
		Event * e = &events[event_count++];
		e->type = type;
		e->a = a;
		e->b = b;
		e->c = 0;
		e->d = 0;
	}
}

bool run_can_move(void)
{
	return run.started && run.blocker == BLOCK_NONE && !run.shift_overlay;
}

static void enter_level(u8 level)
{
	level_generate(level);
	run.player.x = START_X;
	run.player.y = START_Y;
	run.found_journals = 0;
	run.initial_journal_count = journal_total;
}

// Ebene geschafft: Erfolge, nächste Ebene ankündigen (erzeugt wird sie beim Bestätigen).
static void complete_level(void)
{
	u8 cleared = run.level;
	if (cleared == 1)
		emit(EV_ACHIEVEMENT, ACH_LEVEL_2, 0);
	if (cleared == 4)
		emit(EV_ACHIEVEMENT, ACH_LEVEL_5, 0);
	if (cleared == 9)
		emit(EV_ACHIEVEMENT, ACH_LEVEL_10, 0);
	if (run.level < 255)
		run.level = cleared + 1;
	run.killed_this_level = 0;
	run.blocker = BLOCK_LEVEL_COMPLETE;
	run.cleared_level = cleared;
}

// Tagebucheintrag auf dem Feld aufheben (falls vorhanden).
static bool pick_up_journal(u8 x, u8 y)
{
	for (u8 i = 0; i < journal_total; i++)
	{
		if (journals[i].x == x && journals[i].y == y)
		{
			u8 id = journals[i].id;
			journal_total--;
			for (u8 j = i; j < journal_total; j++)
				journals[j] = journals[j + 1];
			run.found_journals++;
			if (run.found_journals == run.initial_journal_count)
				emit(EV_ACHIEVEMENT, ACH_ARCHIVIST, 0);
			run.blocker = BLOCK_JOURNAL;
			run.journal_id = id;
			return true;
		}
	}
	return false;
}

// Steht ein Monster auf dem Feld, beginnt der Kampf gegen genau dieses Monster.
static bool start_combat_at(u8 x, u8 y)
{
	for (u8 i = 0; i < monster_total; i++)
	{
		if (monsters[i].x == x && monsters[i].y == y)
		{
			run.combat_type = monsters[i].type;
			run.combat_elite = monsters[i].is_elite;
			monster_total--;
			for (u8 j = i; j < monster_total; j++)
				monsters[j] = monsters[j + 1];
			run.blocker = BLOCK_COMBAT;
			return true;
		}
	}
	return false;
}

static void die(void)
{
	if (run.incarnation == 0)
		emit(EV_ACHIEVEMENT, ACH_REBORN, 0);
	emit(EV_DEATH, (u8)(run.total_kills & 0xff), (u8)(run.total_kills >> 8));
	run.blocker = BLOCK_DEATH;
}

// ---------------------------------------------------------------------------
// Lauf
// ---------------------------------------------------------------------------

void run_create(u8 incarnation, u8 kill_bonus)
{
	begin_step();
	run.started = false;
	run.level = 1;
	player_init(&run.player);
	run.player.max_hp += kill_bonus;
	run.player.hp = run.player.max_hp;
	monster_total = 0;
	journal_total = 0;
	trap_total = 0;
	run.found_journals = 0;
	run.initial_journal_count = 0;
	run.step_counter = 0;
	run.wall_hug_counter = 0;
	run.shift_event_triggered = false;
	run.shift_overlay = false;
	run.killed_this_level = 0;
	run.total_kills = 0;
	run.incarnation = incarnation;
	run.blocker = BLOCK_NONE;
}

void run_start(void)
{
	begin_step();
	if (run.started)
		return;
	run.started = true;
	enter_level(run.level);
}

void run_move(u8 dir)
{
	begin_step();
	if (dir > DIR_RIGHT || !run_can_move())
		return;

	i8 sx = (i8)run.player.x + step_x[dir];
	i8 sy = (i8)run.player.y + step_y[dir];
	if (sx < 0 || sx >= MAZE_WIDTH || sy < 0 || sy >= MAZE_HEIGHT)
		return;
	u8 nx = sx, ny = sy;

	if (cells[ny][nx] & CELL_WALL)
	{
		if (run.wall_hug_counter < 0xffff)
			run.wall_hug_counter++;
		if (run.wall_hug_counter >= WALL_HUG_ACHIEVEMENT_AT)
			emit(EV_ACHIEVEMENT, ACH_WALL_HUGGER, 0);
		return;
	}

	// Bewegung
	run.player.x = nx;
	run.player.y = ny;
	if (run.step_counter < 0xffff)
		run.step_counter++;
	if (run.level == 1 && run.step_counter == SHIFT_EVENT_STEP && !run.shift_event_triggered)
	{
		run.shift_event_triggered = true;
		run.shift_overlay = true;
	}

	// Ambient-Ereignis
	if (rng_chance(CHANCE_AMBIENT))
	{
		u8 ev = rng_int(AMBIENT_COUNT);
		if (ev == AMBIENT_SCRAPE)
			emit(EV_SOUND, SND_SCRAPE, 0);
		else if (ev == AMBIENT_WHISPER)
			emit(EV_SOUND, SND_WHISPER, 0);
		else
			emit(EV_AMBIENT_TEXT, ev, 0);
	}

	// Sicht und Monster
	level_update_fog(nx, ny);
	level_move_monsters(nx, ny);

	// 1. Falle (hat Vorrang und beendet die Prüfung)
	for (u8 i = 0; i < trap_total; i++)
	{
		if (!traps[i].triggered && traps[i].x == nx && traps[i].y == ny)
		{
			traps[i].triggered = true;
			emit(EV_SOUND, SND_TRAP, 0);
			dice_reset();
			TrapResult r = resolve_trap(&run.player);
			run.blocker = BLOCK_TRAP;
			run.trap_revealed = false;
			run.trap_success = r.success;
			run.trap_damage = r.damage;
			run.trap_absorbed = false;
			run_reveal_pending = true;
			return;
		}
	}

	// 2. Monster → Kampf gegen genau dieses Monster
	if (start_combat_at(nx, ny))
		return;

	// 3. Tagebuch
	if (pick_up_journal(nx, ny))
		return;

	// 4. Ausgang (nur wenn die Ebene gesäubert ist)
	if (nx == EXIT_X && ny == EXIT_Y && monster_total == 0)
		complete_level();
}

void run_reveal_trap(void)
{
	begin_step();
	if (run.blocker != BLOCK_TRAP || run.trap_revealed)
		return;
	if (run.trap_success)
		emit(EV_ACHIEVEMENT, ACH_LUCKY_ESCAPE, 0);
	else if (run.player.god_mode)
		run.trap_absorbed = true; // IDDQD: Die Falle schnappt zu, verletzt aber nicht
	else
		apply_damage_to_hp(&run.player, run.trap_damage);
	run.trap_revealed = true;
}

void run_close_shift(void)
{
	begin_step();
	run.shift_overlay = false;
}

void run_dismiss(void)
{
	begin_step();
	switch (run.blocker)
	{
	case BLOCK_TRAP:
		if (!run.trap_revealed)
			return;
		run.blocker = BLOCK_NONE;
		if (run.player.hp == 0)
		{
			die();
			break;
		}
		// Die Falle hatte Vorrang – ist im selben Schritt ein Monster auf dein Feld gezogen,
		// beginnt der Kampf jetzt. Sonst wird ein Tagebucheintrag unter der Falle aufgehoben.
		if (start_combat_at(run.player.x, run.player.y))
			break;
		pick_up_journal(run.player.x, run.player.y);
		break;
	case BLOCK_JOURNAL:
		run.blocker = BLOCK_NONE;
		break;
	case BLOCK_VICTORY:
		run.blocker = BLOCK_NONE;
		// Lag auf dem Kampffeld ein Tagebucheintrag, wird er nach dem Sieg aufgehoben.
		if (pick_up_journal(run.player.x, run.player.y))
			break;
		// Letztes Monster direkt auf dem Ausgang besiegt → Ebene ist geschafft.
		if (run.player.x == EXIT_X && run.player.y == EXIT_Y && monster_total == 0)
			complete_level();
		break;
	case BLOCK_LEVEL_COMPLETE:
		run.blocker = BLOCK_NONE;
		enter_level(run.level);
		break;
	default:
		// Kampf endet über run_end_combat, Tod über einen neuen Lauf
		break;
	}
}

void run_end_combat(bool won)
{
	begin_step();
	if (run.blocker != BLOCK_COMBAT)
		return;

	run.player = combat.player;
	if (!won)
	{
		die();
		return;
	}

	if (run.killed_this_level < 255)
		run.killed_this_level++;
	if (run.total_kills < 0xffff)
		run.total_kills++;
	emit(EV_DEFEATED_TYPE, combat.enemy.type, 0);

	run.victory_healed = apply_victory_recovery(&run.player);
	run.victory_level_cleared = monster_total == 0;
	run.blocker = BLOCK_VICTORY;
}

void run_toggle_god_mode(void)
{
	begin_step();
	if (!run.started || run.blocker == BLOCK_DEATH)
		return;
	bool on = !run.player.god_mode;
	run.player.god_mode = on;
	if (on)
		emit(EV_ACHIEVEMENT, ACH_DOOMED, 0);
	emit(EV_SOUND, on ? SND_LAUGH : SND_MISS, 0);
	emit(EV_AMBIENT_TEXT, on ? AMBIENT_GOD_ON : AMBIENT_GOD_OFF, 0);
}

void run_activate_konami(void)
{
	begin_step();
	if (!run.started || run.blocker == BLOCK_DEATH || run.player.god_mode)
		return;
	run.player.god_mode = true;
	emit(EV_ACHIEVEMENT, ACH_DOOMED, 0);
	emit(EV_SOUND, SND_LAUGH, 0);
	emit(EV_AMBIENT_TEXT, AMBIENT_KONAMI, 0);
}
