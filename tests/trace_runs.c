// Spielt 150 komplette Läufe (Erkundung + Kämpfe, bis zum Tod) mit demselben Bot wie der
// Golden-Master-Test des Browserspiels (tests/runDriver.ts dort): per Breitensuche zum
// nächsten Monster, danach zum Ausgang; Kämpfe mit dem rotierenden Bot.
// Die Ausgabe muss zeichengleich mit tests/reference/runs-150.txt sein.
#include <stdio.h>
#include "../src/core/rng.h"
#include "../src/core/run.h"

#ifndef SEED_FROM
#define SEED_FROM 1
#endif
#ifndef SEED_TO
#define SEED_TO 150
#endif

static const i8 dx[4] = {0, 0, -1, 1};
static const i8 dy[4] = {-1, 1, 0, 0};
static const char * const dir_names[4] = {"up", "down", "left", "right"};
static const char * const sound_names[] = {"dice", "miss", "critical_hit", "hit_player", "hit_enemy", "status_inflict", "status_bleed",
	"status_shock", "use_adrenaline", "use_stun_grenade", "loot", "scrape", "whisper", "trap", "laugh"};

// --- Breitensuche: erster Schritt eines kürzesten Wegs zu einem Ziel ------------------------
#define CELLS (MAZE_WIDTH * MAZE_HEIGHT)
static u8 first_step[MAZE_HEIGHT][MAZE_WIDTH];  // 0 = unbesucht, sonst Richtung + 1 (5 = Start)
static u8 goal[MAZE_HEIGHT][MAZE_WIDTH];
static u8 queue_x[CELLS], queue_y[CELLS];

static u8 next_dir(void)
{
	for (u8 y = 0; y < MAZE_HEIGHT; y++)
		for (u8 x = 0; x < MAZE_WIDTH; x++)
		{
			first_step[y][x] = 0;
			goal[y][x] = 0;
		}
	if (monster_total)
		for (u8 i = 0; i < monster_total; i++)
			goal[monsters[i].y][monsters[i].x] = 1;
	else
		goal[EXIT_Y][EXIT_X] = 1;

	u16 head = 0, tail = 0;
	queue_x[0] = run.player.x;
	queue_y[0] = run.player.y;
	tail = 1;
	first_step[run.player.y][run.player.x] = 5;
	while (head < tail)
	{
		u8 x = queue_x[head], y = queue_y[head];
		head++;
		for (u8 d = 0; d < 4; d++)
		{
			i8 nx = (i8)x + dx[d], ny = (i8)y + dy[d];
			if (nx < 0 || nx >= MAZE_WIDTH || ny < 0 || ny >= MAZE_HEIGHT)
				continue;
			if (first_step[ny][nx] || (cells[ny][nx] & CELL_WALL))
				continue;
			u8 from = first_step[y][x];
			first_step[ny][nx] = from == 5 ? d + 1 : from;
			if (goal[ny][nx])
				return first_step[ny][nx] - 1;
			queue_x[tail] = nx;
			queue_y[tail] = ny;
			tail++;
		}
	}
	// Ziel steht auf dem eigenen Feld: einen Schritt zur Seite gehen
	for (u8 d = 0; d < 4; d++)
	{
		i8 nx = (i8)run.player.x + dx[d], ny = (i8)run.player.y + dy[d];
		if (nx >= 0 && nx < MAZE_WIDTH && ny >= 0 && ny < MAZE_HEIGHT && !(cells[ny][nx] & CELL_WALL))
			return d;
	}
	return 255;
}

// --- Kampf mit dem rotierenden Bot (wie tests/trace_combats.c, ohne Ausgabe) -----------------
static const u8 order[7] = {ACT_AIM, ACT_ATTACK, ACT_MIGHTY, ACT_DISARM, ACT_BRACE, ACT_ITEM, ACT_ATTACK};
static u16 fight_steps;

static bool fight(void)
{
	u16 k = 0;
	combat_create(&run.player, run.combat_type, run.combat_elite);
	fight_steps = 1;
	for (u16 i = 0; i < 2000; i++)
	{
		if (combat_next == NEXT_END_WIN)
			return true;
		if (combat_next == NEXT_END_LOSE)
			return false;
		if (combat_next == NEXT_INTRO)
			combat_resolve_intro();
		else if (combat_next == NEXT_ENEMY_TURN)
			combat_begin_enemy_turn();
		else if (combat_next == NEXT_CONTINUE_ENEMY_TURN)
			combat_continue_enemy_turn();
		else if (combat_next == NEXT_START_PLAYER_TURN)
			combat_start_player_turn();
		else if (combat.phase == PHASE_REACTION)
			combat_resolve_reaction((k++ % 2) == 0);
		else
		{
			u8 a = ACT_END_TURN;
			for (u8 j = 0; j < 7; j++)
			{
				u8 c = order[(k + j) % 7];
				if (combat_can_perform(c))
				{
					a = c;
					break;
				}
			}
			k++;
			if (a == ACT_END_TURN)
				combat_end_turn();
			else
				combat_player_action(a);
		}
		fight_steps++;
	}
	return false;
}

