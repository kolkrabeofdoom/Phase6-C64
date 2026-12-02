// Erzeugt src/ui/texts.c und src/ui/texts.h: alle Texte als C64-Bildschirmcodes
// (Zeichensatz Klein-/Großschrift mit eigenen Umlauten, siehe src/ui/screen.c).
// Aufruf: node tools/gen-texts.mjs      Wortlaut wie im Browserspiel.
import { readFileSync, writeFileSync } from 'node:fs';

const single = {
  // Name: Text
  TITLE: 'PHASE SIX: NEXUS',
  SUBTITLE: 'L A B Y R I N T H',
  PRESS_KEY: 'Feuer oder Taste drücken',
  CONTINUE: '> Weiter <',
  HUD_LEVEL: 'Ebene',
  HUD_HP: 'Leben',
  HUD_STRESS: 'Stress',
  HUD_MONSTERS: 'Monster',
  HUD_ITEM: 'Item',
  HUD_NONE: '---',
  HUD_INCARNATION: 'Inkarnation',
  HUD_GOD: 'IDDQD',
  ACHIEVEMENT: 'Erfolg:',
  SHIFT_TITLE: 'REALITÄTSVERZERRUNG ENTDECKT',
  SHIFT_TEXT: '"Oh mein Gott! Das Labyrinth verändert seine Form! Die Gänge leben!"',
  TRAP_TITLE: 'FALLE AUSGELÖST!',
  TRAP_CHECK: 'Ausweichprobe:',
  TRAP_DODGED: 'Du bist der Falle geschickt ausgewichen! Glück gehabt.',
  TRAP_GOD: 'Ausweichen fehlgeschlagen! Die Falle schnappt zu - doch IDDQD: Nichts kann dich verletzen.',
  TRAP_HIT_A: 'Ausweichen fehlgeschlagen! Die Falle schnappt zu und du verlierst',
  TRAP_HIT_B: 'Lebenspunkte.',
  JOURNAL_TITLE: 'Tagebuchseite gefunden:',
  VICTORY_TITLE: 'SIEG!',
  VICTORY_A: 'Du hast den Feind besiegt und',
  VICTORY_B: 'Lebenspunkte wiederhergestellt.',
  CLEARED_TITLE: 'Ebene gesäubert!',
  CLEARED_TEXT: 'Alle Scheusale sind eliminiert! Ich glaube, es hat sich eine geheime Tür geöffnet!',
  LEVEL_DONE_A: 'EBENE',
  LEVEL_DONE_B: 'GESÄUBERT',
  LEVEL_DONE_TEXT: 'Du hast die Präsenz auf dieser Ebene ausgelöscht. Ein flackernder Ausgang erscheint. Du stärkst dich und steigst tiefer hinab.',
  DEATH_TITLE: 'MISSION GESCHEITERT',
  DEATH_TEXT: 'Deine Kräfte haben dich verlassen. Der Nexus fordert seinen Tribut. Dein Lauf endet hier.',
  DEATH_BONUS_A: 'Bonus für den nächsten Versuch: +',
  DEATH_BONUS_B: 'maximale Lebenspunkte.',
  ELITE: 'Elite',
  // Kampfbildschirm
  FIGHT_TITLE: 'KAMPFMODUS',
  FIGHT_MONSTERS_LEFT: 'Monster übrig:',
  FIGHT_YOUR_TURN: 'DEIN ZUG',
  FIGHT_ENEMY_TURN: 'GEGNER AM ZUG',
  FIGHT_REACT: 'REAGIEREN!',
  PLAYER_NAME: 'Agent Falk',
  STAT_HP: 'Leben',
  STAT_STRESS: 'Stress',
  STAT_ARMOR: 'Schutz',
  STAT_DODGE: 'Ausw.',
  STAT_ACTIONS: 'Aktionen',
  STAT_SKILL: 'Skill',
  STATE_BLEED: 'Blut',
  STATE_SHOCK: 'Schock',
  STATE_CORRODE: 'Korr',
  STATE_BRACED: 'Verschanzt',
  STATE_DISARMED: 'Entwaffnet',
  STATE_STUNNED: 'Betäubt',
  STATE_CHANNEL: 'Ritual!',
  DICE: 'Würfel:',
  ACT_END: 'Runde beenden',
  ACT_END_KEY: 'LEER',
  ACT_DODGE: 'Ausweichen',
  ACT_TAKE: 'Treffer einstecken',
  ACT_NO_DODGE: '(verschanzt)',
  HINT_ARMOR: 'S:',
  HINT_AIM: '+2 W',
  HINT_DICE_VS: 'W gegen',
  HINT_HP: 'LP',
  HINT_ARMOR_HOLDS: 'Rüstung hält',
  CHECK_OK: 'Erfolgreich',
  CHECK_FAIL: 'Gescheitert',
  // Seiten: Hilfe, Charakterwerte, Erfolge
  KEYS_HINT: 'F1 Hilfe F3 Werte F5 Erfolge F7 Ton',
  CLOSE: '> Schließen <',
  HELP_TITLE: 'SPIELANLEITUNG',
  HELP_TEXT:
    'Besiege alle Monster einer Ebene, dann führt der Ausgang tiefer hinab. Ein Sieg heilt die Hälfte der fehlenden Lebenspunkte.\n' +
    'Würfel: Eine 6 wird nachgewürfelt und addiert. Ab 5 Treffer, ab 11 kritisch (ignoriert Schutz).\n' +
    'Kampf: 3 Aktionen je Runde. Zielen +2 Würfel. Gewaltig +3 Würfel, kostet 2. Verschanzen: doppelter Schutz, kein Ausweichen. Entwaffnen schwächt den nächsten Angriff.\n' +
    'Ausweichen kostet 1 Aktion der nächsten Runde; gelingt es, greifst du zurück an.\n' +
    'Bei 10 Stress erhältst du eine Eigenart.\n' +
    'Im Kampf stehen hinter Angriff und Gewaltig der mittlere Schaden und die Trefferchance.',
  STATS_TITLE: 'CHARAKTERWERTE',
  LBL_NAME: 'Name:',
  LBL_LEVEL: 'Ebene:',
  LBL_INCARNATION: 'Inkarnation:',
  LBL_HP: 'Lebenspunkte:',
  LBL_BOOST: 'Boost',
  LBL_STRESS: 'Stress:',
  LBL_ACTIONS: 'Aktionen:',
  LBL_ARMOR: 'Schutz:',
  LBL_CORRODED: '(korrodiert)',
  LBL_SKILL: 'Nahkampf-Skill:',
  LBL_DODGE: 'Ausweichwert:',
  LBL_SPEED: 'Schnelligkeit:',
  LBL_DEX: 'Geschick:',
  LBL_LOGIC: 'Logik:',
  LBL_WILL: 'Willenskraft:',
  LBL_WEAPON: 'Waffe:',
  LBL_SP: 'SP',
  LBL_WOUNDS: 'Wunden',
  LBL_ITEM: 'Item:',
  LBL_EIGENART: 'Eigenart:',
  LBL_STABLE: 'Keine Verhaltensauffälligkeiten (noch stabil).',
  LBL_KILLS: 'Besiegte Monster:',
  ACH_TITLE: 'ERFOLGE',
  ACH_HINT: 'Auf/Ab: blättern',
  SAVE_FAILED: 'Kein Spielstand: Diskette nicht beschreibbar.',
};

