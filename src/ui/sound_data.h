// ERZEUGT von tools/gen-sound.mjs – nicht von Hand ändern.
// Musik und Effekte des Browserspiels als SID-Registerwerte (PAL). Zeiten in 1/60 s.
#ifndef SOUND_DATA_H
#define SOUND_DATA_H

#include "../core/types.h"

#define MUSIC_STEPS 64
// Melodie (Rechteck), 0 = Pause
static const u16 music_lead[MUSIC_STEPS] = {
	0x24da, 0x1a13, 0x1d45, 0x20dc, 0x24da, 0x1a13, 0x1d45, 0x20dc,
	0x24da, 0x20dc, 0x1d45, 0x1a13, 0x1d45, 0x20dc, 0x1d45, 0x1a13,
	0x24da, 0x1a13, 0x1d45, 0x20dc, 0x24da, 0x1a13, 0x1d45, 0x20dc,
	0x24da, 0x20dc, 0x1d45, 0x1a13, 0x189d, 0x15f3, 0x14b0, 0x15f3,
	0x24da, 0x1a13, 0x1d45, 0x20dc, 0x24da, 0x1a13, 0x1d45, 0x20dc,
	0x24da, 0x20dc, 0x1d45, 0x1a13, 0x1d45, 0x20dc, 0x1d45, 0x1a13,
	0x24da, 0x1a13, 0x1d45, 0x20dc, 0x24da, 0x0000, 0x20dc, 0x0000,
	0x1d45, 0x0000, 0x20dc, 0x0000, 0x24da, 0x0000, 0x0000, 0x0000,
};
// Bass (Sägezahn)
static const u16 music_bass[MUSIC_STEPS] = {
	0x0497, 0x0497, 0x0497, 0x0497, 0x0342, 0x0342, 0x03a9, 0x03a9,
	0x0497, 0x0497, 0x0497, 0x0497, 0x0342, 0x0342, 0x02ba, 0x02ba,
	0x0497, 0x0497, 0x0497, 0x0497, 0x0342, 0x0342, 0x03a9, 0x03a9,
	0x0497, 0x0497, 0x0497, 0x0497, 0x03cb, 0x03cb, 0x03ba, 0x03ba,
	0x0497, 0x0497, 0x0497, 0x0497, 0x0342, 0x0342, 0x03a9, 0x03a9,
	0x0497, 0x0497, 0x0497, 0x0497, 0x0342, 0x0342, 0x02ba, 0x02ba,
	0x0497, 0x0497, 0x0497, 0x0497, 0x0342, 0x0342, 0x03a9, 0x03a9,
	0x0497, 0x0497, 0x0497, 0x0497, 0x03cb, 0x03cb, 0x03ba, 0x03ba,
};
// Schlagzeug (Rauschen): 0 = Pause, sonst Ausklingzeit (Decay)
static const u8 music_perc[MUSIC_STEPS] = {
	3, 0, 1, 0, 3, 0, 1, 0, 3, 0, 1, 0, 3, 1, 2, 1,
	3, 0, 1, 0, 3, 0, 1, 0, 3, 0, 1, 0, 3, 1, 3, 2,
	3, 0, 1, 0, 3, 0, 1, 0, 3, 0, 1, 0, 3, 1, 2, 1,
	3, 0, 1, 0, 3, 0, 1, 0, 3, 0, 1, 0, 3, 1, 3, 2,
};
// Notenlänge je Ebene in 1/256 Takten: (125 - Ebene * 5) ms, mindestens 2 Takte
#define MAX_TEMPO_LEVEL 24
static const u16 music_tempo[MAX_TEMPO_LEVEL + 1] = {
	1920, 1843, 1766, 1690, 1613, 1536, 1459, 1382,
	1306, 1229, 1152, 1075, 998, 922, 845, 768,
	691, 614, 538, 512, 512, 512, 512, 512,
	512,
};

// Die Tabellen sind nach Feldern getrennt: Der Abspieler läuft im Interrupt und soll ohne
// Multiplikation auf die Einträge zugreifen können.

// Töne der Effekte: Starttonhöhe, Änderung je Takt, Dauer
#define SFX_TONES 22
static const u16 tone_from[SFX_TONES] = { 0x1d45, 0x15f3, 0x06a7, 0x0ea2, 0x0d4e, 0x09fa, 0x0950, 0x2142, 0x13f5, 0x0bf9, 0x1d45, 0x3a89, 0x4284, 0x22ca, 0x2bd6, 0x3415, 0x4594, 0x0d4e, 0x0552, 0x0751, 0x06a7, 0x05fd };
static const i16 tone_step[SFX_TONES] = { -643, -783, -28, -227, -142, -85, -85, -567, -142, -43, 1249, -312, -284, 0, 0, 0, 0, -568, -14, -28, -28, -19 };
static const u8 tone_ticks[SFX_TONES] = { 9, 5, 12, 3, 6, 6, 6, 6, 12, 12, 6, 12, 48, 6, 6, 6, 12, 3, 24, 12, 12, 18 };

// Effekte, Index wie SND_* in src/core/engine.h:
// 0 dice, 1 miss, 2 critical_hit, 3 hit_player, 4 hit_enemy, 5 status_inflict, 6 status_bleed, 7 status_shock, 8 use_adrenaline, 9 use_stun_grenade, 10 loot, 11 scrape, 12 whisper, 13 trap, 14 laugh
#define SFX_COUNT 15
static const u8 sfx_tone_first[SFX_COUNT] = { 0, 1, 1, 3, 5, 7, 9, 10, 10, 12, 13, 17, 17, 17, 19 };
static const u8 sfx_tone_count[SFX_COUNT] = { 1, 0, 2, 2, 2, 2, 1, 0, 2, 1, 4, 0, 0, 2, 3 };
static const u8 sfx_wave[SFX_COUNT] = { 0x40, 0x40, 0x40, 0x40, 0x40, 0x20, 0x40, 0x40, 0x20, 0x10, 0x40, 0x40, 0x40, 0x40, 0x40 };       // SID-Wellenform der Töne
static const u8 sfx_level[SFX_COUNT] = { 6, 6, 15, 9, 12, 5, 3, 6, 5, 3, 4, 6, 6, 6, 6 };      // Haltepegel der Töne
static const u8 sfx_gap[SFX_COUNT] = { 3, 0, 3, 3, 3, 3, 3, 0, 3, 0, 3, 0, 0, 0, 3 };        // Pause zwischen den Tönen
static const u16 sfx_noise_freq[SFX_COUNT] = { 0x0000, 0xddc0, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x2ee0, 0x0000, 0xffff, 0x0000, 0x4650, 0x1c20, 0x1770, 0x0000 };  // 0 = kein Rauschen
static const u8 sfx_noise_ticks[SFX_COUNT] = { 0, 9, 0, 0, 0, 0, 0, 18, 0, 48, 0, 12, 90, 24, 0 };
static const u8 sfx_noise_level[SFX_COUNT] = { 0, 7, 0, 0, 0, 0, 0, 7, 0, 11, 0, 6, 2, 14, 0 };
static const u8 sfx_noise_release[SFX_COUNT] = { 0, 5, 0, 0, 0, 0, 0, 7, 0, 9, 0, 5, 10, 9, 0 };
static const u8 sfx_noise_attack[SFX_COUNT] = { 0, 8, 0, 0, 0, 0, 0, 8, 0, 8, 0, 8, 10, 0, 0 };   // langsam = leise

#endif
