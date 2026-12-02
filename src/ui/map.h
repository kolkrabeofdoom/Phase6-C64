// Kartenansicht: Labyrinth mit Nebel, Statuszeilen, Meldungszeile.
#ifndef MAP_H
#define MAP_H

#include "../core/types.h"

#define MAP_LEFT 4      // 31 Spalten mittig auf 40
#define HUD_TOP 21
#define MESSAGE_TOP 23  // zwei Zeilen für Meldungen

void map_draw(void);
void hud_draw(void);
// Meldung in den unteren zwei Zeilen (bleibt, bis sie ersetzt oder gelöscht wird)
void message_show(const u8 * text, u8 color);
void message_clear(void);

#pragma compile("map.c")

#endif
