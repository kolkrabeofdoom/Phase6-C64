#include "combat.h"
#include "rng.h"
#include "tables.h"

const PlayerWeapon player_weapons[WEAPON_COUNT] = {
	{2, 1}, // Kampfmesser
	{3, 1}, // Machete
	{3, 1}, // Feuerwehraxt
	{3, 1}, // Streitkolben
	{1, 1}, // Brechstange
};

//                                              LP Sch Ski Akt SP Wu Status           Wert Stress Fähigkeit
const EnemyTemplate enemy_templates[ENEMY_TYPE_COUNT] = {
	/* Verseuchter Leichnam */ { 8, 1, 3, 1, 1, 1, STATUS_NONE,    0, 1, 2, ABILITY_INFECT},
	/* Kultisten-Zelot      */ { 8, 2, 4, 1, 1, 1, STATUS_NONE,    0, 1, 3, ABILITY_CHANNEL},
	/* Gespenst             */ {10, 0, 4, 1, 2, 1, STATUS_NONE,    0, 2, 4, ABILITY_PASSIVE_DODGE},
	/* Ätzende Ausgeburt    */ {10, 0, 4, 1, 2, 1, STATUS_NONE,    0, 1, 3, ABILITY_CORRODE},
	/* Phasen-Kriecher      */ { 6, 2, 5, 1, 1, 1, STATUS_BLUTEND, 2, 1, 3, ABILITY_ARMOR_PIERCING},
	/* Vampir-Adel          */ {12, 1, 4, 2, 1, 1, STATUS_BLUTEND, 1, 2, 3, ABILITY_LIFESTEAL},
};

void player_init(Player * p)
{
	p->x = 0;
	p->y = 0;
	p->hp = 10;
	p->max_hp = 10;
	p->schutz = 3;
	p->aktionen = 3;
	p->max_aktionen = 3;
	p->nahkampf_skill = 5;
	p->schnelligkeit = 4;
	p->geschick = 4;
	p->wahrnehmung = 4;
	p->logik = 3;
	p->willenskraft = 4;
	p->stress = 0;
	p->max_stress = 10;
	p->waffe = WEAPON_KAMPFMESSER;
	p->eigenart = EIGENART_NONE;
	p->von_grauen_erfasst = false;
	p->bonus_wunden = 0;
	p->blutend = 0;
	p->geschockt = 0;
	p->korrodiert = 0;
	p->consumable = ITEM_NONE;
	p->boost_hp = 0;
	p->is_braced = false;
	p->has_reacted = false;
	p->hp_at_combat_start = 0;
	p->god_mode = false;
}

// ---------------------------------------------------------------------------
// Abgeleitete Werte
// ---------------------------------------------------------------------------

u8 get_ausweichen_wert(const Player * p)
{
	return (p->schnelligkeit + p->geschick + 1) >> 1;
}

i8 get_effective_protection(const Player * p)
{
	i8 base = p->schutz - (p->korrodiert > 0 ? 1 : 0);
	return p->is_braced ? base * 2 : base;
}

static i8 base_dice(const Player * p)
{
	return p->nahkampf_skill + player_weapons[p->waffe].schadenspotential - p->geschockt;
}

i8 get_attack_dice(const Player * p, u8 aim_bonus)
{
	return base_dice(p) + aim_bonus;
}

i8 get_mighty_attack_dice(const Player * p)
{
	return base_dice(p) + MIGHTY_BONUS_DICE;
}

i8 get_disarm_dice(const Player * p, u8 aim_bonus)
{
	return base_dice(p) - DISARM_DICE_MALUS + aim_bonus;
}

i8 get_counter_attack_dice(const Player * p)
{
	// ceil(nahkampfSkill / 2) – der Skill kann durch Paranoia sinken, bleibt aber positiv
	return ((p->nahkampf_skill + 1) >> 1) + player_weapons[p->waffe].schadenspotential;
}

u8 get_player_wunden(const Player * p)
{
	return player_weapons[p->waffe].wunden + p->bonus_wunden;
}

u8 get_dodge_target(u8 normal_hits, u8 critical_hits)
{
	return DODGE_BASE_TARGET + normal_hits + critical_hits;
}

bool is_disarm_successful(u8 normal_hits, u8 critical_hits, u8 enemy_schutz)
{
	return normal_hits + critical_hits > enemy_schutz;
}

u8 calculate_damage(u8 normal_hits, u8 critical_hits, u8 wunden, i8 protection)
{
	u8 total = critical_hits * wunden;
	i8 through = (i8)normal_hits - protection;
	if (through > 0)
		total += (u8)through * wunden;
	return total;
}

void apply_damage_to_hp(Player * p, u8 damage)
{
	if (p->boost_hp > 0)
	{
		u8 to_boost = damage < p->boost_hp ? damage : p->boost_hp;
		p->boost_hp -= to_boost;
		damage -= to_boost;
	}
	p->hp = damage >= p->hp ? 0 : p->hp - damage;
}

// ---------------------------------------------------------------------------
// Gegner
// ---------------------------------------------------------------------------

void create_combat_enemy(Enemy * e, u8 type, bool is_elite, const Player * p)
{
	const EnemyTemplate * t = &enemy_templates[type];
	e->type = type;
	e->is_elite = is_elite;
	e->hp = t->hp;
	e->schutz = t->schutz;
	e->skill = t->skill;
	e->aktionen = t->aktionen;
	e->schadenspotential = t->schadenspotential;
	e->wunden = t->wunden;
	e->status_type = t->status_type;
	e->status_value = t->status_value;
	e->stress_success = t->stress_success;
	e->stress_fail = t->stress_fail;
	e->ability = t->ability;
	if (is_elite)
	{
		e->hp = (e->hp * 3 + 1) >> 1; // ceil(hp * 1,5)
		e->skill++;
		e->wunden++;
		e->stress_success++;
		e->stress_fail++;
	}
	else if (type == ENEMY_VAMPIR)
	{
		// Nur der gewöhnliche Vampir-Adel passt sich an (im Original: Namensvergleich,
		// und die Elite-Variante heißt „Elite Vampir-Adel“).
		e->hp = p->max_hp;
	}
	e->max_hp = e->hp;
	e->is_disarmed = false;
	e->is_stunned = false;
	e->is_channeling = false;
}

