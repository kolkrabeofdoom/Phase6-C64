#include "rng.h"

static u32 state;

void rng_seed(u32 seed)
{
	state = seed;
}

u32 rng_next(void)
{
	u32 t;
	state += 0x6d2b79f5UL;
	t = state;
	t = (t ^ (t >> 15)) * (t | 1);
	t ^= t + (t ^ (t >> 7)) * (t | 61);
	return t ^ (t >> 14);
}

u8 rng_int(u8 max)
{
	// floor(x * max / 2^32) ohne 64-Bit-Arithmetik: x in zwei 16-Bit-Hälften zerlegen.
	u32 x = rng_next();
	u32 lo = (x & 0xffffUL) * max;
	u32 hi = (x >> 16) * max;
	return (u8)((hi + (lo >> 16)) >> 16);
}

bool rng_chance(u32 threshold)
{
	return rng_next() < threshold;
}
