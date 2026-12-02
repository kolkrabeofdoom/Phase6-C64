#include "sound.h"
#include "sound_data.h"
#include <c64/sid.h>

// Lautstärken und Hüllkurven der Musik – zum Abstimmen nach Gehör
#define MASTER_VOLUME 15
#define BASS_ATTDEC 0x10
#define BASS_SUSREL 0x50      // leise, durchgehend
#define LEAD_ATTDEC 0x03      // kurzer Anschlag …
#define LEAD_SUSREL 0x21      // … dann leise weiter
#define LEAD_PULSE 0x0800
#define PERC_FREQ 0xc000
#define TONE_SUSREL_RELEASE 2
// Der SID beginnt eine Hüllkurve unter Umständen erst nach bis zu 33 ms (bekannte Eigenheit des
// Hüllkurvenzählers, wenn die Rate kürzer wird). Deshalb bleibt die Taste beim Rauschen
// mindestens so lange gedrückt, und die Musik stellt ihre Stimmen zwei Takte vor jedem Schritt
// auf die schnellste Rate („Hard Restart“).
#define NOISE_GATE_TICKS 4
#define RESTART_TICKS (2 * 256)

#define QUEUE_SIZE 4
#define NONE 255

bool snd_enabled = true;

// Zustand – wird vom Interrupt gelesen und geschrieben
static volatile bool music_on;
static u8 music_step;
static u16 music_wait;       // Zeit bis zum nächsten Schritt in 1/256 Takten
static u16 music_length;     // Länge eines Schritts in 1/256 Takten

static volatile u8 queue[QUEUE_SIZE];
static volatile u8 queue_count;
static u8 tone_next;         // nächster Ton des laufenden Effekts
static u8 tones_left;
static u8 tone_wave, tone_gap;
static u8 tone_ticks_left;
static u8 gap_left;
static u16 tone_freq;
static i16 tone_delta;
static u8 noise_left;
static u8 effect_now = NONE;

static u16 old_irq;

// Einmal je Interrupt (60 Hz). Keine Funktionsaufrufe, keine Multiplikation.
__interrupt void snd_tick(void)
{
	// --- Effekt: Ton auf Stimme 2 ---------------------------------------------------------
	if (tone_ticks_left)
	{
		tone_freq += tone_delta;
		sid.voices[1].freq = tone_freq;
		if (--tone_ticks_left == 0)
		{
			sid.voices[1].ctrl = tone_wave; // Taste los
			gap_left = tone_gap;
		}
	}
	else if (gap_left)
		gap_left--;
	else if (tones_left)
	{
		tones_left--;
		tone_freq = tone_from[tone_next];
		tone_delta = tone_step[tone_next];
		tone_ticks_left = tone_ticks[tone_next];
		tone_next++;
		sid.voices[1].freq = tone_freq;
		sid.voices[1].ctrl = tone_wave | 1;
	}

	// --- Effekt: Rauschen auf Stimme 3 ----------------------------------------------------
	if (noise_left)
		noise_left--;

	// --- nächster Effekt aus der Warteschlange --------------------------------------------
	if (effect_now != NONE && !tone_ticks_left && !gap_left && !tones_left && !noise_left)
		effect_now = NONE;
	if (effect_now == NONE && queue_count)
	{
		u8 e = queue[0];
		queue[0] = queue[1];
		queue[1] = queue[2];
		queue[2] = queue[3];
		queue_count--;
		effect_now = e;

		tone_next = sfx_tone_first[e];
		tones_left = sfx_tone_count[e];
		tone_wave = sfx_wave[e];
		tone_gap = sfx_gap[e];
		gap_left = 0;
		if (tones_left)
		{
			sid.voices[1].ctrl = tone_wave; // Taste los, der erste Ton beginnt im nächsten Takt
			sid.voices[1].pwm = LEAD_PULSE;
			sid.voices[1].attdec = 0x00;
			sid.voices[1].susrel = (sfx_level[e] << 4) | TONE_SUSREL_RELEASE;
		}
		if (sfx_noise_freq[e])
		{
			// anschwellen (je leiser, desto langsamer), dann klingt das Rauschen über die Dauer aus
			noise_left = sfx_noise_ticks[e];
			sid.voices[2].ctrl = 0x80;
			sid.voices[2].freq = sfx_noise_freq[e];
			sid.voices[2].attdec = sfx_noise_attack[e] << 4;
			sid.voices[2].susrel = (sfx_noise_level[e] << 4) | sfx_noise_release[e];
			sid.voices[2].ctrl = 0x81;
		}
	}
	else if (noise_left && noise_left == sfx_noise_ticks[effect_now] - NOISE_GATE_TICKS)
		sid.voices[2].ctrl = 0x80; // Taste los: Ausklingen beginnt

	// --- Musik ------------------------------------------------------------------------------
	if (!music_on)
		return;
	bool lead_free = effect_now == NONE || sfx_tone_count[effect_now] == 0;
	bool perc_free = effect_now == NONE || sfx_noise_freq[effect_now] == 0;

	if (music_wait > 256)
	{
		music_wait -= 256;
		// kurz vor dem nächsten Schritt die Tasten loslassen und die Hüllkurven zurücksetzen
		if (music_wait <= RESTART_TICKS)
		{
			if (lead_free)
			{
				sid.voices[1].ctrl = 0x40;
				sid.voices[1].attdec = 0x00;
				sid.voices[1].susrel = 0x00;
			}
			if (perc_free)
			{
				sid.voices[2].ctrl = 0x80;
				sid.voices[2].attdec = 0x00;
				sid.voices[2].susrel = 0x00;
			}
		}
		return;
	}
	music_wait += music_length - 256;

	u8 step = music_step;
	music_step = (step + 1) & (MUSIC_STEPS - 1);

	sid.voices[0].freq = music_bass[step];

	if (lead_free)
	{
		u16 f = music_lead[step];
		if (f)
		{
			sid.voices[1].freq = f;
			sid.voices[1].pwm = LEAD_PULSE;
			sid.voices[1].attdec = LEAD_ATTDEC;
			sid.voices[1].susrel = LEAD_SUSREL;
			sid.voices[1].ctrl = 0x41;
		}
	}
	if (perc_free)
	{
		u8 p = music_perc[step];
		if (p)
		{
			sid.voices[2].freq = PERC_FREQ;
			sid.voices[2].attdec = p;   // Akzent klingt länger aus
			sid.voices[2].susrel = 0x00;
			sid.voices[2].ctrl = 0x81;
		}
	}
}

