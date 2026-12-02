// Erzeugt src/ui/preview_data.h: die Vorschau-Werte der Kampfaktionen (mittlerer Schaden,
// Trefferchance, Entwaffnen, Ausweichen) als Tabellen. Im Browserspiel rechnet das
// src/rules/probability.ts mit Gleitkommazahlen; hier stehen die fertig gerundeten Ergebnisse.
// Nur Anzeige – keine Regel. Aufruf: node tools/gen-preview.mjs [--json]
import { writeFileSync } from 'node:fs';

// --- Formeln wie in src/rules/probability.ts ---------------------------------------------
const probDieAtLeast = (t) => {
  if (t <= 1) return 1;
  const k = Math.floor((t - 1) / 6);
  const r = t - 6 * k;
  return (7 - r) / 6 ** (k + 1);
};
const probCheck = (numDice, target) => (numDice <= 0 ? 0 : 1 - (1 - probDieAtLeast(target)) ** numDice);
const P_HIT = probDieAtLeast(5);
const P_CRIT = probDieAtLeast(11);
const P_NORMAL = P_HIT - P_CRIT;
const P_MISS = 1 - P_HIT;
const binom = (n, k) => {
  if (k < 0 || k > n) return 0;
  let r = 1;
  for (let i = 1; i <= k; i++) r = (r * (n - k + i)) / i;
  return r;
};
const forecastAttack = (numDice, wunden, protection, evadeChance = 0) => {
  const n = Math.max(0, numDice);
  let expectedExcessNormal = 0;
  for (let k = 0; k <= n; k++) expectedExcessNormal += Math.max(0, k - protection) * binom(n, k) * P_NORMAL ** k * (1 - P_NORMAL) ** (n - k);
  const expected = (n * P_CRIT + expectedExcessNormal) * wunden;
  let noDamage = 0;
  for (let k = 0; k <= Math.min(n, Math.max(0, protection)); k++) noDamage += binom(n, k) * P_NORMAL ** k * P_MISS ** (n - k);
  const hitFactor = 1 - evadeChance;
  return { expectedDamage: wunden > 0 ? expected * hitFactor : 0, damageChance: wunden > 0 ? (1 - noDamage) * hitFactor : 0 };
};
const probHitsAbove = (numDice, threshold) => {
  const n = Math.max(0, numDice);
  let p = 0;
  for (let k = Math.max(0, threshold + 1); k <= n; k++) p += binom(n, k) * P_HIT ** k * P_MISS ** (n - k);
  return p;
};
// --- Darstellung wie in src/rules/combatPreview.ts ----------------------------------------
const LESS_THAN_1 = 101, MORE_THAN_99 = 102;
const percent = (p) => {
  const v = Math.round(p * 100);
  if (p > 0 && v === 0) return LESS_THAN_1;
  if (p < 1 && v === 100) return MORE_THAN_99;
  return v;
};
// „1,4“ → 14 (Zehntel), gerundet wie toLocaleString
const tenths = (x) => Number(x.toLocaleString('de-DE', { maximumFractionDigits: 1, minimumFractionDigits: 1, useGrouping: false }).replace(',', ''));

const MAX_DICE = 13, MAX_PROT = 3, MAX_WUNDEN = 2, MAX_DODGE_DICE = 8, MIN_TARGET = 5, MAX_TARGET = 24;
const attack = []; // [evade][wunden-1][prot][dice] → {tenths, percent}
for (const evade of [0, 0.25]) for (let w = 1; w <= MAX_WUNDEN; w++) for (let prot = 0; prot <= MAX_PROT; prot++) for (let n = 0; n <= MAX_DICE; n++) {
  const f = forecastAttack(n, w, prot, evade);
  attack.push({ evade, w, prot, n, tenths: tenths(f.expectedDamage), percent: percent(f.damageChance) });
}
const disarm = [];
for (let prot = 0; prot <= MAX_PROT; prot++) for (let n = 0; n <= MAX_DICE; n++) disarm.push({ prot, n, percent: percent(probHitsAbove(n, prot)) });
const dodge = [];
for (let n = 0; n <= MAX_DODGE_DICE; n++) for (let t = MIN_TARGET; t <= MAX_TARGET; t++) dodge.push({ n, t, percent: percent(probCheck(n, t)) });

if (process.argv.includes('--json')) {
  process.stdout.write(JSON.stringify({ attack, disarm, dodge }));
} else {
  const rows = (list, per) => { const o = []; for (let i = 0; i < list.length; i += per) o.push('\t' + list.slice(i, i + per).join(', ') + ','); return o.join('\n'); };
  if (attack.some((a) => a.tenths > 255)) throw new Error('Schaden passt nicht in ein Byte');
  writeFileSync(new URL('../src/ui/preview_data.h', import.meta.url), `// ERZEUGT von tools/gen-preview.mjs – nicht von Hand ändern.
// Vorschau-Werte der Kampfaktionen, fertig gerundet wie im Browserspiel. Nur Anzeige.
#ifndef PREVIEW_DATA_H
#define PREVIEW_DATA_H

#include "../core/types.h"

#define PREVIEW_MAX_DICE ${MAX_DICE}
#define PREVIEW_MAX_PROT ${MAX_PROT}
#define PREVIEW_MAX_WUNDEN ${MAX_WUNDEN}
#define PREVIEW_MAX_DODGE_DICE ${MAX_DODGE_DICE}
#define PREVIEW_MIN_TARGET ${MIN_TARGET}
#define PREVIEW_MAX_TARGET ${MAX_TARGET}
// Prozentwerte: 0–100, sonst
#define PERCENT_LESS_THAN_1 ${LESS_THAN_1}
#define PERCENT_MORE_THAN_99 ${MORE_THAN_99}

// Angriff: Index = ((Ausweicher ? 1 : 0) * ${MAX_WUNDEN} + (Wunden - 1)) * ${MAX_PROT + 1} + Schutz, dann Würfel 0–${MAX_DICE}
#define ATTACK_ROW (PREVIEW_MAX_DICE + 1)
// mittlerer Schaden in Zehnteln
static const u8 preview_damage[] = {
${rows(attack.map((a) => a.tenths), MAX_DICE + 1)}
};
// Chance, überhaupt Schaden zu machen
static const u8 preview_chance[] = {
${rows(attack.map((a) => a.percent), MAX_DICE + 1)}
};
// Entwaffnen: Index = Schutz, dann Würfel 0–${MAX_DICE}
static const u8 preview_disarm[] = {
${rows(disarm.map((d) => d.percent), MAX_DICE + 1)}
};
// Ausweichen: Index = Würfel 0–${MAX_DODGE_DICE}, dann Zielwert ${MIN_TARGET}–${MAX_TARGET}
#define DODGE_ROW (PREVIEW_MAX_TARGET - PREVIEW_MIN_TARGET + 1)
static const u8 preview_dodge[] = {
${rows(dodge.map((d) => d.percent), MAX_TARGET - MIN_TARGET + 1)}
};

#endif
`);
  console.log(`Vorschau: ${attack.length * 2 + disarm.length + dodge.length} Bytes`);
}
