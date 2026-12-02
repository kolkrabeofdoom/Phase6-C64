// ERZEUGT von tools/gen-tables.mjs – nicht von Hand ändern.
#ifndef TABLES_H
#define TABLES_H

#include "types.h"

// Sichtstrahlen (Radius 4): 361 Strahlen des Originals, zusammengefasst zu 66 Zellenwegen,
// die für jede Spielerposition gelten, plus wenigen, die von der Spalte des Spielers abhängen
// (Gleitkomma-Rundung im Original, siehe tools/gen-tables.mjs).
// Je Strahl: Zellen als (dx, dy) relativ zum Spieler; RAY_END beendet den Strahl, RAY_STOP die Liste.
#define RAY_END 127
#define RAY_STOP 126
static const i8 rays_common[] = {
	0,0, 1,0, 2,0, 3,0, 4,0, RAY_END,
	0,0, 1,0, 2,0, 3,0, 3,1, RAY_END,
	0,0, 1,0, 2,0, 3,1, RAY_END,
	0,0, 1,0, 2,0, 2,1, 3,1, RAY_END,
	0,0, 1,0, 2,1, 3,1, RAY_END,
	0,0, 1,0, 1,1, 2,1, 3,1, 3,2, RAY_END,
	0,0, 1,1, 2,1, 3,2, RAY_END,
	0,0, 1,1, 2,1, 2,2, 3,2, RAY_END,
	0,0, 1,1, 2,2, 3,2, RAY_END,
	0,0, 1,1, 2,2, 2,3, RAY_END,
	0,0, 1,1, 1,2, 2,2, 2,3, RAY_END,
	0,0, 1,1, 1,2, 2,3, RAY_END,
	0,0, 0,1, 1,1, 1,2, 1,3, 2,3, RAY_END,
	0,0, 0,1, 1,2, 1,3, RAY_END,
	0,0, 0,1, 0,2, 1,2, 1,3, RAY_END,
	0,0, 0,1, 0,2, 1,3, RAY_END,
	0,0, 0,1, 0,2, 0,3, 1,3, RAY_END,
	0,0, 0,1, 0,2, 0,3, 0,4, RAY_END,
	0,0, 0,1, 0,2, 0,3, -1,3, RAY_END,
	0,0, 0,1, 0,2, -1,3, RAY_END,
	0,0, 0,1, 0,2, -1,2, -1,3, RAY_END,
	0,0, 0,1, -1,2, -1,3, RAY_END,
	0,0, 0,1, -1,1, -1,2, -1,3, -2,3, RAY_END,
	0,0, -1,1, -1,2, -2,3, RAY_END,
	0,0, -1,1, -1,2, -2,2, -2,3, RAY_END,
	0,0, -1,1, -2,2, -2,3, RAY_END,
	0,0, -1,1, -2,2, -3,2, RAY_END,
	0,0, -1,1, -2,1, -2,2, -3,2, RAY_END,
	0,0, -1,1, -2,1, -3,2, RAY_END,
	0,0, -1,0, -1,1, -2,1, -3,1, -3,2, RAY_END,
	0,0, -1,0, -2,1, -3,1, RAY_END,
	0,0, -1,0, -2,0, -2,1, -3,1, RAY_END,
	0,0, -1,0, -2,0, -3,1, RAY_END,
	0,0, -1,0, -2,0, -3,0, -3,1, RAY_END,
	0,0, -1,0, -2,0, -3,0, -3,-1, RAY_END,
	0,0, -1,0, -2,0, -3,-1, RAY_END,
	0,0, -1,0, -2,0, -2,-1, -3,-1, RAY_END,
	0,0, -1,0, -2,-1, -3,-1, RAY_END,
	0,0, -1,0, -1,-1, -2,-1, -3,-1, -3,-2, RAY_END,
	0,0, -1,-1, -2,-1, -3,-2, RAY_END,
	0,0, -1,-1, -2,-1, -2,-2, -3,-2, RAY_END,
	0,0, -1,-1, -2,-2, -3,-2, RAY_END,
	0,0, -1,-1, -2,-2, -2,-3, RAY_END,
	0,0, -1,-1, -1,-2, -2,-2, -2,-3, RAY_END,
	0,0, -1,-1, -1,-2, -2,-3, RAY_END,
	0,0, 0,-1, -1,-1, -1,-2, -1,-3, -2,-3, RAY_END,
	0,0, 0,-1, -1,-2, -1,-3, RAY_END,
	0,0, 0,-1, 0,-2, -1,-2, -1,-3, RAY_END,
	0,0, 0,-1, 0,-2, -1,-3, RAY_END,
	0,0, 0,-1, 0,-2, 0,-3, -1,-3, RAY_END,
	0,0, 0,-1, 0,-2, 0,-3, 1,-3, RAY_END,
	0,0, 0,-1, 0,-2, 1,-3, RAY_END,
	0,0, 0,-1, 0,-2, 1,-2, 1,-3, RAY_END,
	0,0, 0,-1, 1,-2, 1,-3, RAY_END,
	0,0, 0,-1, 1,-1, 1,-2, 1,-3, 2,-3, RAY_END,
	0,0, 1,-1, 1,-2, 2,-3, RAY_END,
	0,0, 1,-1, 1,-2, 2,-2, 2,-3, RAY_END,
	0,0, 1,-1, 2,-2, 2,-3, RAY_END,
	0,0, 1,-1, 2,-2, 3,-2, RAY_END,
	0,0, 1,-1, 2,-1, 2,-2, 3,-2, RAY_END,
	0,0, 1,-1, 2,-1, 3,-2, RAY_END,
	0,0, 1,0, 1,-1, 2,-1, 3,-1, 3,-2, RAY_END,
	0,0, 1,0, 2,-1, 3,-1, RAY_END,
	0,0, 1,0, 2,0, 2,-1, 3,-1, RAY_END,
	0,0, 1,0, 2,0, 3,-1, RAY_END,
	0,0, 1,0, 2,0, 3,0, 3,-1, RAY_END,
	RAY_STOP
};
#define RAY_BANDS 3
// Bereich i gilt für Spielerspalten bis einschließlich ray_band_to[i]
static const u8 ray_band_to[RAY_BANDS] = { 7, 16, 30 };
static const i8 rays_band0[] = {
	RAY_STOP
};
static const i8 rays_band1[] = {
	0,0, 1,1, 1,2, 1,3, 2,3, RAY_END,
	RAY_STOP
};
static const i8 rays_band2[] = {
	0,0, 1,1, 1,2, 1,3, 2,3, RAY_END,
	0,0, 0,1, -1,1, -1,2, -2,3, RAY_END,
	RAY_STOP
};
static const i8 * const rays_band[RAY_BANDS] = { rays_band0, rays_band1, rays_band2 };

