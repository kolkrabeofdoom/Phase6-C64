// Erzeugt src/core/tables.h: alles, was im Original mit Gleitkommazahlen gerechnet wird,
// als exakte Ganzzahl-Tabellen. So liefert der C64 bitgenau dieselben Ergebnisse wie das
// Browserspiel, ohne selbst Gleitkomma zu rechnen.   Aufruf: node tools/gen-tables.mjs
import { writeFileSync } from 'node:fs';

const W = 31, H = 21, VISION_RADIUS = 4, MAX_LEVEL = 100;

// --- Sichtstrahlen: exakt die Schleife aus calculateFogOfWar() -------------------------
// Im Original wird round(px + dist*cos) gerechnet. Fast immer ist das px + round(dist*cos),
// aber an zwei Stellen liegt dist*cos haarscharf neben ±0,5 und die Gleitkomma-Addition kippt
// je nach Größe von px anders. Deshalb werden die Strahlen für jede Spalte px einzeln bestimmt
// und Spalten mit gleichem Ergebnis zu Bereichen zusammengefasst.
const key = (r) => JSON.stringify(r);
const raysFor = (px) => {
  const set = new Map();
  let count = 0;
  for (let angle = 0; angle < Math.PI * 2; angle += Math.PI / 180) {
    count++;
    const steps = [];
    for (let dist = 0; dist < VISION_RADIUS; dist += 0.5) {
      const fy = dist * Math.sin(angle);
      const dx = Math.round(px + dist * Math.cos(angle)) - px;
      const dy = Math.round(fy);
      for (let py = 0; py < H; py++) if (Math.round(py + fy) !== py + dy) throw new Error(`y-Rundung hängt von py ab: ${py} ${fy}`);
      const last = steps[steps.length - 1];
      if (!last || last[0] !== dx || last[1] !== dy) steps.push([dx, dy]); // gleiche Zelle zweimal = wirkungslos
    }
    set.set(key(steps), steps); // gleiche Zellenwege zusammenfassen (Markieren ist idempotent)
  }
  return { set, count };
};
const perColumn = Array.from({ length: W }, (_, px) => raysFor(px));
const rayCount = perColumn[0].count;
// Spaltenbereiche mit identischer Strahlenmenge
const bands = [];
for (let px = 0; px < W; px++) {
  const sig = [...perColumn[px].set.keys()].sort().join('|');
  const last = bands[bands.length - 1];
  if (last && last.sig === sig) last.to = px;
  else bands.push({ sig, from: px, to: px, set: perColumn[px].set });
}
const isPrefixOf = (r, o) => o.length > r.length && key(o.slice(0, r.length)) === key(r);
const prune = (list, others) => list.filter((r) => ![...list, ...others].some((o) => o !== r && isPrefixOf(r, o)));
// gemeinsame Strahlen + je Bereich die abweichenden
const common = prune([...bands[0].set.values()].filter((r) => bands.every((b) => b.set.has(key(r)))), []);
for (const b of bands) b.extra = prune([...b.set.values()].filter((r) => !bands.every((o) => o.set.has(key(r)))), common);
const emit = (list) => list.map((r) => '\t' + r.map(([x, y]) => `${x},${y}, `).join('') + 'RAY_END,').join('\n');

// --- Wahrscheinlichkeiten: random() < p  <=>  u32 < ceil(p * 2^32) ----------------------
const threshold = (p) => {
  if (p >= 1) return null; // immer wahr
  const t = Math.ceil(p * 4294967296);
  for (const x of [t - 1, t]) if ((x / 4294967296 < p) !== (x < t)) throw new Error('Schwelle falsch');
  return t;
};
const hex = (t) => `0x${t.toString(16).padStart(8, '0')}UL`;
const chances = { AMBIENT: 0.05, WANDER: 0.25, CHANNEL_START: 0.4, ELITE_LOOT: 0.75, WEAPON_LOOT: 0.25, INFECT: 0.33, CORRODE: 0.5, PASSIVE_DODGE: 0.25 };

const elite = [], monsters = [];
for (let level = 0; level <= MAX_LEVEL; level++) {
  elite.push(threshold(0.1 + level * 0.05));
  monsters.push(5 + Math.floor(level * 1.2));
}
const firstAlways = elite.findIndex((t) => t === null);
if (elite.slice(firstAlways).some((t) => t !== null)) throw new Error('Elite-Chance nicht monoton');

let out = `// ERZEUGT von tools/gen-tables.mjs – nicht von Hand ändern.
#ifndef TABLES_H
#define TABLES_H

#include "types.h"

// Sichtstrahlen (Radius ${VISION_RADIUS}): ${rayCount} Strahlen des Originals, zusammengefasst zu ${common.length} Zellenwegen,
// die für jede Spielerposition gelten, plus wenigen, die von der Spalte des Spielers abhängen
// (Gleitkomma-Rundung im Original, siehe tools/gen-tables.mjs).
// Je Strahl: Zellen als (dx, dy) relativ zum Spieler; RAY_END beendet den Strahl, RAY_STOP die Liste.
#define RAY_END 127
#define RAY_STOP 126
static const i8 rays_common[] = {
${emit(common)}
\tRAY_STOP
};
#define RAY_BANDS ${bands.length}
// Bereich i gilt für Spielerspalten bis einschließlich ray_band_to[i]
static const u8 ray_band_to[RAY_BANDS] = { ${bands.map((b) => b.to).join(', ')} };
${bands.map((b, i) => `static const i8 rays_band${i}[] = {\n${b.extra.length ? emit(b.extra) + '\n' : ''}\tRAY_STOP\n};`).join('\n')}
static const i8 * const rays_band[RAY_BANDS] = { ${bands.map((_, i) => `rays_band${i}`).join(', ')} };

// Schwellen für "random() < p" als Vergleich mit dem rohen 32-Bit-Zufallswert
${Object.entries(chances).map(([k, p]) => `#define CHANCE_${k} ${hex(threshold(p))}  // ${p}`).join('\n')}

// Elite-Chance je Ebene (0.1 + Ebene * 0.05); ab Ebene ${firstAlways} immer Elite
#define ELITE_ALWAYS_FROM_LEVEL ${firstAlways}
static const u32 elite_chance[ELITE_ALWAYS_FROM_LEVEL] = {
\t${elite.slice(0, firstAlways).map(hex).join(', ')}
};

// Monster je Ebene: 5 + floor(Ebene * 1.2), Index = Ebene (0..${MAX_LEVEL})
#define MAX_LEVEL ${MAX_LEVEL}
static const u8 monster_count[MAX_LEVEL + 1] = {
\t${monsters.join(', ')}
};

#endif
`;
writeFileSync(new URL('../src/core/tables.h', import.meta.url), out);
console.log(`Strahlen: ${rayCount} → ${common.length} gemeinsame Wege + Bereiche ${bands.map((b) => `${b.from}–${b.to}: ${b.extra.length}`).join(', ')}; Elite immer ab Ebene ${firstAlways}; Monster Ebene ${MAX_LEVEL}: ${monsters[MAX_LEVEL]}`);