// Einstieg vom Kernal: erst der Ton, dann die gewohnte Interrupt-Routine (Tastatur, Uhr)
__asm snd_irq
{
	jsr snd_tick
	jmp (old_irq)
}

static void silence(void)
{
	for (u8 v = 0; v < 3; v++)
	{
		sid.voices[v].ctrl = 0;
		sid.voices[v].attdec = 0;
		sid.voices[v].susrel = 0;
	}
}

void snd_init(void)
{
	silence();
	sid.resfilt = 0;
	sid.fmodevol = MASTER_VOLUME;
	music_length = music_tempo[1];

	__asm { sei }
	old_irq = *(u16 *)0x0314;
	*(void **)0x0314 = snd_irq;
	__asm { cli }
}

void snd_play(u8 effect)
{
	if (!snd_enabled || effect >= SFX_COUNT)
		return;
	__asm { sei }
	if (queue_count < QUEUE_SIZE)
		queue[queue_count++] = effect;
	__asm { cli }
}

void snd_set_level(u8 level)
{
	u16 length = music_tempo[level > MAX_TEMPO_LEVEL ? MAX_TEMPO_LEVEL : level];
	__asm { sei }
	music_length = length;
	__asm { cli }
}

void snd_music(bool on)
{
	if (on && !snd_enabled)
		return;
	__asm { sei }
	if (on && !music_on)
	{
		music_step = 0;
		music_wait = 256;
		sid.voices[0].attdec = BASS_ATTDEC;
		sid.voices[0].susrel = BASS_SUSREL;
		sid.voices[0].freq = music_bass[0];
		sid.voices[0].ctrl = 0x21; // Sägezahn, Taste bleibt gedrückt
		music_on = true;
	}
	else if (!on && music_on)
	{
		music_on = false;
		sid.voices[0].ctrl = 0x20;
		if (effect_now == NONE)
		{
			sid.voices[1].ctrl = 0x40;
			sid.voices[2].ctrl = 0x80;
		}
	}
	__asm { cli }
}

bool snd_toggle(void)
{
	if (snd_enabled)
	{
		snd_music(false);
		__asm { sei }
		queue_count = 0;
		tones_left = 0;
		tone_ticks_left = 0;
		gap_left = 0;
		noise_left = 0;
		effect_now = NONE;
		__asm { cli }
		silence();
		snd_enabled = false;
	}
	else
		snd_enabled = true;
	return snd_enabled;
}