// Schwellen für "random() < p" als Vergleich mit dem rohen 32-Bit-Zufallswert
#define CHANCE_AMBIENT 0x0ccccccdUL  // 0.05
#define CHANCE_WANDER 0x40000000UL  // 0.25
#define CHANCE_CHANNEL_START 0x66666667UL  // 0.4
#define CHANCE_ELITE_LOOT 0xc0000000UL  // 0.75
#define CHANCE_WEAPON_LOOT 0x40000000UL  // 0.25
#define CHANCE_INFECT 0x547ae148UL  // 0.33
#define CHANCE_CORRODE 0x80000000UL  // 0.5
#define CHANCE_PASSIVE_DODGE 0x40000000UL  // 0.25

// Elite-Chance je Ebene (0.1 + Ebene * 0.05); ab Ebene 18 immer Elite
#define ELITE_ALWAYS_FROM_LEVEL 18
static const u32 elite_chance[ELITE_ALWAYS_FROM_LEVEL] = {
	0x1999999aUL, 0x26666667UL, 0x33333334UL, 0x40000000UL, 0x4ccccccdUL, 0x5999999aUL, 0x66666667UL, 0x73333334UL, 0x80000000UL, 0x8ccccccdUL, 0x9999999aUL, 0xa6666667UL, 0xb3333334UL, 0xc0000000UL, 0xcccccccdUL, 0xd999999aUL, 0xe6666667UL, 0xf3333334UL
};

// Monster je Ebene: 5 + floor(Ebene * 1.2), Index = Ebene (0..100)
#define MAX_LEVEL 100
static const u8 monster_count[MAX_LEVEL + 1] = {
	5, 6, 7, 8, 9, 11, 12, 13, 14, 15, 17, 18, 19, 20, 21, 23, 24, 25, 26, 27, 29, 30, 31, 32, 33, 35, 36, 37, 38, 39, 41, 42, 43, 44, 45, 47, 48, 49, 50, 51, 53, 54, 55, 56, 57, 59, 60, 61, 62, 63, 65, 66, 67, 68, 69, 71, 72, 73, 74, 75, 77, 78, 79, 80, 81, 83, 84, 85, 86, 87, 89, 90, 91, 92, 93, 95, 96, 97, 98, 99, 101, 102, 103, 104, 105, 107, 108, 109, 110, 111, 113, 114, 115, 116, 117, 119, 120, 121, 122, 123, 125
};

#endif
