// Der Bot aus den Tests des Browserspiels (tests/runDriver.ts dort): per Breitensuche zum
// nächsten Monster, sind alle besiegt zum Ausgang. Dient den Prüfläufen und dem Vorführmodus.
#ifndef BOT_H
#define BOT_H

#include "types.h"

// Nächster Schritt (DIR_*) oder 255, wenn es keinen gibt.
u8 bot_next_dir(void);

#pragma compile("bot.c")

#endif
