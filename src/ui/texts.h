// ERZEUGT von tools/gen-texts.mjs – nicht von Hand ändern.
// Texte als Bildschirmcodes. TXT_END beendet einen Text, TXT_NEWLINE ist ein Zeilenumbruch.
#ifndef TEXTS_H
#define TEXTS_H

#include "../core/types.h"

#define TXT_END 0xff
#define TXT_NEWLINE 0xfe
// Platzhalter in Kampfmeldungen (txt_message)
#define TXT_ENEMY 0xf0
#define TXT_ARG_A 0xf1
#define TXT_ARG_B 0xf2
#define TXT_ITEM 0xf3
#define TXT_WEAPON 0xf4
#define TXT_STATUS 0xf5
#define TXT_EIGENART 0xf6
#define TXT_RESULT 0xf7
#define TXT_INTRO 0xf8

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
extern const u8 txt_elite[];
extern const u8 txt_fight_title[];
extern const u8 txt_fight_monsters_left[];
extern const u8 txt_fight_your_turn[];
extern const u8 txt_fight_enemy_turn[];
extern const u8 txt_fight_react[];
extern const u8 txt_player_name[];
extern const u8 txt_stat_hp[];
extern const u8 txt_stat_stress[];
extern const u8 txt_stat_armor[];
extern const u8 txt_stat_dodge[];
extern const u8 txt_stat_actions[];
extern const u8 txt_stat_skill[];
extern const u8 txt_state_bleed[];
extern const u8 txt_state_shock[];
extern const u8 txt_state_corrode[];
extern const u8 txt_state_braced[];
extern const u8 txt_state_disarmed[];
extern const u8 txt_state_stunned[];
extern const u8 txt_state_channel[];
extern const u8 txt_dice[];
extern const u8 txt_act_end[];
extern const u8 txt_act_end_key[];
extern const u8 txt_act_dodge[];
extern const u8 txt_act_take[];
extern const u8 txt_act_no_dodge[];
extern const u8 txt_hint_armor[];
extern const u8 txt_hint_aim[];
extern const u8 txt_hint_dice_vs[];
extern const u8 txt_hint_hp[];
extern const u8 txt_hint_armor_holds[];
extern const u8 txt_check_ok[];
extern const u8 txt_check_fail[];
extern const u8 txt_keys_hint[];
extern const u8 txt_close[];
extern const u8 txt_help_title[];
extern const u8 txt_help_text[];
extern const u8 txt_stats_title[];
extern const u8 txt_lbl_name[];
extern const u8 txt_lbl_level[];
extern const u8 txt_lbl_incarnation[];
extern const u8 txt_lbl_hp[];
extern const u8 txt_lbl_boost[];
extern const u8 txt_lbl_stress[];
extern const u8 txt_lbl_actions[];
extern const u8 txt_lbl_armor[];
extern const u8 txt_lbl_corroded[];
extern const u8 txt_lbl_skill[];
extern const u8 txt_lbl_dodge[];
extern const u8 txt_lbl_speed[];
extern const u8 txt_lbl_dex[];
extern const u8 txt_lbl_logic[];
extern const u8 txt_lbl_will[];
extern const u8 txt_lbl_weapon[];
extern const u8 txt_lbl_sp[];
extern const u8 txt_lbl_wounds[];
extern const u8 txt_lbl_item[];
extern const u8 txt_lbl_eigenart[];
extern const u8 txt_lbl_stable[];
extern const u8 txt_lbl_kills[];
extern const u8 txt_ach_title[];
extern const u8 txt_ach_hint[];
extern const u8 txt_save_failed[];
extern const u8 * const txt_message[56];
extern const u8 * const txt_enemy_intro[6];
extern const u8 * const txt_enemy_weapon[6];
extern const u8 * const txt_status[4];
extern const u8 * const txt_action[6];
extern const u8 * const txt_enemy[6];
extern const u8 * const txt_weapon[5];
extern const u8 * const txt_item[2];
extern const u8 * const txt_eigenart[3];
extern const u8 * const txt_achievement_name[15];
extern const u8 * const txt_achievement_desc[15];
extern const u8 * const txt_eigenart_desc[3];
extern const u8 * const txt_ambient[9];
extern const u8 * const txt_journal_head[11];
extern const u8 * const txt_journal_text[11];

#pragma compile("texts.c")

#endif