// Kampfmeldungen mit Platzhaltern: {e} Gegner, {a}/{b} Zahlen, {i} Gegenstand, {w} Waffe,
// {s} Zustand, {g} Eigenart, {r} Erfolgreich/Gescheitert, {x} Auftritt des Gegners.
// Reihenfolge und Namen müssen zu tests/reference/messages.json passen (wird geprüft).
const messages = {
  ENEMY_DEFEATED: '{e} wurde besiegt!',
  LOOT_ITEM: 'Das Elite-Monster hinterlässt: {i}!',
  LOOT_WEAPON: 'Neue Waffe gefunden: {w}! (SP: {a}, Wunden: {b})',
  MISSION_FAILED: 'Mission gescheitert.',
  ENEMY_APPEARS: '{e} erscheint!',
  ENEMY_INTRO: '{x}',
  ABYSS: 'Du blickst in den Abgrund...',
  CHECK: 'Probe gegen {a}+: {r} (Max: {b})',
  STRESS_GAINED: 'Du erleidest {a} Stress.',
  HORROR: 'VON GRAUEN ERFASST! Dein Verstand bricht.',
  NEW_EIGENART: 'Neue Eigenart: {g}.',
  ENEMY_DODGES: '{e} löst sich auf und der Angriff geht ins Leere!',
  DICE_RESULT: 'Würfel: {a} normal, {b} kritisch.',
  CORRODE_SPLASH: 'Ätzender Schleim spritzt auf deine Rüstung!',
  HIT_ENEMY: 'Treffer! {e} erleidet {a} Schaden.',
  ATTACK_BLOCKED: 'Der Angriff wird abgewehrt!',
  START_ATTACK: 'Du startest einen Angriff.',
  START_AIMED_ATTACK: 'Du startest einen gezielten Angriff.',
  START_MIGHTY: 'Du holst zu einem gewaltigen Schlag aus!',
  TRY_DISARM: 'Du versuchst zu entwaffnen.',
  DISARM_OK: 'Erfolg! {e} ist entwaffnet.',
  DISARM_FAIL: 'Entwaffnen gescheitert!',
  AIM: 'Du zielst... (+{a} Würfel).',
  BRACE: 'Du verschanzt dich! Dein Schutz ist bis zur nächsten Runde verdoppelt.',
  USE_ITEM: 'Du benutzt {i}.',
  ADRENALINE: 'Ein Schuss Adrenalin! Du erhältst temporäre Lebenspunkte.',
  RITUAL_INTERRUPTED: 'Das Ritual von {e} wird unterbrochen!',
  STUN_FLASH: 'Ein greller Blitz! {e} ist für eine Runde betäubt.',
  END_TURN: 'Du beendest deine Runde.',
  DANGER_REACT: 'Gefahr! {a} Treffer! Reagieren?',
  ENEMY_ACTION: '{e} Aktion {a}/{b}',
  ENEMY_DISARMED_WEAK: '{e} ist entwaffnet und greift schwach an!',
  ENEMY_ATTACKS: '{e} greift an! ({a} normal, {b} kritisch)',
  ATTACK_MISSES: 'Der Angriff verfehlt!',
  ENEMY_IS_STUNNED: '{e} ist betäubt!',
  CHANNEL_RELEASE: '{e} entfesselt die kanalisierte Energie!',
  ENEMY_ATTACKS_MIGHTY: '{e} greift mächtig an! ({a} normal, {b} kritisch)',
  RITUAL_BEGINS: '{e} beginnt ein finsteres Ritual...',
  ARMOR_PIERCED: 'Der Angriff des {e} durchdringt deine Rüstung!',
  BRACED_ABSORBS: 'Deine verschanzte Position absorbiert einen Teil des Angriffs!',
  ARMOR_BLOCKS: 'Deine Rüstung blockt den Angriff!',
  IDDQD_HIT: 'IDDQD - der Treffer ({a} Schaden) prallt wirkungslos an dir ab.',
  INFECT_TOUCH: 'Die Berührung von {e} schwächt dich!',
  STATUS_NOW: 'Du bist nun {s}!',
  DAMAGE_TAKEN: 'Du erleidest {a} Schaden.',
  LIFESTEAL: '{e} heilt sich um {a} Leben!',
  TRY_DODGE: 'Du versuchst auszuweichen...',
  DODGE_OK: 'Erfolgreich ausgewichen!',
  COUNTER: 'Du nutzt die Gelegenheit für einen Gegenangriff!',
  COUNTER_HIT: 'Dein Gegenangriff trifft! {e} erleidet {a} Schaden.',
  COUNTER_BLOCKED: 'Dein Gegenangriff wird abgewehrt.',
  DODGE_FAIL: 'Ausweichen fehlgeschlagen!',
  IDDQD_BLEED: 'IDDQD - die Blutung kann dir nichts anhaben.',
  BLEED_LOSS: 'Du verlierst {a} Leben durch Blutung.',
  ARMOR_CORRODED: 'Deine Rüstung ist korrodiert!',
  YOUR_TURN: 'Du bist am Zug.',
};
{
  const ref = JSON.parse(readFileSync(new URL('../tests/reference/messages.json', import.meta.url), 'utf8')).map((m) => m.name);
  const mine = Object.keys(messages);
  if (ref.length !== mine.length || ref.some((n, i) => n !== mine[i])) throw new Error('Kampfmeldungen passen nicht zu tests/reference/messages.json');
}