EnemyAttack get_enemy_attack(const Enemy * e)
{
	EnemyAttack a;
	if (e->is_disarmed)
	{
		a.dice = e->skill;
		a.wunden = DISARMED_ENEMY_WUNDEN;
	}
	else
	{
		a.dice = e->skill + e->schadenspotential;
		a.wunden = e->wunden;
	}
	return a;
}

EnemyAttack get_channel_attack(const Enemy * e)
{
	EnemyAttack a;
	a.dice = CHANNEL_DEFAULT_DICE;
	a.wunden = e->wunden + 1;
	return a;
}

bool roll_channel_start(const Enemy * e)
{
	return e->ability == ABILITY_CHANNEL && !e->is_channeling && rng_chance(CHANCE_CHANNEL_START);
}

bool roll_passive_dodge(const Enemy * e)
{
	return e->ability == ABILITY_PASSIVE_DODGE && rng_chance(CHANCE_PASSIVE_DODGE);
}

bool roll_on_hit(const Enemy * e)
{
	if (e->ability == ABILITY_INFECT)
		return rng_chance(CHANCE_INFECT);
	if (e->ability == ABILITY_CORRODE)
		return rng_chance(CHANCE_CORRODE);
	return false;
}

// ---------------------------------------------------------------------------
// Stress & Eigenarten
// ---------------------------------------------------------------------------

CheckRoll roll_stress_test(const Player * p)
{
	return roll_check(p->logik + p->willenskraft, STRESS_TEST_TARGET);
}

static void apply_eigenart(Player * p, u8 eigenart)
{
	p->eigenart = eigenart;
	if (eigenart == EIGENART_PARANOIA)
	{
		p->schnelligkeit += 2;
		p->geschick += 2;
		p->nahkampf_skill -= 1;
	}
	else if (eigenart == EIGENART_JAEHZORN)
	{
		p->bonus_wunden = 1;
		p->schutz -= 1;
	}
	else
	{
		p->max_aktionen += 1;
		p->max_hp -= 2;
		if (p->hp > p->max_hp)
			p->hp = p->max_hp;
	}
}

u8 apply_stress(Player * p, u8 amount)
{
	if (p->von_grauen_erfasst)
		return EIGENART_NONE;
	u8 stress = p->stress + amount;
	if (stress > p->max_stress)
		stress = p->max_stress;
	p->stress = stress;
	if (stress >= p->max_stress)
	{
		u8 eigenart = rng_int(EIGENART_COUNT);
		p->von_grauen_erfasst = true;
		apply_eigenart(p, eigenart);
		return eigenart;
	}
	return EIGENART_NONE;
}

// ---------------------------------------------------------------------------
// Statuseffekte
// ---------------------------------------------------------------------------

u8 tick_status_at_turn_start(Player * p)
{
	u8 flags = 0;
	if (p->blutend > 0)
	{
		flags |= TICK_BLED;
		if (p->boost_hp > 0)
			p->boost_hp--;
		else if (p->hp > 0)
			p->hp--;
		p->blutend--;
	}
	if (p->geschockt > 0)
	{
		flags |= TICK_SHOCKED;
		p->geschockt--;
	}
	if (p->korrodiert > 0)
	{
		flags |= TICK_CORRODED;
		p->korrodiert--;
	}
	return flags;
}

u8 get_actions_at_turn_start(const Player * p)
{
	return p->max_aktionen - (p->has_reacted ? 1 : 0);
}

// ---------------------------------------------------------------------------
// Beute & Kampfende
// ---------------------------------------------------------------------------

u8 roll_elite_loot(const Enemy * e, const Player * p)
{
	if (!e->is_elite || p->consumable != ITEM_NONE)
		return ITEM_NONE;
	if (rng_chance(CHANCE_ELITE_LOOT))
		return rng_int(ITEM_COUNT);
	return ITEM_NONE;
}

u8 roll_weapon_loot(const Player * p)
{
	if (rng_chance(CHANCE_WEAPON_LOOT))
	{
		u8 weapon;
		do
		{
			weapon = WEAPON_LOOT_FIRST + rng_int(WEAPON_LOOT_COUNT);
		} while (weapon == p->waffe);
		return weapon;
	}
	return WEAPON_NONE;
}

u8 apply_victory_recovery(Player * p)
{
	u8 healed = (p->max_hp - p->hp + 1) >> 1;
	p->hp += healed;
	if (p->hp > p->max_hp)
		p->hp = p->max_hp;
	p->boost_hp = 0;
	p->blutend = 0;
	p->geschockt = 0;
	p->korrodiert = 0;
	p->is_braced = false;
	return healed;
}

// ---------------------------------------------------------------------------
// Fallen
// ---------------------------------------------------------------------------

TrapResult resolve_trap(const Player * p)
{
	TrapResult t;
	CheckRoll c = roll_check(get_ausweichen_wert(p), TRAP_DODGE_TARGET);
	t.success = c.success;
	t.max_roll = c.max_roll;
	t.damage = c.success ? 0 : (p->max_hp + 3) >> 2; // ceil(maxHp / 4)
	return t;
}
