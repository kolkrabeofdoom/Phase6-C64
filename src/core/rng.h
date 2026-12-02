// Zufallsgenerator mulberry32 – bitgleich mit src/utils/random.ts des Browserspiels.
#ifndef RNG_H
#define RNG_H

#include "types.h"

void rng_seed(u32 seed);

// Roher 32-Bit-Wert; entspricht random() * 2^32 im Original.
u32 rng_next(void);

// Entspricht randomInt(max) = floor(random() * max), max ≤ 255.
u8 rng_int(u8 max);

// Entspricht "random() < p"; threshold = ceil(p * 2^32), siehe tables.h.
bool rng_chance(u32 threshold);

#pragma compile("rng.c")

#endif
