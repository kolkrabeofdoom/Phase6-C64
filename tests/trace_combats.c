// Spielt 600 komplette Kämpfe mit demselben Bot wie der Golden-Master-Test des Browserspiels
// (tests/combatDriver.ts dort) und gibt jeden Schritt aus: Ereignisse und Zustand.
// Die Ausgabe muss zeichengleich mit tests/reference/combats-600.txt sein.
#include <stdio.h>
#include "../src/core/rng.h"
#include "../src/core/engine.h"

#ifndef SEED_FROM
#define SEED_FROM 1
#endif
#ifndef SEED_TO
#define SEED_TO 600
#endif

static void print_events(void)
{
	for (u8 i = 0; i < event_count; i++)
	{
		const Event * e = &events[i];
		if (i)
			printf(" ");
		switch (e->type)
		{
		case EV_LOG:
			printf("g%d/%d", e->a, e->d);
			if (msg_argc[e->a] == 1)
				printf(":%d", e->b);
			else if (msg_argc[e->a] == 2)
				printf(":%d,%d", e->b, e->c);
			break;
		case EV_SOUND:
			printf("s%d", e->a);
			break;
		case EV_DICE:
			printf("d");
			for (u8 j = 0; j < e->b; j++)
			{
				u8 r = dice_rolls[e->a + j];
				printf("%s%s%d", j ? "," : "", (r & ROLL_EXPLODED) ? "!" : "", r & 0x7f);
			}
			break;
		case EV_ANIM:
			printf("a%d%d", e->a, e->b);
			break;
		case EV_POPUP:
			printf("p%d:%d", e->a, e->b);
			break;
		case EV_SHAKE:
			printf("k");
			break;
		case EV_ACHIEVEMENT:
			printf("h%d", e->a);
			break;
		default:
			printf("t%d", e->a);
			break;
		}
	}
}

static void print_step(const char * name)
{
	const Player * p = &combat.player;
	const Enemy * e = &combat.enemy;
	printf("%s | ", name);
	print_events();
	printf(" | P %d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d", p->hp, p->max_hp, p->boost_hp, p->schutz, p->aktionen, p->max_aktionen,
		p->nahkampf_skill, p->schnelligkeit, p->geschick, p->stress, p->eigenart, p->von_grauen_erfasst, p->bonus_wunden, p->blutend, p->geschockt,
		p->korrodiert, p->consumable, p->waffe, p->is_braced, p->has_reacted, p->hp_at_combat_start);
	printf(" E %d,%d,%d,%d,%d,%d,%d,%d,%d,%d", e->type, e->is_elite, e->hp, e->max_hp, e->schutz, e->skill, e->wunden, e->is_disarmed, e->is_stunned,
		e->is_channeling);
	printf(" S %d,%d,", combat.phase, combat.aim_bonus);
	if (combat.has_pending)
		printf("%d/%d/%d", combat.pending_normal, combat.pending_critical, combat.pending_wunden);
	else
		printf("-");
	printf(",%d,%d N %d,%u\n", combat.enemy_turn_source, combat.enemy_action_index, combat_next, combat_delay);
}

// Der Bot rotiert durch alle Aktionen und weicht jedem zweiten Angriff aus.
static const u8 order[7] = {ACT_AIM, ACT_ATTACK, ACT_MIGHTY, ACT_DISARM, ACT_BRACE, ACT_ITEM, ACT_ATTACK};
static const char * const action_names[7] = {"attack", "mighty", "disarm", "aim", "brace", "item", "endTurn"};

static u8 choose(u16 k)
{
	for (u8 i = 0; i < 7; i++)
	{
		u8 a = order[(k + i) % 7];
		if (combat_can_perform(a))
			return a;
	}
	return ACT_END_TURN;
}

static Player p;

int main(void)
{
	for (u16 seed = SEED_FROM; seed <= SEED_TO; seed++)
	{
		rng_seed(seed);
		player_init(&p);
		p.stress = seed % 4 == 1 ? 8 : 0;
		p.consumable = (seed % 2) ? ITEM_NONE : (seed % 4 == 0 ? ITEM_STUN_GRENADE : ITEM_ADRENALINE);

		printf("C %u\n", seed);
		combat_create(&p, (seed - 1) % 6, ((seed - 1) / 6) % 2 == 1);
		print_step("create");

		u16 k = 0;
		const char * result = "timeout";
		for (u16 i = 0; i < 2000; i++)
		{
			if (combat_next == NEXT_END_WIN)
			{
				result = "win";
				break;
			}
			if (combat_next == NEXT_END_LOSE)
			{
				result = "lose";
				break;
			}
			if (combat_next == NEXT_INTRO)
			{
				combat_resolve_intro();
				print_step("intro");
			}
			else if (combat_next == NEXT_ENEMY_TURN)
			{
				printf("+t1\n");
				combat_begin_enemy_turn();
				print_step("beginEnemyTurn");
			}
			else if (combat_next == NEXT_CONTINUE_ENEMY_TURN)
			{
				combat_continue_enemy_turn();
				print_step("continueEnemyTurn");
			}
			else if (combat_next == NEXT_START_PLAYER_TURN)
			{
				combat_start_player_turn();
				print_step("startPlayerTurn");
			}
			else if (combat.phase == PHASE_REACTION)
			{
				bool dodge = (k++ % 2) == 0;
				combat_resolve_reaction(dodge);
				print_step(dodge ? "dodge" : "takeHit");
			}
			else if (combat.phase == PHASE_PLAYER)
			{
				u8 a = choose(k++);
				if (a == ACT_END_TURN)
					combat_end_turn();
				else
					combat_player_action(a);
				print_step(action_names[a]);
			}
			else
			{
				result = "stuck";
				break;
			}
		}
		printf("R %s\n", result);
	}
	return 0;
}
