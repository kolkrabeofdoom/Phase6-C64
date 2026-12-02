#include "engine.h"
#include "rng.h"

CombatState combat;
u8 combat_next;
u16 combat_delay;
Event events[MAX_EVENTS];
u8 event_count;

#define P (combat.player)
#define E (combat.enemy)

// ---------------------------------------------------------------------------
// Schritt-Kontext
// ---------------------------------------------------------------------------

static void begin_step(void)
{
	event_count = 0;
	combat_next = NEXT_NONE;
	combat_delay = 0;
	dice_reset();
}

static void emit(u8 type, u8 a, u8 b, u8 c, u8 d)
{
	if (event_count < MAX_EVENTS)
	{
		Event * e = &events[event_count++];
		e->type = type;
		e->a = a;
		e->b = b;
		e->c = c;
		e->d = d;
	}
}

static void log_n(u8 msg, u8 kind, u8 n1, u8 n2)
{
	emit(EV_LOG, msg, n1, n2, kind);
}

static void log_msg(u8 msg, u8 kind)
{
	emit(EV_LOG, msg, 0, 0, kind);
}

static void sound(u8 name)
{
	emit(EV_SOUND, name, 0, 0, 0);
}

static void anim(u8 who, u8 what)
{
	emit(EV_ANIM, who, what, 0, 0);
}

static void popup(u8 who, u8 damage)
{
	emit(EV_POPUP, who, damage, 0, 0);
}

static void achievement(u8 id)
{
	emit(EV_ACHIEVEMENT, id, 0, 0, 0);
}

static void set_next(u8 step, u16 delay)
{
	combat_next = step;
	combat_delay = delay;
}

static void emit_dice(void)
{
	emit(EV_DICE, dice_last_start, dice_roll_count - dice_last_start, 0, 0);
}

static AttackRoll roll(i8 num_dice)
{
	sound(SND_DICE);
	AttackRoll r = roll_attack(num_dice);
	emit_dice();
	return r;
}

static bool check(i8 num_dice, u8 target)
{
	sound(SND_DICE);
	CheckRoll r = roll_check(num_dice, target);
	emit_dice();
	log_n(MSG_CHECK, r.success ? LOG_SUCCESS : LOG_DANGER, target, r.max_roll);
	return r.success;
}

static bool is_over(void)
{
	return combat.phase == PHASE_WON || combat.phase == PHASE_LOST;
}

// ---------------------------------------------------------------------------
// Kampfende
// ---------------------------------------------------------------------------

static void win_combat(void)
{
	log_msg(MSG_ENEMY_DEFEATED, LOG_SUCCESS);
	if (P.hp + P.boost_hp >= (P.hp_at_combat_start ? P.hp_at_combat_start : P.max_hp))
		achievement(ACH_UNSCATHED);
	if (E.is_elite)
		achievement(ACH_ELITE_HUNTER);

	u8 item = roll_elite_loot(&E, &P);
	u8 weapon = roll_weapon_loot(&P);
	if (item != ITEM_NONE)
	{
		sound(SND_LOOT);
		P.consumable = item;
		log_n(MSG_LOOT_ITEM, LOG_LOOT, item, 0);
	}
	if (weapon != WEAPON_NONE)
	{
		sound(SND_LOOT);
		P.waffe = weapon;
		log_n(MSG_LOOT_WEAPON, LOG_LOOT, player_weapons[weapon].schadenspotential, player_weapons[weapon].wunden);
	}
	combat.phase = PHASE_WON;
	combat.has_pending = false;
	set_next(NEXT_END_WIN, 1500);
}

static void lose_combat(void)
{
	log_msg(MSG_MISSION_FAILED, LOG_DANGER);
	combat.phase = PHASE_LOST;
	combat.has_pending = false;
	set_next(NEXT_END_LOSE, 2000);
}

// Prüft nach einem Schritt, ob der Kampf entschieden ist.
static bool check_outcome(void)
{
	if (is_over())
		return true;
	if (P.hp == 0)
	{
		lose_combat();
		return true;
	}
	if (E.hp == 0)
	{
		win_combat();
		return true;
	}
	return false;
}

// ---------------------------------------------------------------------------
// Kampfbeginn
// ---------------------------------------------------------------------------

