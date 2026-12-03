#include "sound.h"
#include "sound_data.h"
#include "music_data.h"
#include <c64/sid.h>
#include <c64/vic.h>

#define MASTER_VOLUME 15
#define FILTER_LOWPASS 0x10
#define LEAD_PULSE 0x0800
#define TONE_SUSREL_RELEASE 2
// Der SID beginnt eine Hüllkurve unter Umständen erst nach bis zu 33 ms (bekannte Eigenheit des
// Hüllkurvenzählers, wenn die Rate kürzer wird). Deshalb bleibt die Taste beim Rauschen
// mindestens so lange gedrückt, und die Musik stellt ihre Stimmen zwei Takte vor jeder neuen
// Note auf die schnellste Rate („Hard Restart“).
#define NOISE_GATE_TICKS 4
#define RESTART_TICKS (2 * 256)

#define QUEUE_SIZE 4
#define NONE 255

bool snd_enabled = true;

// Zustand – wird vom Interrupt gelesen und geschrieben
static volatile u8 music_song = MUSIC_NONE; // läuft gerade
static u8 music_wanted = MUSIC_NONE;        // soll laufen (auch wenn der Ton aus ist)
static volatile bool music_paused;
static u16 music_wait;       // Zeit bis zur nächsten Zeile in 1/256 Takten
static u16 music_length;     // Länge einer Zeile in 1/256 Takten
static u16 game_length;      // … des Spielstücks (hängt von der Ebene ab)
static u16 music_row;
static u8 music_ins;         // erstes Instrument des Stücks

// je Stimme
static u16 m_start[3], m_pos[3];
static u8 m_rows[3];         // Zeilen bis zum nächsten Ereignis
static u8 m_ins[3], m_note[3];
static u8 m_t[3];            // Takte seit dem Anschlag
static u8 m_vib[3];          // Stand des Vibratos (0..11)
static u16 m_vstep[3];       // Vibrato: Schrittweite der Tonhöhe
static u16 m_pw[3];
static bool m_pw_down[3];
static bool m_on[3];         // Stimme klingt (oder klingt aus)
static bool m_gate[3];
static bool m_blocked[3];    // ein Effekt hat die Stimme benutzt: bis zur nächsten Note schweigen

#define sidreg ((volatile u8 *)0xd400)
static const u8 voice_reg[3] = {0, 7, 14};
static const u8 arp_step[4] = {0, 7, 12, 7};
static const u8 vib_shape[12] = {0, 1, 2, 3, 2, 1, 0, 1, 2, 3, 2, 1}; // zweite Hälfte abwärts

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
static volatile u8 effect_now = NONE;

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
	u8 song = music_song;
	if (song == MUSIC_NONE || music_paused)
		return;
	bool lead_free = effect_now == NONE || sfx_tone_count[effect_now] == 0;
	bool perc_free = effect_now == NONE || sfx_noise_freq[effect_now] == 0;

	bool new_row = false;
	if (music_wait > 256)
		music_wait -= 256;
	else
	{
		music_wait += music_length - 256;
		new_row = true;
	}
	// kurz vor der nächsten Zeile: Tasten loslassen, vor einer neuen Note die Hüllkurve leeren
	bool near_end = music_wait <= RESTART_TICKS;

	if (new_row)
	{
		u16 row = music_row;
		sidreg[0x16] = music_filter[song_filter[song] + (row >> 2)];
		row++;
		if (row == song_rows[song])
			row = 0;
		music_row = row;
	}

	for (u8 v = 0; v < 3; v++)
	{
		bool free = v == 0 || (v == 1 ? lead_free : perc_free);
		u8 o = voice_reg[v];
		if (!free)
			m_blocked[v] = true;

		if (new_row && --m_rows[v] == 0)
		{
			u16 p = m_pos[v];
			u8 n = music_data[p];
			if (n == EV_END)
			{
				p = m_start[v];
				n = music_data[p];
			}
			u8 b = music_data[p + 1];
			m_pos[v] = p + 2;
			m_rows[v] = (b & 31) + 1;
			if (n != EV_REST)
			{
				u8 i = music_ins + (b >> 5);
				m_note[v] = n;
				m_t[v] = 0;
				m_vib[v] = 0;
				m_on[v] = true;
				m_gate[v] = true;
				m_blocked[v] = !free;
				if (i != m_ins[v])
				{
					m_ins[v] = i;
					m_pw[v] = (u16)ins_pw[i] << 4;
					m_pw_down[v] = false;
				}
				m_vstep[v] = (music_freq[n + 1] - music_freq[n]) >> 4;
				if (free)
				{
					sidreg[o + 5] = ins_ad[i];
					sidreg[o + 6] = ins_sr[i];
				}
			}
		}

		if (!m_on[v])
			continue;
		u8 i = m_ins[v];
		u8 t = m_t[v];

		if (m_rows[v] == 1 && near_end)
		{
			m_gate[v] = false;
			u8 n = music_data[m_pos[v]];
			if (n == EV_END)
				n = music_data[m_start[v]];
			if (n != EV_REST)
			{
				// gleich kommt eine neue Note
				m_on[v] = false;
				if (!m_blocked[v])
				{
					sidreg[o + 5] = 0;
					sidreg[o + 6] = 0;
					sidreg[o + 4] = ins_drum[i] != NONE ? 0 : ins_wave[i];
				}
				continue;
			}
		}
		if (t != 255)
			m_t[v] = t + 1;
		if (m_blocked[v])
			continue;

		u8 wave = ins_wave[i];
		u16 f;
		u8 d = ins_drum[i];
		if (d != NONE)
		{
			u8 k = ins_drum_len[i] - 1;
			if (t < k)
				k = t;
			wave = drum_wave[d + k];
			f = (u16)drum_freq[d + k] << 8;
		}
		else
		{
			u8 n = m_note[v];
			if (ins_arp[i])
				n += arp_step[(t >> 2) & 3];
			f = music_freq[n];
			u8 delay = ins_vib[i];
			if (delay != NONE && t >= delay)
			{
				u8 ph = m_vib[v];
				u16 s = m_vstep[v];
				u8 k = vib_shape[ph];
				u16 off = 0;
				if (k == 1)
					off = s;
				else if (k == 2)
					off = s << 1;
				else if (k == 3)
					off = (s << 1) + s;
				if (ph >= 6)
					f -= off;
				else
					f += off;
				ph++;
				if (ph == 12)
					ph = 0;
				m_vib[v] = ph;
			}
		}
		sidreg[o] = f & 0xff;
		sidreg[o + 1] = f >> 8;

		if (wave & 0x40)
		{
			u16 pw = m_pw[v];
			u8 speed = ins_pw_speed[i];
			if (speed)
			{
				if (m_pw_down[v])
				{
					pw -= speed;
					if ((u8)(pw >> 4) <= ins_pw_lo[i])
						m_pw_down[v] = false;
				}
				else
				{
					pw += speed;
					if ((u8)(pw >> 4) >= ins_pw_hi[i])
						m_pw_down[v] = true;
				}
				m_pw[v] = pw;
			}
			sidreg[o + 2] = pw & 0xff;
			sidreg[o + 3] = pw >> 8;
		}

		u8 g = ins_gate[i];
		if (g && t >= g)
			m_gate[v] = false;
		sidreg[o + 4] = m_gate[v] ? wave | 1 : wave;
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
	game_length = music_tempo[1];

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
	game_length = length;
	if (music_song == MUSIC_GAME)
		music_length = length;
	__asm { cli }
}