const lists = {
  MESSAGE: Object.values(messages),
  ENEMY_INTRO: [
    'Ein aufgeblähter Leichnam torkelt auf dich zu, eine ansteckende Aura umgibt ihn.',
    'Der Geruch von Weihrauch und Wahnsinn hängt in der Luft...',
    'Eine kalte Präsenz manifestiert sich vor dir.',
    'Eine blubbernde, amorphe Masse quillt aus einem Riss.',
    'Etwas huscht knapp außerhalb deines Sichtfeldes. Eine kauernde Gestalt löst sich aus den Schatten!',
    'Eine bleiche Gestalt mit hungrigen Augen stürzt sich auf dich, ihre Zähne entblößt!',
  ],
  ENEMY_WEAPON: ['Faulige Klauen', 'Ritualdolch', 'Eiskalte Berührung', 'Säure-Pseudopoden', 'Dimensions-Klinge', 'Vampirbiss'],
  // Index wie STATUS_* in src/core/combat.h
  STATUS: ['', 'BLUTEND', 'GESCHOCKT', 'KORRODIERT'],
  // Index wie ACT_* in src/core/engine.h
  ACTION: ['Angriff', 'Gewaltig', 'Entwaffnen', 'Zielen', 'Verschanzen', 'Item'],
  ENEMY: ['Verseuchter Leichnam', 'Kultisten-Zelot', 'Gespenst', 'Ätzende Ausgeburt', 'Phasen-Kriecher', 'Vampir-Adel'],
  WEAPON: ['Kampfmesser', 'Machete', 'Feuerwehraxt', 'Streitkolben', 'Brechstange'],
  ITEM: ['Adrenalinspritze', 'Blendgranate'],
  EIGENART: ['Paranoia', 'Jähzorn', 'Rastlosigkeit'],
  ACHIEVEMENT_NAME: [
    'Erste Schritte im Wahnsinn', 'Tiefer in den Abgrund', 'Herz der Finsternis', 'Wiedergeboren', 'Gezeichnet', 'Unberührbar',
    'Jäger der Jäger', 'Overkill', 'Ritualbrecher', 'Exorzist', 'Kammerjäger', 'Archivar des Grauens', 'Glück im Unglück', 'DOOMed', 'Wand-Umarmer',
  ],
  ACHIEVEMENT_DESC: [
    'Erreiche Ebene 2.', 'Erreiche Ebene 5.', 'Erreiche Ebene 10.', 'Starte deine erste Inkarnation.', "Erleide deine erste 'Eigenart'.",
    'Gewinne einen Kampf, ohne Schaden zu erleiden.', 'Besiege deinen ersten Elite-Gegner.', "Besiege einen Gegner mit einem 'Gewaltig'-Angriff.",
    'Unterbrich einen kanalisierenden Kultisten.', 'Weiche einem Gespenst aus und besiege es.', 'Besiege jeden Standard-Gegnertyp.',
    'Finde alle Tagebucheinträge einer Ebene.', 'Überlebe eine Falle durch Ausweichen.', 'Benutze einen Cheat-Code (IDDQD oder Konami-Code).',
    'Laufe 50-mal gegen eine Wand.',
  ],
  EIGENART_DESC: [
    'Du bist übervorsichtig. (+2 Ausweichen, -1 Nahkampfskill)',
    'Dein Zorn macht dich stark, aber unvorsichtig. (+1 Wunde bei allen Angriffen, -1 Schutz)',
    'Du kannst nicht stillhalten. (+1 Max. Aktion, -2 Lebenspunkte)',
  ],
  // Index wie AMBIENT_* in src/core/run.h (0 und 1 sind Geräusche)
  AMBIENT: [
    '', '',
    '"Ein eiskalter Lufthauch streicht dir durchs Haar. Du bist nicht allein."',
    '"Für einen Moment riecht es nach Ozon und altem Blut."',
    '"Aus den Augenwinkeln siehst du eine Bewegung... aber da ist nichts."',
    '"Ein leises Flüstern scheint von den Wänden selbst zu kommen."',
    'Degreelessness Mode ON', 'Degreelessness Mode OFF', 'Konami-Code - unverwundbar',
  ],
  // Index = Nummer des Eintrags (1-10), 0 bleibt leer
  JOURNAL_HEAD: ['', '14. März', '28. April', '19. Mai', '20. Mai', '21. Mai', 'Unbekanntes Datum', 'Eintrag 77', 'Reflexion', 'Nahrungsaufnahme', 'Erkenntnis'],
  JOURNAL_TEXT: [
    '',
    'Bruder Alistairs Zirkel ist... verlockend. Sie sprechen von einer tieferen Wahrheit jenseits unserer stumpfen, wissenschaftlichen Realität. Ihre Augen leuchten mit einem fiebrigen Wissen, das ich in den verstaubten Büchern meiner Bibliothek nie fand.',
    'Die Schriften! Unmögliche Geometrien, die den Verstand krümmen. Ich sehe die Muster jetzt überall... Meine Träume sind intensiv, gefüllt mit titanischen Formen im Zwielicht und einem leisen, summenden Gesang.',
    'Schlaf ist ein Luxus für die Blinden. Die Welt da draußen ist eine dünne Fassade! Er, der jenseits der Winkel wartet, flüstert mir nun direkt zu. Seine Stimme ist im Sirren der Lampe, im Rauschen meines eigenen Blutes.',
    'Bruder Alistair lächelt nur und sagt, ich sei fast bereit, die wahre Form der Dinge zu erkennen. Die anderen Mitglieder des Zirkels meiden meinen Blick. Ihre Angst amüsiert mich.',
    'Die Zeit ist eine Illusion. Die Wände meines Zimmers atmen. Ihre Ecken sind nicht mehr rechtwinklig. Sie sind Tore! Das Zeremonienmesser liegt bereit, seine Klinge singt mir das süße Lied der Befreiung. Es ist kein Opfer. Es ist eine Metamorphose.',
    'Das Fleisch ist schwach. Ich habe Teile von mir durch glänzendes Metall und summende Kabel ersetzt. Die Schmerzen sind exquisit, ein Beweis für meine Transformation. Ich höre die Harmonien des Nexus jetzt klarer als je zuvor.',
    "Sie nennen es 'Monster'. Ich nenne sie 'Boten'. Ihre verdrehten Formen sind eine höhere Sprache, ihre Schreie eine Symphonie der Offenbarung. Ich habe heute einem die Hand geschüttelt. Es fühlte sich an wie Zuhause.",
    'Die Geometrie dieses Ortes ist falsch, aber nur für ungeschulte Augen. Für mich entfaltet sie sich in perfekter, schrecklicher Harmonie. Die Wände sind nicht aus Stein, sondern aus erstarrten Schreien. Ich habe gelernt, ihnen zuzuhören.',
    "Ich ernähre mich nicht mehr von gewöhnlicher Speise. Das rohe, pulsierende Gewebe, das ich von den 'Wächter' schneide, nährt meinen Geist. Jeder Bissen bringt mich der endgültigen Vereinigung näher.",
    'Die Realität blutet an den Rändern. Farben schmecken, Geräusche haben Textur. Bruder Alistair wäre so stolz. Er war nur ein Vorläufer. Ich am derjenige, der die Tür ganz aufstoßen wird.',
  ],
};