void combat_create(const Player * player, u8 enemy_type, bool is_elite)
{
	begin_step();
	P = *player;
	P.has_reacted = false;
	P.aktionen = P.max_aktionen;
	P.hp_at_combat_start = P.hp + P.boost_hp;
	create_combat_enemy(&E, enemy_type, is_elite, player);
	combat.phase = PHASE_INTRO;
	combat.aim_bonus = 0;
	combat.has_pending = false;
	combat.pending_normal = 0;
	combat.pending_critical = 0;
	combat.pending_wunden = 0;
	combat.enemy_turn_source = SOURCE_ACTIONS;
	combat.enemy_action_index = 0;

	log_msg(MSG_ENEMY_APPEARS, LOG_DANGER);
	log_msg(MSG_ENEMY_INTRO, LOG_DANGER);
	emit(EV_TURN, WHO_PLAYER, 0, 0, 0);
	set_next(NEXT_INTRO, 800);
}

void combat_resolve_intro(void)
{
	begin_step();
	if (combat.phase != PHASE_INTRO)
		return;
	combat.phase = PHASE_PLAYER;
	if (P.von_grauen_erfasst)
		return;

	log_msg(MSG_ABYSS, LOG_DANGER);
	u8 amount = check(P.logik + P.willenskraft, STRESS_TEST_TARGET) ? E.stress_success : E.stress_fail;
	log_n(MSG_STRESS_GAINED, LOG_DANGER, amount, 0);
	u8 eigenart = apply_stress(&P, amount);
	if (eigenart != EIGENART_NONE)
	{
		achievement(ACH_MARKED_BY_HORROR);
		log_msg(MSG_HORROR, LOG_DANGER);
		log_msg(MSG_NEW_EIGENART, LOG_DANGER);
	}
}

// ---------------------------------------------------------------------------
// Spielerzug
// ---------------------------------------------------------------------------

bool combat_can_perform(u8 action)
{
	if (combat.phase != PHASE_PLAYER)
		return false;
	u8 a = P.aktionen;
	switch (action)
	{
	case ACT_ATTACK:
	case ACT_DISARM:
		return a >= 1;
	case ACT_MIGHTY:
		return a >= 2 && combat.aim_bonus == 0;
	case ACT_AIM:
		return a >= 1 && combat.aim_bonus == 0;
	case ACT_BRACE:
		return a >= 1 && !P.is_braced;
	case ACT_ITEM:
		return a >= 1 && P.consumable != ITEM_NONE;
	default:
		return true;
	}
}

// Nach einer Aktion: Sieg prüfen, bei 0 Aktionen den Gegnerzug einleiten.
static void after_action(void)
{
	if (check_outcome())
		return;
	if (P.aktionen == 0)
	{
		combat.phase = PHASE_ENEMY;
		set_next(NEXT_ENEMY_TURN, 500);
	}
}

static void perform_player_attack(i8 dice, bool is_mighty)
{
	anim(WHO_PLAYER, ANIM_ATTACK);
	AttackRoll r = roll(dice);

	if (roll_passive_dodge(&E))
	{
		log_msg(MSG_ENEMY_DODGES, LOG_SYSTEM);
		sound(SND_MISS);
		after_action();
		return;
	}

	if (r.critical_hits > 0)
	{
		sound(SND_CRITICAL_HIT);
		emit(EV_SHAKE, 0, 0, 0, 0);
	}
	else if (r.normal_hits > 0)
		sound(SND_HIT_PLAYER);
	else
		sound(SND_MISS);
	log_n(MSG_DICE_RESULT, LOG_SYSTEM, r.normal_hits, r.critical_hits);

	u8 damage = calculate_damage(r.normal_hits, r.critical_hits, get_player_wunden(&P), E.schutz);
	if (damage > 0)
	{
		if (is_mighty && damage > E.hp)
			achievement(ACH_OVERKILL);
		anim(WHO_ENEMY, ANIM_HIT);
		popup(WHO_ENEMY, damage);
		u8 next_hp = damage >= E.hp ? 0 : E.hp - damage;
		// Der Wurf fällt für jede Treffer-Fähigkeit, wirkt hier aber nur beim Ätzen
		if (next_hp > 0 && roll_on_hit(&E) && E.ability == ABILITY_CORRODE)
		{
			log_msg(MSG_CORRODE_SPLASH, LOG_DANGER);
			if (P.korrodiert < 3)
				P.korrodiert = 3;
			sound(SND_STATUS_INFLICT);
		}
		E.hp = next_hp;
		log_n(MSG_HIT_ENEMY, LOG_SUCCESS, damage, 0);
	}
	else
		log_msg(MSG_ATTACK_BLOCKED, LOG_SYSTEM);
	after_action();
}

