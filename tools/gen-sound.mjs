// Erzeugt src/ui/sound_data.h: Musik und Effekte des Browserspiels (src/systems/Synth.ts dort),
// umgerechnet in SID-Registerwerte. Aufruf: node tools/gen-sound.mjs
//
// Der Abspieler läuft im 60-Hz-Takt des Kernal-Interrupts; Zeiten sind in Sechzigstelsekunden.
import { writeFileSync } from 'node:fs';

const PAL_CLOCK = 985248;
const reg = (hz) => Math.min(65535, Math.round((hz * 16777216) / PAL_CLOCK));
const ticks = (seconds) => Math.max(1, Math.round(seconds * 60));
const hex = (v) => `0x${v.toString(16).padStart(4, '0')}`;

// --- Musik (64 Schritte, wie im Browserspiel) ------------------------------------------
const leadNotes = [
  554, 392, 440, 494, 554, 392, 440, 494, 554, 494, 440, 392, 440, 494, 440, 392,
  554, 392, 440, 494, 554, 392, 440, 494, 554, 494, 440, 392, 370, 330, 311, 330,
  554, 392, 440, 494, 554, 392, 440, 494, 554, 494, 440, 392, 440, 494, 440, 392,
  554, 392, 440, 494, 554, 0, 494, 0, 440, 0, 494, 0, 554, 0, 0, 0,
];
const bassNotes = [
  69, 69, 69, 69, 49, 49, 55, 55, 69, 69, 69, 69, 49, 49, 41, 41,
  69, 69, 69, 69, 49, 49, 55, 55, 69, 69, 69, 69, 57, 57, 56, 56,
  69, 69, 69, 69, 49, 49, 55, 55, 69, 69, 69, 69, 49, 49, 41, 41,
  69, 69, 69, 69, 49, 49, 55, 55, 69, 69, 69, 69, 57, 57, 56, 56,
];
const percPattern = [
  1, 0, 0.5, 0, 1, 0, 0.5, 0, 1, 0, 0.5, 0, 1, 0.5, 0.8, 0.5,
  1, 0, 0.5, 0, 1, 0, 0.5, 0, 1, 0, 0.5, 0, 1, 0.5, 1, 0.8,
  1, 0, 0.5, 0, 1, 0, 0.5, 0, 1, 0, 0.5, 0, 1, 0.5, 0.8, 0.5,
  1, 0, 0.5, 0, 1, 0, 0.5, 0, 1, 0, 0.5, 0, 1, 0.5, 1, 0.8,
];
// Schlagzeug: 0 = Pause, sonst Ausklingzeit des SID (Decay): Akzent länger
const perc = percPattern.map((v) => (v === 0 ? 0 : v === 1 ? 3 : v >= 0.8 ? 2 : 1));

// Notenlänge je Ebene: (125 - Ebene * 5) ms, in 1/256 Takten; mindestens 2 Takte
const MAX_TEMPO_LEVEL = 24;
const tempo = Array.from({ length: MAX_TEMPO_LEVEL + 1 }, (_, level) => Math.max(512, Math.round(((125 - level * 5) / 1000) * 60 * 256)));