// --- Zeichen → Bildschirmcode ------------------------------------------------------------
const SPECIAL = { 'ä': 27, 'ö': 28, 'ü': 29, 'ß': 30, 'Ä': 31, 'Ö': 91, 'Ü': 92, '@': 0, '\n': 0xfe };
const PLACEHOLDER = { e: 0xf0, a: 0xf1, b: 0xf2, i: 0xf3, w: 0xf4, s: 0xf5, g: 0xf6, r: 0xf7, x: 0xf8 };
const encode = (text) => {
  const out = [];
  const chars = [...text];
  for (let k = 0; k < chars.length; k++) {
    const ch = chars[k];
    if (ch === '{' && chars[k + 2] === '}' && chars[k + 1] in PLACEHOLDER) {
      out.push(PLACEHOLDER[chars[k + 1]]);
      k += 2;
      continue;
    }
    const c = ch.charCodeAt(0);
    if (ch in SPECIAL) out.push(SPECIAL[ch]);
    else if (ch >= 'a' && ch <= 'z') out.push(c - 96);
    else if (ch >= 'A' && ch <= 'Z') out.push(c);
    else if (c >= 32 && c <= 63) out.push(c);
    else throw new Error(`Zeichen nicht im Zeichensatz: "${ch}" in "${text}"`);
  }
  out.push(0xff);
  return out;
};
const bytes = (text) => encode(text).map((b) => `0x${b.toString(16).padStart(2, '0')}`).join(',');