void combat_player_action(u8 action)
{
	begin_step();
	if (action >= ACT_END_TURN || !combat_can_perform(action))
		return;

	switch (action)
	{
	case ACT_ATTACK:
	{
		i8 dice = get_attack_dice(&P, combat.aim_bonus);
		P.aktionen -= 1;
		log_msg(combat.aim_bonus > 0 ? MSG_START_AIMED_ATTACK : MSG_START_ATTACK, LOG_PLAYER);
		combat.aim_bonus = 0;
		perform_player_attack(dice, false);
		break;
	}
	case ACT_MIGHTY:
	{
		i8 dice = get_mighty_attack_dice(&P);
		P.aktionen -= 2;
		log_msg(MSG_START_MIGHTY, LOG_PLAYER);
		perform_player_attack(dice, true);
		break;
	}
	case ACT_DISARM:
	{
		i8 dice = get_disarm_dice(&P, combat.aim_bonus);
		P.aktionen -= 1;
		log_msg(MSG_TRY_DISARM, LOG_PLAYER);
		combat.aim_bonus = 0;
		AttackRoll r = roll(dice);
		if (is_disarm_successful(r.normal_hits, r.critical_hits, E.schutz))
		{
			sound(SND_HIT_PLAYER);
			E.is_disarmed = true;
			log_msg(MSG_DISARM_OK, LOG_SUCCESS);
		}
		else
		{
			sound(SND_MISS);
			log_msg(MSG_DISARM_FAIL, LOG_SYSTEM);
		}
		after_action();
		break;
	}
	case ACT_AIM:
		// Zielen beendet den Zug nie automatisch – auch nicht mit der letzten Aktion.
		P.aktionen -= 1;
		combat.aim_bonus = AIM_BONUS_DICE;
		log_n(MSG_AIM, LOG_PLAYER, AIM_BONUS_DICE, 0);
		break;
	case ACT_BRACE:
		P.aktionen -= 1;
		P.is_braced = true;
		log_msg(MSG_BRACE, LOG_PLAYER);
		after_action();
		break;
	case ACT_ITEM:
	{
		u8 item = P.consumable;
		P.aktionen -= 1;
		log_n(MSG_USE_ITEM, LOG_PLAYER, item, 0);
		if (item == ITEM_ADRENALINE)
		{
			sound(SND_USE_ADRENALINE);
			P.boost_hp += ADRENALINE_BOOST_HP;
			P.consumable = ITEM_NONE;
			log_msg(MSG_ADRENALINE, LOG_SUCCESS);
		}
		else
		{
			sound(SND_USE_STUN_GRENADE);
			if (E.is_channeling)
			{
				log_msg(MSG_RITUAL_INTERRUPTED, LOG_SUCCESS);
				if (E.type == ENEMY_KULTIST)
					achievement(ACH_RITUAL_BREAKER);
			}
			E.is_stunned = true;
			E.is_channeling = false;
			P.consumable = ITEM_NONE;
			log_msg(MSG_STUN_FLASH, LOG_SUCCESS);
		}
		after_action();
		break;
	}
	}
}

void combat_end_turn(void)
{
	begin_step();
	if (combat.phase != PHASE_PLAYER)
		return;
	log_msg(MSG_END_TURN, LOG_SYSTEM);
	combat.phase = PHASE_ENEMY;
	set_next(NEXT_ENEMY_TURN, 0);
}

// ---------------------------------------------------------------------------
// Gegnerzug
// ---------------------------------------------------------------------------

static void prompt_reaction(u8 normal_hits, u8 critical_hits, u8 wunden)
{
	combat.phase = PHASE_REACTION;
	combat.has_pending = true;
	combat.pending_normal = normal_hits;
	combat.pending_critical = critical_hits;
	combat.pending_wunden = wunden;
	log_n(MSG_DANGER_REACT, LOG_DANGER, normal_hits + critical_hits, 0);
}

static u8 enemy_actions(void)
{
	return E.aktionen ? E.aktionen : 1;
}

