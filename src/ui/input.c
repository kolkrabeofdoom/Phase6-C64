#include "input.h"
#include <c64/vic.h>
#include <c64/joystick.h>

#ifdef DEMO
#include "../core/bot.h"
#ifndef DEMO_STOP
#define DEMO_STOP 255
#endif
u8 demo_box;

void demo_halt(void)
{
	for (;;) ;
}
#endif

u8 input_key;

static u8 joy_wait;  // Bilder bis zur nächsten Wiederholung
static bool joy_held;
static bool fire_held;

#define JOY_FIRST_DELAY 14
#define JOY_REPEAT_DELAY 7

static u8 read_key(void)
{
	return __asm {
		jsr $ffe4
		sta accu
	};
}

u8 input_poll(void)
{
#ifdef DEMO
	u8 d = bot_next_dir();
	input_key = 0;
	return d == 255 ? IN_FIRE : IN_UP + d;
#else
	input_key = read_key();
	switch (input_key)
	{
	case 145:
	case 'K':
		return IN_UP;
	case 17:
	case 'J':
		return IN_DOWN;
	case 157:
	case 'H':
		return IN_LEFT;
	case 29:
	case 'L':
		return IN_RIGHT;
	case 13:
	case ' ':
		return IN_FIRE;
	case 0:
		break;
	default:
		return IN_OTHER;
	}

	joy_poll(0);
	if (joyb[0])
	{
		if (!fire_held)
		{
			fire_held = true;
			return IN_FIRE;
		}
	}
	else
		fire_held = false;

	u8 dir = joyy[0] < 0 ? IN_UP : joyy[0] > 0 ? IN_DOWN : joyx[0] < 0 ? IN_LEFT : joyx[0] > 0 ? IN_RIGHT : IN_NONE;
	if (dir == IN_NONE)
	{
		joy_held = false;
		joy_wait = 0;
		return IN_NONE;
	}
	if (joy_wait > 0)
	{
		joy_wait--;
		return IN_NONE;
	}
	joy_wait = joy_held ? JOY_REPEAT_DELAY : JOY_FIRST_DELAY;
	joy_held = true;
	return dir;
#endif
}

void wait_frames(u8 n)
{
	while (n--)
		vic_waitFrame();
}

void wait_ms(u16 ms)
{
#ifndef DEMO
	// 50 Bilder je Sekunde (PAL)
	u8 frames = ms / 20;
	while (frames--)
	{
		vic_waitFrame();
		if (input_poll() != IN_NONE)
			return;
	}
#endif
}

void wait_confirm(void)
{
#ifdef DEMO
	if (demo_box == DEMO_STOP)
		demo_halt();
#else
	for (;;)
	{
		vic_waitFrame();
		if (input_poll() == IN_FIRE)
			return;
	}
#endif
}

void wait_any(void)
{
#ifndef DEMO
	for (;;)
	{
		vic_waitFrame();
		if (input_poll() != IN_NONE)
			return;
	}
#endif
}

static const u8 cheat[5] = {'I', 'D', 'D', 'Q', 'D'};
static u8 cheat_pos;

void cheat_reset(void)
{
	cheat_pos = 0;
}

bool cheat_typed(u8 key)
{
	if (key == cheat[cheat_pos])
		cheat_pos++;
	else
		cheat_pos = key == cheat[0] ? 1 : 0;
	if (cheat_pos == 5)
	{
		cheat_pos = 0;
		return true;
	}
	return false;
}