// --- Effekte ---------------------------------------------------------------------------
// Reihenfolge wie SND_* in src/core/engine.h
const WAVE = { square: 0x40, sawtooth: 0x20, sine: 0x10 };
// Lautstärke (gain im Browser) → Haltepegel des SID
const level = (gain) => Math.max(2, Math.min(15, Math.round(gain * 60)));
// Rauschen: Der Browser filtert weißes Rauschen; der SID bekommt stattdessen eine passende Tonhöhe
const noiseReg = (filter) => Math.min(65535, Math.round(filter.freq * 12) + (filter.type === 'highpass' ? 0x8000 : 0));
const sfx = [
  ['dice', { notes: [[440, 100, 0.15]] }],
  ['miss', { noise: { type: 'highpass', freq: 2000, dur: 0.15, vol: 0.1 } }],
  ['critical_hit', { notes: [[330, 100, 0.08], [100, 80, 0.2]], gain: 0.25 }],
  ['hit_player', { notes: [[220, 180, 0.05], [200, 150, 0.1]], gain: 0.15 }],
  ['hit_enemy', { notes: [[150, 120, 0.1], [140, 110, 0.1]], gain: 0.2 }],
  ['status_inflict', { notes: [[500, 300, 0.1], [300, 200, 0.2]], wave: 'sawtooth', gain: 0.08 }],
  ['status_bleed', { notes: [[180, 150, 0.2]], gain: 0.05 }],
  ['status_shock', { noise: { type: 'bandpass', freq: 1000, dur: 0.3, vol: 0.1 } }],
  ['use_adrenaline', { notes: [[440, 880, 0.1], [880, 660, 0.2]], wave: 'sawtooth', gain: 0.08 }],
  ['use_stun_grenade', { notes: [[1000, 200, 0.8]], wave: 'sine', gain: 0.05, noise: { type: 'lowpass', freq: 8000, dur: 0.8, vol: 0.15 } }],
  ['loot', { notes: [[523, 523, 0.1], [659, 659, 0.1], [783, 783, 0.1], [1046, 1046, 0.2]], gain: 0.07 }],
  ['scrape', { noise: { type: 'bandpass', freq: 1500, dur: 0.2, vol: 0.08 } }],
  ['whisper', { noise: { type: 'lowpass', freq: 600, dur: 1.5, vol: 0.02 } }],
  ['trap', { notes: [[200, 100, 0.05], [80, 60, 0.4]], noise: { type: 'bandpass', freq: 500, dur: 0.4, vol: 0.2 } }],
  ['laugh', { notes: [[110, 90, 0.2], [100, 80, 0.2], [90, 70, 0.3]] }],
];

// Ausklingzeiten des SID (Release/Decay) in ms je Stufe; gewählt wird die erste, die lang genug ist
const SID_DECAY_MS = [6, 24, 48, 72, 114, 168, 204, 240, 300, 750, 1500, 2400, 3000, 9000, 15000, 24000];
const release = (seconds) => SID_DECAY_MS.findIndex((ms) => ms >= seconds * 1000 * 0.8);

// Der SID fährt beim Anschlag immer auf volle Lautstärke. Leises Rauschen entsteht deshalb über
// einen langsamen Anschlag: Die Taste wird losgelassen, bevor er oben ankommt (NOISE_GATE_TICKS
// in sound.c), und der Klang klingt von dort aus. Das entspricht auch der Hüllkurve im Browser
// (kurz anschwellen, dann ausklingen).
const SID_ATTACK_MS = [2, 8, 16, 24, 38, 56, 68, 80, 100, 250, 500, 800, 1000, 3000, 5000, 8000];
const NOISE_GATE_MS = (4 * 1000) / 60;
const attack = (lvl) => {
  if (lvl >= 12) return 0;
  const want = (NOISE_GATE_MS * 15) / lvl;
  return SID_ATTACK_MS.reduce((best, ms, i) => (Math.abs(ms - want) < Math.abs(SID_ATTACK_MS[best] - want) ? i : best), 0);
};

const tones = [];
const table = sfx.map(([name, s]) => {
  const first = tones.length;
  for (const [from, to, dur] of s.notes ?? []) {
    const n = ticks(dur);
    tones.push({ from: reg(from), step: Math.round((reg(to) - reg(from)) / n), ticks: n });
  }
  return {
    name,
    first,
    count: (s.notes ?? []).length,
    wave: WAVE[s.wave ?? 'square'],
    level: level(s.gain ?? 0.1),
    // Im Browser folgen die Töne mit 50 ms Abstand – außer wenn zugleich Rauschen läuft
    gap: s.noise ? 0 : 3,
    noiseFreq: s.noise ? noiseReg(s.noise) : 0,
    noiseTicks: s.noise ? ticks(s.noise.dur) : 0,
    noiseLevel: s.noise ? Math.max(2, Math.min(15, Math.round(s.noise.vol * 70))) : 0,
    noiseRelease: s.noise ? release(s.noise.dur) : 0,
    noiseAttack: s.noise ? attack(Math.max(2, Math.min(15, Math.round(s.noise.vol * 70)))) : 0,
  };
});