// Eine Angriffsaktion des Gegners (Vampir-Adel hat zwei je Zug).
static void enemy_action(void)
{
	log_n(MSG_ENEMY_ACTION, LOG_ENEMY, combat.enemy_action_index + 1, enemy_actions());

	EnemyAttack attack = get_enemy_attack(&E);
	if (E.is_disarmed)
	{
		E.is_disarmed = false;
		log_msg(MSG_ENEMY_DISARMED_WEAK, LOG_ENEMY);
	}
	anim(WHO_ENEMY, ANIM_ATTACK);
	AttackRoll r = roll(attack.dice);
	log_n(MSG_ENEMY_ATTACKS, LOG_ENEMY, r.normal_hits, r.critical_hits);

	if (r.normal_hits + r.critical_hits > 0)
		prompt_reaction(r.normal_hits, r.critical_hits, attack.wunden);
	else
	{
		sound(SND_MISS);
		log_msg(MSG_ATTACK_MISSES, LOG_SYSTEM);
		set_next(NEXT_CONTINUE_ENEMY_TURN, 1000);
	}
}

void combat_begin_enemy_turn(void)
{
	begin_step();
	if (is_over() || E.hp == 0 || P.hp == 0)
		return;
	combat.phase = PHASE_ENEMY;

	if (E.is_stunned)
	{
		log_msg(MSG_ENEMY_IS_STUNNED, LOG_SYSTEM);
		E.is_stunned = false;
		set_next(NEXT_START_PLAYER_TURN, 1000);
		return;
	}

	if (E.is_channeling)
	{
		// Die kanalisierte Attacke verlangt immer eine Reaktion – auch bei 0 Treffern.
		log_msg(MSG_CHANNEL_RELEASE, LOG_DANGER);
		E.is_channeling = false;
		EnemyAttack channel = get_channel_attack(&E);
		AttackRoll r = roll(channel.dice);
		log_n(MSG_ENEMY_ATTACKS_MIGHTY, LOG_ENEMY, r.normal_hits, r.critical_hits);
		combat.enemy_turn_source = SOURCE_CHANNEL;
		prompt_reaction(r.normal_hits, r.critical_hits, channel.wunden);
		return;
	}

	if (roll_channel_start(&E))
	{
		log_msg(MSG_RITUAL_BEGINS, LOG_DANGER);
		E.is_channeling = true;
		set_next(NEXT_START_PLAYER_TURN, 1000);
		return;
	}

	combat.enemy_turn_source = SOURCE_ACTIONS;
	combat.enemy_action_index = 0;
	enemy_action();
}

void combat_continue_enemy_turn(void)
{
	begin_step();
	if (is_over())
		return;
	if (combat.enemy_turn_source == SOURCE_ACTIONS)
	{
		combat.enemy_action_index += 1;
		if (combat.enemy_action_index < enemy_actions() && P.hp > 0 && E.hp > 0)
		{
			enemy_action();
			return;
		}
	}
	if (P.hp > 0 && E.hp > 0)
		set_next(NEXT_START_PLAYER_TURN, 1000);
}

// ---------------------------------------------------------------------------
// Reaktion auf einen gegnerischen Angriff
// ---------------------------------------------------------------------------

static void take_hit(u8 normal_hits, u8 critical_hits, u8 wunden)
{
	if (critical_hits > 0)
	{
		sound(SND_CRITICAL_HIT);
		emit(EV_SHAKE, 0, 0, 0, 0);
	}
	else
		sound(SND_HIT_ENEMY);

	i8 protection = get_effective_protection(&P);
	if (E.ability == ABILITY_ARMOR_PIERCING)
	{
		log_msg(MSG_ARMOR_PIERCED, LOG_DANGER);
		protection = 0;
	}
	if (P.is_braced)
		log_msg(MSG_BRACED_ABSORBS, LOG_PLAYER);

	u8 damage = calculate_damage(normal_hits, critical_hits, wunden, protection);
	if (damage == 0)
	{
		log_msg(MSG_ARMOR_BLOCKS, LOG_SYSTEM);
		return;
	}
	if (P.god_mode)
	{
		// IDDQD: kein Schaden, keine Zusatzeffekte, kein Lebensraub
		log_n(MSG_IDDQD_HIT, LOG_SUCCESS, damage, 0);
		return;
	}

	anim(WHO_PLAYER, ANIM_HIT);
	popup(WHO_PLAYER, damage);
	apply_damage_to_hp(&P, damage);

	// Der Wurf fällt für jede Treffer-Fähigkeit, wirkt hier aber nur bei der Ansteckung
	if (P.hp > 0 && roll_on_hit(&E) && E.ability == ABILITY_INFECT)
	{
		log_msg(MSG_INFECT_TOUCH, LOG_DANGER);
		P.geschockt += 1;
		sound(SND_STATUS_INFLICT);
	}
	if (P.hp > 0 && E.status_type != STATUS_NONE)
	{
		sound(SND_STATUS_INFLICT);
		if (E.status_type == STATUS_BLUTEND)
			P.blutend += E.status_value;
		else if (E.status_type == STATUS_GESCHOCKT)
			P.geschockt += E.status_value;
		else
			P.korrodiert += E.status_value;
		log_msg(MSG_STATUS_NOW, LOG_DANGER);
	}
	log_n(MSG_DAMAGE_TAKEN, LOG_DANGER, damage, 0);

	if (E.ability == ABILITY_LIFESTEAL)
	{
		if (E.hp < E.max_hp)
			E.hp += 1;
		log_n(MSG_LIFESTEAL, LOG_ENEMY, 1, 0);
	}
}