static void music_start(u8 song)
{
	if (song == music_song)
		return;
	// Solange kein Stück eingetragen ist, fasst der Interrupt die Musik nicht an
	music_song = MUSIC_NONE;
	sid.voices[0].ctrl = 0;
	sid.voices[0].attdec = 0;
	sid.voices[0].susrel = 0;
	if (effect_now == NONE)
	{
		for (u8 v = 1; v < 3; v++)
		{
			sid.voices[v].ctrl = 0;
			sid.voices[v].attdec = 0;
			sid.voices[v].susrel = 0;
		}
	}
	if (song == MUSIC_NONE)
	{
		sid.resfilt = 0;
		sid.fmodevol = MASTER_VOLUME;
		return;
	}
	for (u8 v = 0; v < 3; v++)
	{
		u16 p = song_voice[song * 3 + v];
		m_start[v] = p;
		m_pos[v] = p;
		m_rows[v] = 1;
		m_ins[v] = NONE;
		m_on[v] = false;
		m_blocked[v] = false;
	}
	music_row = 0;
	music_wait = 256;
	music_ins = song_ins[song];
	music_length = song == MUSIC_GAME ? game_length : song_tempo[song];
	sidreg[0x15] = 0;
	sid.resfilt = song_resfilt[song];
	sid.fmodevol = FILTER_LOWPASS | MASTER_VOLUME;
	music_song = song;
}

void snd_pause(bool on)
{
	if (!on)
	{
		music_paused = false; // jede Stimme setzt mit ihrer nächsten Note wieder ein
		return;
	}
	// laufende Effekte erst ausklingen lassen (höchstens gut zwei Sekunden)
	for (u8 n = 0; n < 120 && (effect_now != NONE || queue_count); n++)
		vic_waitFrame();
	music_paused = true;
	if (music_song == MUSIC_NONE)
		return;
	// Tasten loslassen: Die Töne klingen aus
	for (u8 v = 0; v < 3; v++)
	{
		u8 i = m_ins[v];
		m_gate[v] = false;
		sidreg[voice_reg[v] + 4] = i != NONE && ins_drum[i] == NONE ? ins_wave[i] : 0;
	}
}

void snd_music(u8 song)
{
	music_wanted = song;
	if (snd_enabled || song == MUSIC_NONE)
		music_start(song);
}

bool snd_toggle(void)
{
	if (snd_enabled)
	{
		music_start(MUSIC_NONE);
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
	{
		snd_enabled = true;
		music_start(music_wanted);
	}
	return snd_enabled;
}
