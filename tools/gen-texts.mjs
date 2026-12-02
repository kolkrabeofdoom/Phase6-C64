// Erzeugt src/ui/texts.c und src/ui/texts.h: alle Texte als C64-Bildschirmcodes
// (Zeichensatz Klein-/Großschrift mit eigenen Umlauten, siehe src/ui/screen.c).
// Aufruf: node tools/gen-texts.mjs      Wortlaut wie im Browserspiel.
import { writeFileSync } from 'node:fs';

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
  COMBAT_TITLE: 'KAMPF',
  COMBAT_STUB: 'Der Kampfbildschirm folgt im nächsten Schritt. Bis dahin gilt der Kampf als gewonnen.',
  ELITE: 'Elite',
};

const lists = {
  ENEMY: ['Verseuchter Leichnam', 'Kultisten-Zelot', 'Gespenst', 'Ätzende Ausgeburt', 'Phasen-Kriecher', 'Vampir-Adel'],
  WEAPON: ['Kampfmesser', 'Machete', 'Feuerwehraxt', 'Streitkolben', 'Brechstange'],
  ITEM: ['Adrenalinspritze', 'Blendgranate'],
  EIGENART: ['Paranoia', 'Jähzorn', 'Rastlosigkeit'],
  ACHIEVEMENT_NAME: [
    'Erste Schritte im Wahnsinn', 'Tiefer in den Abgrund', 'Herz der Finsternis', 'Wiedergeboren', 'Gezeichnet', 'Unberührbar',
    'Jäger der Jäger', 'Overkill', 'Ritualbrecher', 'Exorzist', 'Kammerjäger', 'Archivar des Grauens', 'Glück im Unglück', 'DOOMed', 'Wand-Umarmer',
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
const encode = (text) => {
  const out = [];
  for (const ch of text) {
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

`;
let c = `// ERZEUGT von tools/gen-texts.mjs – nicht von Hand ändern.
#include "texts.h"

`;
let total = 0;
for (const [name, text] of Object.entries(single)) {
  h += `extern const u8 txt_${name.toLowerCase()}[];\n`;
  c += `// ${text}\nconst u8 txt_${name.toLowerCase()}[] = {${bytes(text)}};\n`;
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
