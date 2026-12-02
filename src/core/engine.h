// Kampfablauf als Zustandsmaschine – entspricht src/rules/combatEngine.ts des Browserspiels.
//
// Jeder Schritt verändert den Kampfzustand `combat`, füllt die Ereignisliste (was die Anzeige
// abspielen soll) und sagt in `combat_next`, welcher Schritt automatisch folgt. Ist
// combat_next == NEXT_NONE, wartet der Kampf auf eine Eingabe.
//
// Ablauf:  intro → Stresstest → Spielerzug ⇄ Gegnerzug (→ Reaktion) → Sieg/Niederlage
#ifndef ENGINE_H
#define ENGINE_H

#include "types.h"
#include "combat.h"
#include "messages.h"

enum { PHASE_INTRO, PHASE_PLAYER, PHASE_ENEMY, PHASE_REACTION, PHASE_WON, PHASE_LOST };
enum { SOURCE_ACTIONS, SOURCE_CHANNEL };

typedef struct {
	Player player;
	Enemy enemy;
	u8 phase;
	u8 aim_bonus;
	// Gegnerischer Angriff, auf den der Spieler gerade reagieren muss
	bool has_pending;
	u8 pending_normal;
	u8 pending_critical;
	u8 pending_wunden;
	u8 enemy_turn_source;
	u8 enemy_action_index;
} CombatState;

extern CombatState combat;

// --- Folgeschritt ------------------------------------------------------------------------
enum {
	NEXT_NONE,
	NEXT_INTRO,
	NEXT_ENEMY_TURN,          // Gegnerzug ankündigen, 1500 ms später combat_begin_enemy_turn()
	NEXT_CONTINUE_ENEMY_TURN,
	NEXT_START_PLAYER_TURN,
	NEXT_END_WIN,
	NEXT_END_LOSE
};
#define ENEMY_TURN_ANNOUNCE_DELAY 1500
extern u8 combat_next;
extern u16 combat_delay;  // Pause vor dem Folgeschritt in Millisekunden

// --- Ereignisse --------------------------------------------------------------------------
enum {
	EV_LOG,          // a = MSG_*, b/c = Zahlen (bei MSG_USE_ITEM/MSG_LOOT_ITEM: b = ITEM_*), d = LOG_*
	EV_SOUND,        // a = SND_*
	EV_DICE,         // a = Anfang in dice_rolls, b = Anzahl
	EV_ANIM,         // a = WHO_*, b = ANIM_*
	EV_POPUP,        // a = WHO_*, b = Schaden
	EV_SHAKE,
	EV_ACHIEVEMENT,  // a = ACH_*
	EV_TURN,         // a = WHO_*
	// Erkundung (run.h):
	EV_AMBIENT_TEXT, // a = AMBIENT_*
	EV_DEFEATED_TYPE,// a = ENEMY_* – besiegten Gegnertyp dauerhaft merken („Kammerjäger“)
	EV_DEATH         // a/b = Kills (Low-/High-Byte) – Tod dauerhaft speichern
};
enum { LOG_PLAYER, LOG_ENEMY, LOG_SYSTEM, LOG_SUCCESS, LOG_DANGER, LOG_LOOT };
enum {
	SND_DICE, SND_MISS, SND_CRITICAL_HIT, SND_HIT_PLAYER, SND_HIT_ENEMY, SND_STATUS_INFLICT,
	SND_STATUS_BLEED, SND_STATUS_SHOCK, SND_USE_ADRENALINE, SND_USE_STUN_GRENADE, SND_LOOT,
	SND_SCRAPE, SND_WHISPER, SND_TRAP, SND_LAUGH
};
enum { WHO_PLAYER, WHO_ENEMY };
enum { ANIM_ATTACK, ANIM_HIT };
enum {
	ACH_LEVEL_2, ACH_LEVEL_5, ACH_LEVEL_10, ACH_REBORN, ACH_MARKED_BY_HORROR, ACH_UNSCATHED, ACH_ELITE_HUNTER,
	ACH_OVERKILL, ACH_RITUAL_BREAKER, ACH_EXORCIST, ACH_EXTERMINATOR, ACH_ARCHIVIST, ACH_LUCKY_ESCAPE,
	ACH_DOOMED, ACH_WALL_HUGGER, ACH_COUNT
};

typedef struct {
	u8 type;
	u8 a, b, c, d;
} Event;

#define MAX_EVENTS 40
extern Event events[MAX_EVENTS];
extern u8 event_count;

// --- Schritte ----------------------------------------------------------------------------
enum { ACT_ATTACK, ACT_MIGHTY, ACT_DISARM, ACT_AIM, ACT_BRACE, ACT_ITEM, ACT_END_TURN };

// Kampfbeginn: Jeder Kampf startet mit vollen Aktionen.
void combat_create(const Player * player, u8 enemy_type, bool is_elite);
// Stresstest bei Begegnungsbeginn: Logik + Willenskraft gegen 5.
void combat_resolve_intro(void);
// Welche Aktionen gerade möglich sind.
bool combat_can_perform(u8 action);
void combat_player_action(u8 action);
void combat_end_turn(void);
void combat_begin_enemy_turn(void);
void combat_continue_enemy_turn(void);
// Reaktion auf einen Angriff: ausweichen (mit Gegenangriff bei Erfolg) oder einstecken.
void combat_resolve_reaction(bool dodge);
void combat_start_player_turn(void);

#pragma compile("engine.c")

#endif
