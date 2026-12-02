// ERZEUGT von tools/gen-texts.mjs – nicht von Hand ändern.
// Texte als Bildschirmcodes. TXT_END beendet einen Text, TXT_NEWLINE ist ein Zeilenumbruch.
#ifndef TEXTS_H
#define TEXTS_H

#include "../core/types.h"

#define TXT_END 0xff
#define TXT_NEWLINE 0xfe

extern const u8 txt_title[];
extern const u8 txt_subtitle[];
extern const u8 txt_press_key[];
extern const u8 txt_continue[];
extern const u8 txt_hud_level[];
extern const u8 txt_hud_hp[];
extern const u8 txt_hud_stress[];
extern const u8 txt_hud_monsters[];
extern const u8 txt_hud_item[];
extern const u8 txt_hud_none[];
extern const u8 txt_hud_incarnation[];
extern const u8 txt_hud_god[];
extern const u8 txt_achievement[];
extern const u8 txt_shift_title[];
extern const u8 txt_shift_text[];
extern const u8 txt_trap_title[];
extern const u8 txt_trap_check[];
extern const u8 txt_trap_dodged[];
extern const u8 txt_trap_god[];
extern const u8 txt_trap_hit_a[];
extern const u8 txt_trap_hit_b[];
extern const u8 txt_journal_title[];
extern const u8 txt_victory_title[];
extern const u8 txt_victory_a[];
extern const u8 txt_victory_b[];
extern const u8 txt_cleared_title[];
extern const u8 txt_cleared_text[];
extern const u8 txt_level_done_a[];
extern const u8 txt_level_done_b[];
extern const u8 txt_level_done_text[];
extern const u8 txt_death_title[];
extern const u8 txt_death_text[];
extern const u8 txt_death_bonus_a[];
extern const u8 txt_death_bonus_b[];
extern const u8 txt_combat_title[];
extern const u8 txt_combat_stub[];
extern const u8 txt_elite[];
extern const u8 * const txt_enemy[6];
extern const u8 * const txt_weapon[5];
extern const u8 * const txt_item[2];
extern const u8 * const txt_eigenart[3];
extern const u8 * const txt_achievement_name[15];
extern const u8 * const txt_ambient[9];
extern const u8 * const txt_journal_head[11];
extern const u8 * const txt_journal_text[11];

#pragma compile("texts.c")

#endif