void combat_resolve_reaction(bool dodge)
{
	begin_step();
	if (combat.phase != PHASE_REACTION || !combat.has_pending)
		return;
	combat.has_pending = false;
	combat.phase = PHASE_ENEMY;

	u16 delay = 1500;
	bool dodged = false;
	if (dodge && !P.is_braced)
	{
		log_msg(MSG_TRY_DODGE, LOG_PLAYER);
		P.has_reacted = true;
		if (check(get_ausweichen_wert(&P), get_dodge_target(combat.pending_normal, combat.pending_critical)))
		{
			dodged = true;
			delay = 2000;
			log_msg(MSG_DODGE_OK, LOG_SUCCESS);
			if (E.type == ENEMY_GESPENST)
				achievement(ACH_EXORCIST);

			log_msg(MSG_COUNTER, LOG_PLAYER);
			AttackRoll counter = roll(get_counter_attack_dice(&P));
			u8 damage = calculate_damage(counter.normal_hits, counter.critical_hits, get_player_wunden(&P), E.schutz);
			if (damage > 0)
			{
				sound(counter.critical_hits > 0 ? SND_CRITICAL_HIT : SND_HIT_PLAYER);
				anim(WHO_ENEMY, ANIM_HIT);
				popup(WHO_ENEMY, damage);
				E.hp = damage >= E.hp ? 0 : E.hp - damage;
				log_n(MSG_COUNTER_HIT, LOG_SUCCESS, damage, 0);
			}
			else
			{
				sound(SND_MISS);
				log_msg(MSG_COUNTER_BLOCKED, LOG_SYSTEM);
			}
		}
		else
			log_msg(MSG_DODGE_FAIL, LOG_DANGER);
	}
	if (!dodged)
		take_hit(combat.pending_normal, combat.pending_critical, combat.pending_wunden);

	if (!check_outcome())
		set_next(NEXT_CONTINUE_ENEMY_TURN, delay);
}

// ---------------------------------------------------------------------------
// Zugbeginn des Spielers
// ---------------------------------------------------------------------------

void combat_start_player_turn(void)
{
	begin_step();
	if (is_over())
		return;
	emit(EV_TURN, WHO_PLAYER, 0, 0, 0);
	combat.aim_bonus = 0;

	u8 hp = P.hp, boost_hp = P.boost_hp, geschockt = P.geschockt, korrodiert = P.korrodiert;
	u8 tick = tick_status_at_turn_start(&P);
	if ((tick & TICK_BLED) && P.god_mode)
	{
		// IDDQD: Die Blutung läuft ab, kostet aber nichts
		P.hp = hp;
		P.boost_hp = boost_hp;
		log_msg(MSG_IDDQD_BLEED, LOG_SUCCESS);
	}
	else if (tick & TICK_BLED)
	{
		sound(SND_STATUS_BLEED);
		log_n(MSG_BLEED_LOSS, LOG_DANGER, 1, 0);
		popup(WHO_PLAYER, 1);
		if (P.hp == 0)
		{
			// Verblutet: Zug beginnt nicht mehr, Schock/Korrosion bleiben unverändert
			P.geschockt = geschockt;
			P.korrodiert = korrodiert;
			check_outcome();
			return;
		}
	}
	if (tick & TICK_SHOCKED)
		sound(SND_STATUS_SHOCK);
	if (tick & TICK_CORRODED)
		log_msg(MSG_ARMOR_CORRODED, LOG_DANGER);

	u8 actions = get_actions_at_turn_start(&P);
	log_msg(MSG_YOUR_TURN, LOG_SYSTEM);
	combat.phase = PHASE_PLAYER;
	P.is_braced = false;
	P.aktionen = actions;
	P.has_reacted = false;
}
