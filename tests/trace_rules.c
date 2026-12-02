// Spielt für jeden Seed denselben festen Ablauf durch wie der Golden-Master-Test des
// Browserspiels (tests/golden-master.test.ts dort) und gibt ihn als Text aus.
// Die Ausgabe muss zeichengleich mit tests/reference/rules-500.txt sein.
//
// Läuft auf dem PC (gcc) und im 6502-Emulator von Oscar64 (oscar64 -e).
#include <stdio.h>
#include "../src/core/rng.h"
#include "../src/core/dice.h"
#include "../src/core/combat.h"
#include "../src/core/level.h"

#ifndef SEED_FROM
#define SEED_FROM 1
#endif
#ifndef SEED_TO
#define SEED_TO 500
#endif

static char line[MAZE_WIDTH + 1];

static void trace_level(u8 level)
{
	level_generate(level);
	// Das Original gibt das Labyrinth vor der Sichtberechnung der Schritte aus; die Wände ändern sich nicht.
	for (u8 y = 0; y < MAZE_HEIGHT; y++)
	{
		for (u8 x = 0; x < MAZE_WIDTH; x++)
			line[x] = (cells[y][x] & CELL_WALL) ? '#' : '.';
		line[MAZE_WIDTH] = 0;
		printf("%s\n", line);
	}

	printf("L%d monsters=", level);
	for (u8 i = 0; i < monster_total; i++)
		printf("%s%d%s@%d,%d", i ? " " : "", monsters[i].type, monsters[i].is_elite ? "*" : "", monsters[i].x, monsters[i].y);
	printf("\nL%d journals=", level);
	for (u8 i = 0; i < journal_total; i++)
		printf("%s%d@%d,%d", i ? " " : "", journals[i].id, journals[i].x, journals[i].y);
	printf("\nL%d traps=", level);
	for (u8 i = 0; i < trap_total; i++)
		printf("%s%d,%d", i ? " " : "", traps[i].x, traps[i].y);

	// Ein paar Schritte Monsterbewegung (Spieler läuft am Startgang entlang)
	u8 px = 1;
	for (u8 step = 0; step < 12; step++)
	{
		if (!(cells[1][px + 1] & CELL_WALL))
			px++;
		level_update_fog(px, 1);
		level_move_monsters(px, 1);
	}
	printf("\nL%d moved=", level);
	for (u8 i = 0; i < monster_total; i++)
		printf("%s%d,%d", i ? " " : "", monsters[i].x, monsters[i].y);
	printf("\n");
	for (u8 y = 0; y < MAZE_HEIGHT; y++)
	{
		for (u8 x = 0; x < MAZE_WIDTH; x++)
			line[x] = (cells[y][x] & CELL_VISIBLE) ? 'V' : (cells[y][x] & CELL_REVEALED) ? 'r' : '-';
		line[MAZE_WIDTH] = 0;
		printf("%s\n", line);
	}
}

static Player p;
static Enemy e;

static void trace_fight(u8 type, bool elite)
{
	create_combat_enemy(&e, type, elite, &p);
	CheckRoll stress = roll_check(p.logik + p.willenskraft, 5);
	u8 eigenart = apply_stress(&p, stress.success ? 1 : 2);
	u8 stress_after = p.stress;
	bool dodge = roll_passive_dodge(&e);
	AttackRoll atk = roll_attack(get_attack_dice(&p, elite ? 2 : 0));
	u8 dmg = calculate_damage(atk.normal_hits, atk.critical_hits, get_player_wunden(&p), e.schutz);
	bool on_hit = roll_on_hit(&e);
	bool channel = roll_channel_start(&e);
	EnemyAttack ea = get_enemy_attack(&e);
	AttackRoll eatk = roll_attack(ea.dice);
	u8 taken = calculate_damage(eatk.normal_hits, eatk.critical_hits, ea.wunden, get_effective_protection(&p));
	apply_damage_to_hp(&p, taken);
	if (e.status_type != STATUS_NONE)
		p.blutend++;
	// Das Original übernimmt aus dem Zugbeginn nur LP, Boost und Blutung
	u8 geschockt = p.geschockt, korrodiert = p.korrodiert;
	tick_status_at_turn_start(&p);
	p.geschockt = geschockt;
	p.korrodiert = korrodiert;
	u8 loot = roll_elite_loot(&e, &p);
	u8 weapon = roll_weapon_loot(&p);
	if (loot != ITEM_NONE)
		p.consumable = loot;
	if (weapon != WEAPON_NONE)
		p.waffe = weapon;
	apply_victory_recovery(&p);

	printf("F %d%s hp=%d stress=%d/%d", type, elite ? "*" : "", e.hp, stress.max_roll, stress_after);
	if (eigenart != EIGENART_NONE)
		printf(":%d", eigenart);
	printf(" dodge=%d atk=%d/%d->%d onHit=%d channel=%d eatk=%d/%d->%d loot=", dodge, atk.normal_hits, atk.critical_hits, dmg, on_hit, channel,
		eatk.normal_hits, eatk.critical_hits, taken);
	if (loot != ITEM_NONE)
		printf("%d", loot);
	else
		printf("-");
	printf(" weapon=");
	if (weapon != WEAPON_NONE)
		printf("%d", weapon);
	else
		printf("-");
	printf(" player=%d/%d\n", p.hp, p.max_hp);
}

int main(void)
{
	for (u16 seed = SEED_FROM; seed <= SEED_TO; seed++)
	{
		rng_seed(seed);
		printf("S %u\n", seed);
		trace_level(1);
		trace_level(2);
		trace_level(5);

		player_init(&p);
		p.stress = 6;
		for (u8 type = 0; type < ENEMY_TYPE_COUNT; type++)
		{
			trace_fight(type, false);
			trace_fight(type, true);
		}

		printf("T");
		for (u8 i = 0; i < 5; i++)
		{
			TrapResult t = resolve_trap(&p);
			printf(" %d%s%d", t.max_roll, t.success ? "+" : "-", t.damage);
		}
		printf("\n");
	}
	return 0;
}
