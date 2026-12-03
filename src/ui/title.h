// Titelbild: Mehrfarben-Bitmap in den Zeilen 0–20, darunter drei Textzeilen (22–24).
#ifndef TITLE_H
#define TITLE_H

#include "../core/types.h"

// Einmal ganz am Anfang von main aufrufen: packt das Bild aus. Erst danach darf der Speicher von
// title_blob als Arbeitsspeicher benutzt werden (Kartenpuffer, Textpuffer).
void title_init(void);
// Bild einblenden: leert den Bildschirm und setzt die Farben. Die Textzeilen ab TITLE_TEXT_ROW
// beschreibt danach der Aufrufer.
void title_show(void);
// Einmal je Bild aufrufen, solange das Titelbild steht: schaltet oben auf Grafik und in der
// leeren Zeile über dem Text zurück auf den Textmodus. Kehrt im Textmodus zurück.
void title_frame(void);

#define TITLE_TEXT_ROW 22

#pragma compile("title.c")

#endif
