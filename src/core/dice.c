#include "dice.h"
#include "rng.h"

u8 dice_rolls[MAX_ROLLS];
u8 dice_roll_count;
u8 dice_last_start;

void dice_reset(void)
{
	dice_roll_count = 0;
	dice_last_start = 0;
}

// Ein explodierender W6: so lange nachwürfeln, wie eine 6 fällt; Augen addieren.
static u8 roll_exploding_die(void)
{
	u8 total = 0;
	u8 flag = 0;
	u8 roll;
	do
	{
		roll = rng_int(6) + 1;
		if (total < 240)
			total += roll;
		if (dice_roll_count < MAX_ROLLS)
			dice_rolls[dice_roll_count++] = roll | flag;
		flag = ROLL_EXPLODED;
	} while (roll == 6);
	return total;
}

AttackRoll roll_attack(i8 num_dice)
{
	AttackRoll r;
	r.normal_hits = 0;
	r.critical_hits = 0;
	dice_last_start = dice_roll_count;
	for (i8 i = 0; i < num_dice; i++)
	{
		u8 total = roll_exploding_die();
		if (total >= CRIT_THRESHOLD)
			r.critical_hits++;
		else if (total >= HIT_THRESHOLD)
			r.normal_hits++;
	}
	return r;
}

CheckRoll roll_check(i8 num_dice, u8 target)
{
	CheckRoll r;
	r.max_roll = 0;
	dice_last_start = dice_roll_count;
	for (i8 i = 0; i < num_dice; i++)
	{
		u8 total = roll_exploding_die();
		if (total > r.max_roll)
			r.max_roll = total;
	}
	r.success = r.max_roll >= target;
	return r;
}
