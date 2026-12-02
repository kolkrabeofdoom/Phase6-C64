// Kampf- und Charakterregeln – entspricht src/rules/combat.ts und den Werten aus
// src/data/gameData.ts des Browserspiels. Die Reihenfolge der Zufallswürfe ist Teil
// des Regelwerks und darf nicht verändert werden.
#ifndef COMBAT_H
#define COMBAT_H

#include "types.h"
#include "dice.h"

#define AIM_BONUS_DICE 2
#define MIGHTY_BONUS_DICE 3
#define DISARM_DICE_MALUS 2
#define DODGE_BASE_TARGET 5
#define STRESS_TEST_TARGET 5
#define CHANNEL_DEFAULT_DICE 6
#define DISARMED_ENEMY_WUNDEN 1
#define ADRENALINE_BOOST_HP 5
#define TRAP_DODGE_TARGET 10

// --- Waffen des Spielers -----------------------------------------------------------------
enum {
	WEAPON_KAMPFMESSER,
	WEAPON_MACHETE,
	WEAPON_FEUERWEHRAXT,
	WEAPON_STREITKOLBEN,
	WEAPON_BRECHSTANGE,
	WEAPON_COUNT
};
#define WEAPON_LOOT_FIRST WEAPON_MACHETE
#define WEAPON_LOOT_COUNT 4

typedef struct {
	u8 schadenspotential;
	u8 wunden;
} PlayerWeapon;
extern const PlayerWeapon player_weapons[WEAPON_COUNT];

// --- Statuseffekte, Eigenarten, Gegenstände -----------------------------------------------
enum { STATUS_NONE, STATUS_BLUTEND, STATUS_GESCHOCKT, STATUS_KORRODIERT };
enum { EIGENART_PARANOIA, EIGENART_JAEHZORN, EIGENART_RASTLOSIGKEIT, EIGENART_COUNT, EIGENART_NONE = 255 };
enum { ITEM_ADRENALINE, ITEM_STUN_GRENADE, ITEM_COUNT, ITEM_NONE = 255 };

// --- Gegner ------------------------------------------------------------------------------
enum { ENEMY_LEICHE, ENEMY_KULTIST, ENEMY_GESPENST, ENEMY_AUSGEBURT, ENEMY_KRIECHER, ENEMY_VAMPIR, ENEMY_TYPE_COUNT };
enum {
	ABILITY_NONE,
	ABILITY_INFECT,         // on_hit: 33 % → geschockt 1
	ABILITY_CORRODE,        // on_hit: 50 % → korrodiert 3 Runden
	ABILITY_CHANNEL,        // Ritual, danach Angriff mit 6 Würfeln
	ABILITY_PASSIVE_DODGE,  // 25 % weicht aus
	ABILITY_ARMOR_PIERCING,
	ABILITY_LIFESTEAL       // heilt 1 LP je Treffer
};

typedef struct {
	u8 hp;
	u8 schutz;
	u8 skill;
	u8 aktionen;
	u8 schadenspotential;
	u8 wunden;
	u8 status_type;   // Status, den die Waffe verursacht (STATUS_NONE = keiner)
	u8 status_value;
	u8 stress_success;
	u8 stress_fail;
	u8 ability;
} EnemyTemplate;
extern const EnemyTemplate enemy_templates[ENEMY_TYPE_COUNT];

typedef struct {
	u8 type;
	bool is_elite;
	u8 hp;
	u8 max_hp;
	u8 schutz;
	u8 skill;
	u8 aktionen;
	u8 schadenspotential;
	u8 wunden;
	u8 status_type;
	u8 status_value;
	u8 stress_success;
	u8 stress_fail;
	u8 ability;
	bool is_disarmed;
	bool is_stunned;
	bool is_channeling;
} Enemy;

