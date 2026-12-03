// Bildschirm: eigener Zeichensatz (Klein-/Großschrift mit Umlauten und Spielsymbolen)
// und einfache Ausgaberoutinen. Geschrieben wird direkt in den Bildschirmspeicher.
#ifndef SCREEN_H
#define SCREEN_H

#include "../core/types.h"

// VIC-Bank 3: Zeichensatz und Bildschirm liegen im freien RAM ab $C000
#define CHARSET ((u8 *)0xc000)
#define SCREEN ((u8 *)0xc800)
#define COLORRAM ((u8 *)0xd800)
#define SCREEN_W 40
#define SCREEN_H 25

// Eigene Zeichen (Bildschirmcodes)
enum {
	CH_AE_LOWER = 27, CH_OE_LOWER, CH_UE_LOWER, CH_SZ, CH_AE_UPPER,
	CH_OE_UPPER = 91, CH_UE_UPPER,
	CH_WALL = 96, CH_FLOOR, CH_PLAYER, CH_MONSTER, CH_ELITE, CH_JOURNAL, CH_EXIT, CH_TRAP,
	CH_HLINE, CH_VLINE, CH_CORNER_TL, CH_CORNER_TR, CH_CORNER_BL, CH_CORNER_BR,
	CH_HEART, CH_DIE_FRAME
};

// Farben (wie VCOL_* in c64/vic.h)
enum {
	COL_BLACK, COL_WHITE, COL_RED, COL_CYAN, COL_PURPLE, COL_GREEN, COL_BLUE, COL_YELLOW,
	COL_ORANGE, COL_BROWN, COL_LT_RED, COL_DARK_GREY, COL_MED_GREY, COL_LT_GREEN, COL_LT_BLUE, COL_LT_GREY
};

void scr_init(void);
void scr_clear(void);
void scr_put(u8 x, u8 y, u8 code, u8 color);
void scr_fill(u8 x, u8 y, u8 w, u8 h, u8 code, u8 color);
// Text schreiben; Rückgabe: Spalte hinter dem Text
u8 scr_text(u8 x, u8 y, const u8 * text, u8 color);
u8 scr_number(u8 x, u8 y, u16 value, u8 color);
u8 scr_text_length(const u8 * text);
void scr_text_centered(u8 y, const u8 * text, u8 color);
// Text mit Wortumbruch in eine Spalte der Breite w schreiben; Rückgabe: Anzahl Zeilen
u8 scr_wrap(u8 x, u8 y, u8 w, const u8 * text, u8 color);
// Rahmen mit leerem Inneren
void scr_box(u8 x, u8 y, u8 w, u8 h, u8 color);

// Text aus Bausteinen zusammensetzen (für Sätze mit Zahlen)
// Arbeitsspeicher im gepackten Titelbild: Das Bild wird beim Start einmal ausgepackt
// (title_init), danach ist sein Speicher frei. Aufteilung:
//   0 … 650     Kartenpuffer Zeichen  (map.c)
//   651 … 1301  Kartenpuffer Farben   (map.c)
//   1302 … 1701 Textpuffer
// tools/gen-title.py stellt sicher, dass das gepackte Bild mindestens so groß ist.
extern u8 title_blob[];
#define WORK_MAP_CODE 0
#define WORK_MAP_COLOR 651
#define WORK_TEXT 1302
#define TEXT_BUFFER_SIZE 400
#define text_buffer (title_blob + WORK_TEXT)
void buf_reset(void);
void buf_text(const u8 * text);
void buf_char(u8 code);
void buf_number(u16 value);

#pragma compile("screen.c")

#endif
