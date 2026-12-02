// Ganze Bildschirmseiten: Spielanleitung, Charakterwerte, Erfolge.
#ifndef PAGES_H
#define PAGES_H

#include "../core/types.h"

void page_help(void);
void page_stats(void);
void page_achievements(void);

// Öffnet die Seite zur Funktionstaste (F1/F3/F5). Rückgabe: true, wenn eine Seite gezeigt wurde
// (der Bildschirm ist danach leer und muss neu gezeichnet werden).
bool page_for_key(u8 petscii);

#pragma compile("pages.c")

#endif