// --- Ausgabe -------------------------------------------------------------------------------
static void print_line(const char * name)
{
	u16 revealed = 0, visible = 0;
	for (u8 y = 0; y < MAZE_HEIGHT; y++)
		for (u8 x = 0; x < MAZE_WIDTH; x++)
		{
			if (cells[y][x] & CELL_REVEALED)
				revealed++;
			if (cells[y][x] & CELL_VISIBLE)
				visible++;
		}
	u16 h = 0;
	for (u8 i = 0; i < monster_total; i++)
		h = (u16)(h * 31 + monsters[i].x * 32 + monsters[i].y + (monsters[i].is_elite ? 1000 : 0) + monsters[i].type * 100);

	printf("%s L%d @%d,%d hp=%d/%d m=%d b=", name, run.level, run.player.x, run.player.y, run.player.hp, run.player.max_hp, monster_total);
	switch (run.blocker)
	{
	case BLOCK_TRAP:
		printf("1:%d,%d,%d,%d", run.trap_revealed, run.trap_success, run.trap_damage, run.trap_absorbed);
		break;
	case BLOCK_COMBAT:
		printf("2:%d,%d", run.combat_type, run.combat_elite);
		break;
	case BLOCK_JOURNAL:
		printf("3:%d", run.journal_id);
		break;
	case BLOCK_VICTORY:
		printf("4:%d,%d", run.victory_healed, run.victory_level_cleared);
		break;
	case BLOCK_LEVEL_COMPLETE:
		printf("5:%d,%d", run.cleared_level, run.level);
		break;
	case BLOCK_DEATH:
		printf("6:%u", run.total_kills);
		break;
	default:
		printf("0");
		break;
	}
	printf(" c=%u,%u,%u,%d,%d,%d%d f=%u,%u h=%u n=%d |", run.step_counter, run.wall_hug_counter, run.total_kills, run.found_journals,
		run.initial_journal_count, run.shift_event_triggered, run.shift_overlay, revealed, visible, h, run_reveal_pending);
	// Das Original trennt die Ereignisse mit Leerzeichen; ohne Ereignisse endet die Zeile mit "| "
	if (event_count == 0)
		printf(" ");
	for (u8 i = 0; i < event_count; i++)
	{
		const Event * e = &events[i];
		switch (e->type)
		{
		case EV_SOUND:
			printf(" s:%s", sound_names[e->a]);
			break;
		case EV_AMBIENT_TEXT:
			printf(" a%d", e->a);
			break;
		case EV_ACHIEVEMENT:
			printf(" h%d", e->a);
			break;
		case EV_DEFEATED_TYPE:
			printf(" x%d", e->a);
			break;
		default:
			printf(" D%u", (u16)(e->a | (e->b << 8)));
			break;
		}
	}
	printf("\n");
}

int main(void)
{
	for (u16 seed = SEED_FROM; seed <= SEED_TO; seed++)
	{
		rng_seed(seed);
		run_create(seed % 3, seed % 5);
		u16 steps = 0;
		printf("RUN %u\n", seed);
		run_start();
		print_line("start");

		for (u16 i = 0; i < 4000; i++)
		{
			if (run.blocker == BLOCK_DEATH)
				break;
			if (run.shift_overlay)
			{
				run_close_shift();
				print_line("closeShift");
			}
			else if (run.blocker == BLOCK_TRAP)
			{
				if (run.trap_revealed)
				{
					run_dismiss();
					print_line("dismissTrap");
				}
				else
				{
					run_reveal_trap();
					print_line("revealTrap");
				}
			}
			else if (run.blocker == BLOCK_COMBAT)
			{
				bool won = fight();
				printf("fight %d%s %s %u\n", run.combat_type, run.combat_elite ? "*" : "", won ? "win" : "lose", fight_steps);
				run_end_combat(won);
				print_line("endCombat");
			}
			else if (run.blocker != BLOCK_NONE)
			{
				run_dismiss();
				print_line("dismiss");
			}
			else
			{
				u8 d = next_dir();
				if (d == 255)
					break;
				steps++;
				run_move(d);
				print_line(dir_names[d]);
			}
		}

		const Player * p = &run.player;
		printf("END L%d kills=%u steps=%u P %d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n", run.level, run.total_kills, steps, p->hp,
			p->max_hp, p->boost_hp, p->schutz, p->aktionen, p->max_aktionen, p->nahkampf_skill, p->schnelligkeit, p->geschick, p->stress, p->eigenart,
			p->von_grauen_erfasst, p->bonus_wunden, p->blutend, p->geschockt, p->korrodiert, p->consumable, p->waffe, p->is_braced, p->has_reacted);
	}
	return 0;
}