const rows = (list, perRow, fmt) => {
  const out = [];
  for (let i = 0; i < list.length; i += perRow) out.push('\t' + list.slice(i, i + perRow).map(fmt).join(', ') + ',');
  return out.join('\n');
};

writeFileSync(new URL('../src/ui/sound_data.h', import.meta.url), `// ERZEUGT von tools/gen-sound.mjs – nicht von Hand ändern.
// Musik und Effekte des Browserspiels als SID-Registerwerte (PAL). Zeiten in 1/60 s.
#ifndef SOUND_DATA_H
#define SOUND_DATA_H

#include "../core/types.h"

#define MUSIC_STEPS ${leadNotes.length}
// Melodie (Rechteck), 0 = Pause
static const u16 music_lead[MUSIC_STEPS] = {
${rows(leadNotes.map(reg), 8, hex)}
};
// Bass (Sägezahn)
static const u16 music_bass[MUSIC_STEPS] = {
${rows(bassNotes.map(reg), 8, hex)}
};
// Schlagzeug (Rauschen): 0 = Pause, sonst Ausklingzeit (Decay)
static const u8 music_perc[MUSIC_STEPS] = {
${rows(perc, 16, String)}
};
// Notenlänge je Ebene in 1/256 Takten: (125 - Ebene * 5) ms, mindestens 2 Takte
#define MAX_TEMPO_LEVEL ${MAX_TEMPO_LEVEL}
static const u16 music_tempo[MAX_TEMPO_LEVEL + 1] = {
${rows(tempo, 8, String)}
};

// Die Tabellen sind nach Feldern getrennt: Der Abspieler läuft im Interrupt und soll ohne
// Multiplikation auf die Einträge zugreifen können.

// Töne der Effekte: Starttonhöhe, Änderung je Takt, Dauer
#define SFX_TONES ${tones.length}
static const u16 tone_from[SFX_TONES] = { ${tones.map((t) => hex(t.from)).join(', ')} };
static const i16 tone_step[SFX_TONES] = { ${tones.map((t) => t.step).join(', ')} };
static const u8 tone_ticks[SFX_TONES] = { ${tones.map((t) => t.ticks).join(', ')} };

// Effekte, Index wie SND_* in src/core/engine.h:
// ${table.map((x, i) => `${i} ${x.name}`).join(', ')}
#define SFX_COUNT ${table.length}
static const u8 sfx_tone_first[SFX_COUNT] = { ${table.map((x) => x.first).join(', ')} };
static const u8 sfx_tone_count[SFX_COUNT] = { ${table.map((x) => x.count).join(', ')} };
static const u8 sfx_wave[SFX_COUNT] = { ${table.map((x) => '0x' + x.wave.toString(16)).join(', ')} };       // SID-Wellenform der Töne
static const u8 sfx_level[SFX_COUNT] = { ${table.map((x) => x.level).join(', ')} };      // Haltepegel der Töne
static const u8 sfx_gap[SFX_COUNT] = { ${table.map((x) => x.gap).join(', ')} };        // Pause zwischen den Tönen
static const u16 sfx_noise_freq[SFX_COUNT] = { ${table.map((x) => hex(x.noiseFreq)).join(', ')} };  // 0 = kein Rauschen
static const u8 sfx_noise_ticks[SFX_COUNT] = { ${table.map((x) => x.noiseTicks).join(', ')} };
static const u8 sfx_noise_level[SFX_COUNT] = { ${table.map((x) => x.noiseLevel).join(', ')} };
static const u8 sfx_noise_release[SFX_COUNT] = { ${table.map((x) => x.noiseRelease).join(', ')} };
static const u8 sfx_noise_attack[SFX_COUNT] = { ${table.map((x) => x.noiseAttack).join(', ')} };   // langsam = leise

#endif
`);
console.log(`Musik: ${leadNotes.length} Schritte, Effekte: ${table.length}, Töne: ${tones.length}`);