// --- Spieler -----------------------------------------------------------------------------
typedef struct {
	u8 x, y;
	u8 hp;
	u8 max_hp;
	i8 schutz;
	u8 aktionen;
	u8 max_aktionen;
	i8 nahkampf_skill;
	u8 schnelligkeit;
	u8 geschick;
	u8 wahrnehmung;
	u8 logik;
	u8 willenskraft;
	u8 stress;
	u8 max_stress;
	u8 waffe;
	u8 eigenart;
	bool von_grauen_erfasst;
	u8 bonus_wunden;
	u8 blutend;
	u8 geschockt;
	u8 korrodiert;
	u8 consumable;
	u8 boost_hp;
	bool is_braced;
	bool has_reacted;
	u8 hp_at_combat_start;
	bool god_mode;
} Player;

void player_init(Player * p);

// --- Abgeleitete Werte -------------------------------------------------------------------
u8 get_ausweichen_wert(const Player * p);
i8 get_effective_protection(const Player * p);
i8 get_attack_dice(const Player * p, u8 aim_bonus);
i8 get_mighty_attack_dice(const Player * p);
i8 get_disarm_dice(const Player * p, u8 aim_bonus);
i8 get_counter_attack_dice(const Player * p);
u8 get_player_wunden(const Player * p);
u8 get_dodge_target(u8 normal_hits, u8 critical_hits);
bool is_disarm_successful(u8 normal_hits, u8 critical_hits, u8 enemy_schutz);

// Kritische Treffer ignorieren Schutz, normale werden um den Schutz reduziert.
u8 calculate_damage(u8 normal_hits, u8 critical_hits, u8 wunden, i8 protection);
// Schaden trifft zuerst Boost-LP, dann echte LP (min. 0).
void apply_damage_to_hp(Player * p, u8 damage);

// --- Gegner ------------------------------------------------------------------------------
// Kampfwerte zu Kampfbeginn. Elite: LP ×1,5 (aufgerundet), +1 Skill, +1 Wunde, Stress +1/+1.
// Vampir-Adel (nicht Elite): LP = max. LP des Spielers.
void create_combat_enemy(Enemy * e, u8 type, bool is_elite, const Player * p);

typedef struct {
	i8 dice;
	u8 wunden;
} EnemyAttack;
EnemyAttack get_enemy_attack(const Enemy * e);
EnemyAttack get_channel_attack(const Enemy * e);
bool roll_channel_start(const Enemy * e);
bool roll_passive_dodge(const Enemy * e);
bool roll_on_hit(const Enemy * e);

// --- Stress & Eigenarten -----------------------------------------------------------------
CheckRoll roll_stress_test(const Player * p);
// Stress hinzufügen. Erreicht er das Maximum: „von Grauen erfasst“ + zufällige Eigenart.
// Rückgabe: die neue Eigenart oder EIGENART_NONE.
u8 apply_stress(Player * p, u8 amount);

// --- Statuseffekte -----------------------------------------------------------------------
#define TICK_BLED 1
#define TICK_SHOCKED 2
#define TICK_CORRODED 4
// Zugbeginn: Blutung kostet 1 LP (zuerst Boost), Schock/Korrosion laufen ab. Rückgabe: TICK_*-Bits.
u8 tick_status_at_turn_start(Player * p);
u8 get_actions_at_turn_start(const Player * p);

// --- Beute & Kampfende -------------------------------------------------------------------
u8 roll_elite_loot(const Enemy * e, const Player * p);  // ITEM_* oder ITEM_NONE
u8 roll_weapon_loot(const Player * p);                  // WEAPON_* oder 255
#define WEAPON_NONE 255
// Nach einem Sieg: Hälfte der fehlenden LP (aufgerundet) zurück. Rückgabe: geheilte LP.
u8 apply_victory_recovery(Player * p);

// --- Fallen ------------------------------------------------------------------------------
typedef struct {
	bool success;
	u8 max_roll;
	u8 damage;
} TrapResult;
TrapResult resolve_trap(const Player * p);

#pragma compile("combat.c")

#endif
