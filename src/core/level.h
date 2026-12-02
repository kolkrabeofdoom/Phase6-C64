// Ebenen-Aufbau, Sicht und Monsterbewegung – entspricht src/rules/level.ts und
// src/systems/Maze.ts des Browserspiels. Die Reihenfolge der Zufallswürfe
// (Labyrinth → Monster → Tagebuch → Fallen) ist Teil des Regelwerks.
#ifndef LEVEL_H
#define LEVEL_H

#include "types.h"

#define MAZE_WIDTH 31
#define MAZE_HEIGHT 21
#define START_X 1
#define START_Y 1
#define EXIT_X (MAZE_WIDTH - 2)
#define EXIT_Y (MAZE_HEIGHT - 2)
#define SPAWN_ATTEMPTS 200

// Eine Zelle: Wand und Nebel in einem Byte
#define CELL_WALL 0x01
#define CELL_REVEALED 0x02  // schon einmal gesehen
#define CELL_VISIBLE 0x04   // gerade im Blick
extern u8 cells[MAZE_HEIGHT][MAZE_WIDTH];

// Das Original kennt keine Obergrenze; auf dem C64 sind die Listen fest dimensioniert.
// Sie reichen bis Ebene 100 (125 Monster, 101 Fallen) – mehr freie Felder hat das Labyrinth kaum.
#define MAX_MONSTERS 125
#define MAX_TRAPS 101
#define MAX_JOURNALS 5

typedef struct {
	u8 x, y;
	u8 type;
	bool is_elite;
} MapMonster;

typedef struct {
	u8 x, y;
	u8 id;  // 1–10, Nummer des Tagebucheintrags
} MapJournal;

typedef struct {
	u8 x, y;
	bool triggered;
} MapTrap;

extern MapMonster monsters[MAX_MONSTERS];
extern u8 monster_total;
extern MapJournal journals[MAX_JOURNALS];
extern u8 journal_total;
extern MapTrap traps[MAX_TRAPS];
extern u8 trap_total;

// Baut eine komplette Ebene auf (Sicht vom Startfeld inklusive).
void level_generate(u8 level);

// Sicht neu berechnen: Radius 4, Wände blockieren.
void level_update_fog(u8 px, u8 py);

// Monster bewegen sich nach jedem Spielerschritt: Sichtbare gehen einen Schritt auf den
// Spieler zu (größere Achse zuerst), unsichtbare wandern mit 25 % Chance zufällig.
void level_move_monsters(u8 px, u8 py);

#pragma compile("level.c")

#endif