let h = `// ERZEUGT von tools/gen-texts.mjs – nicht von Hand ändern.
// Texte als Bildschirmcodes. TXT_END beendet einen Text, TXT_NEWLINE ist ein Zeilenumbruch.
#ifndef TEXTS_H
#define TEXTS_H

#include "../core/types.h"

#define TXT_END 0xff
#define TXT_NEWLINE 0xfe
// Platzhalter in Kampfmeldungen (txt_message)
#define TXT_ENEMY 0xf0
#define TXT_ARG_A 0xf1
#define TXT_ARG_B 0xf2
#define TXT_ITEM 0xf3
#define TXT_WEAPON 0xf4
#define TXT_STATUS 0xf5
#define TXT_EIGENART 0xf6
#define TXT_RESULT 0xf7
#define TXT_INTRO 0xf8

`;
let c = `// ERZEUGT von tools/gen-texts.mjs – nicht von Hand ändern.
#include "texts.h"

`;
let total = 0;
for (const [name, text] of Object.entries(single)) {
  h += `extern const u8 txt_${name.toLowerCase()}[];\n`;
  c += `// ${text.replace(/\n+/g, ' / ')}\nconst u8 txt_${name.toLowerCase()}[] = {${bytes(text)}};\n`;
  total += encode(text).length;
}
for (const [name, items] of Object.entries(lists)) {
  const n = name.toLowerCase();
  h += `extern const u8 * const txt_${n}[${items.length}];\n`;
  items.forEach((text, i) => { c += `static const u8 ${n}_${i}[] = {${bytes(text)}};\n`; total += encode(text).length; });
  c += `const u8 * const txt_${n}[${items.length}] = {${items.map((_, i) => `${n}_${i}`).join(', ')}};\n`;
}
h += `\n#pragma compile("texts.c")\n\n#endif\n`;
writeFileSync(new URL('../src/ui/texts.h', import.meta.url), h);
writeFileSync(new URL('../src/ui/texts.c', import.meta.url), c);
console.log(`Texte: ${total} Bytes`);
