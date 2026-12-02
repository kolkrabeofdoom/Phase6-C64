// Eingabe: Joystick in Port 2, Cursortasten oder H/J/K/L; Feuer, RETURN oder Leertaste bestätigt.
#ifndef INPUT_H
#define INPUT_H

#include "../core/types.h"

enum { IN_NONE, IN_UP, IN_DOWN, IN_LEFT, IN_RIGHT, IN_FIRE, IN_OTHER };

// PETSCII der zuletzt gedrückten Taste (0 = keine); Buchstaben sind 'A'–'Z'
extern u8 input_key;

// Einmal pro Bild aufrufen.
u8 input_poll(void);
void wait_frames(u8 n);
// Wartet die angegebene Zeit; eine Eingabe kürzt die Pause ab.
void wait_ms(u16 ms);
// Wartet auf Feuer/RETURN/Leertaste.
void wait_confirm(void);
// Wartet auf irgendeine Eingabe.
void wait_any(void);
// Cheat-Code IDDQD: true, sobald die fünf Tasten nacheinander gedrückt wurden.
bool cheat_typed(u8 key);
void cheat_reset(void);

// Vorführmodus für automatische Bildschirmtests (-dDEMO): Der Bot aus den Prüfläufen spielt,
// Meldungen bestätigen sich selbst. Mit -dDEMO_STOP=<Nummer> bleibt das Programm stehen,
// sobald das entsprechende Fenster offen ist: 1 Falle, 3 Tagebuch, 4 Sieg, 5 Ebene geschafft,
// 6 Tod, 7 Labyrinth-Ereignis. Im Kampf hält -dDEMO_FIGHT_STEP=<n> nach n Eingaben an.
#ifdef DEMO
#define DEMO_SHIFT 7
extern u8 demo_box;
void demo_halt(void);
#endif

#pragma compile("input.c")

#endif
