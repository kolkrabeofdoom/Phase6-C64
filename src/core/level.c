#include "level.h"
#include "rng.h"
#include "tables.h"

u8 cells[MAZE_HEIGHT][MAZE_WIDTH];

MapMonster monsters[MAX_MONSTERS];
u8 monster_total;
MapJournal journals[MAX_JOURNALS];
u8 journal_total;
MapTrap traps[MAX_TRAPS];
u8 trap_total;

// ---------------------------------------------------------------------------
// Labyrinth (Tiefensuche mit eigenem Stapel)
// ---------------------------------------------------------------------------

#define ROOMS (((MAZE_WIDTH - 1) / 2) * ((MAZE_HEIGHT - 1) / 2))

static u8 stack_x[ROOMS];
static u8 stack_y[ROOMS];

static const i8 dir_x[4] = {0, 1, 0, -1};
static const i8 dir_y[4] = {-1, 0, 1, 0};

static void generate_maze(void)
{
	for (u8 y = 0; y < MAZE_HEIGHT; y++)
		for (u8 x = 0; x < MAZE_WIDTH; x++)
			cells[y][x] = CELL_WALL;

	u8 depth = 0;
	cells[START_Y][START_X] = 0;
	stack_x[0] = START_X;
	stack_y[0] = START_Y;
	depth = 1;

	while (depth > 0)
	{
		u8 cx = stack_x[depth - 1];
		u8 cy = stack_y[depth - 1];

		// noch nicht besuchte Nachbarräume (zwei Felder entfernt), Reihenfolge: oben, rechts, unten, links
		u8 found[4];
		u8 n = 0;
		for (u8 d = 0; d < 4; d++)
		{
			i8 nx = (i8)cx + 2 * dir_x[d];
			i8 ny = (i8)cy + 2 * dir_y[d];
			if (nx > 0 && nx < MAZE_WIDTH - 1 && ny > 0 && ny < MAZE_HEIGHT - 1 && (cells[ny][nx] & CELL_WALL))
				found[n++] = d;
		}

		if (n > 0)
		{
			u8 d = found[rng_int(n)];
			cells[cy + dir_y[d]][cx + dir_x[d]] = 0;
			cx += 2 * dir_x[d];
			cy += 2 * dir_y[d];
			cells[cy][cx] = 0;
			stack_x[depth] = cx;
			stack_y[depth] = cy;
			depth++;
		}
		else
			depth--;
	}
}

// ---------------------------------------------------------------------------
// Sicht
// ---------------------------------------------------------------------------

static void cast_rays(const i8 * ray, u8 px, u8 py)
{
	while (*ray != RAY_STOP)
	{
		bool blocked = false;
		while (*ray != RAY_END)
		{
			if (!blocked)
			{
				i8 x = (i8)px + ray[0];
				i8 y = (i8)py + ray[1];
				if (x < 0 || x >= MAZE_WIDTH || y < 0 || y >= MAZE_HEIGHT)
					blocked = true;
				else
				{
					u8 c = cells[y][x];
					cells[y][x] = c | CELL_VISIBLE | CELL_REVEALED;
					if (c & CELL_WALL)
						blocked = true;
				}
			}
			ray += 2;
		}
		ray++;
	}
}

void level_update_fog(u8 px, u8 py)
{
	for (u8 y = 0; y < MAZE_HEIGHT; y++)
		for (u8 x = 0; x < MAZE_WIDTH; x++)
			cells[y][x] &= ~CELL_VISIBLE;

	cast_rays(rays_common, px, py);
	u8 band = 0;
	while (px > ray_band_to[band])
		band++;
	cast_rays(rays_band[band], px, py);
}

// ---------------------------------------------------------------------------
// Ebene
// ---------------------------------------------------------------------------

enum { SPAWN_MONSTER, SPAWN_JOURNAL, SPAWN_TRAP };

static u8 spawn_x, spawn_y;

static u8 distance(u8 a, u8 b)
{
	return a > b ? a - b : b - a;
}

static bool spawn_accept(u8 kind, u8 x, u8 y)
{
	switch (kind)
	{
	case SPAWN_MONSTER:
		return !(distance(x, START_X) < 5 && distance(y, START_Y) < 5);
	case SPAWN_JOURNAL:
		// nie nahe am Start, nie auf dem Ausgang, nie zwei auf einem Feld
		if (distance(x, START_X) < 8 && distance(y, START_Y) < 8)
			return false;
		if (x == EXIT_X && y == EXIT_Y)
			return false;
		for (u8 i = 0; i < journal_total; i++)
			if (journals[i].x == x && journals[i].y == y)
				return false;
		return true;
	default:
		// Fallen: nie auf Start oder Ausgang, nie zwei auf einem Feld
		if ((x == START_X && y == START_Y) || (x == EXIT_X && y == EXIT_Y))
			return false;
		for (u8 i = 0; i < trap_total; i++)
			if (traps[i].x == x && traps[i].y == y)
				return false;
		return true;
	}
}

// Sucht ein zufälliges freies Feld (max. 200 Versuche). Ergebnis in spawn_x/spawn_y.
static bool find_spawn(u8 kind)
{
	for (u8 attempts = 0; attempts < SPAWN_ATTEMPTS; attempts++)
	{
		u8 x = rng_int(MAZE_WIDTH - 2) + 1;
		u8 y = rng_int(MAZE_HEIGHT - 2) + 1;
		if (!(cells[y][x] & CELL_WALL) && spawn_accept(kind, x, y))
		{
			spawn_x = x;
			spawn_y = y;
			return true;
		}
	}
	return false;
}

void level_generate(u8 level)
{
	generate_maze();
	level_update_fog(START_X, START_Y);

	// Monster
	u8 count = monster_count[level > MAX_LEVEL ? MAX_LEVEL : level];
	monster_total = 0;
	for (u8 i = 0; i < count; i++)
	{
		if (find_spawn(SPAWN_MONSTER))
		{
			MapMonster * m = &monsters[monster_total++];
			m->x = spawn_x;
			m->y = spawn_y;
			m->type = rng_int(6);
			// Der Zufallswert wird immer gezogen, auch wenn die Chance bei 100 % liegt
			u32 r = rng_next();
			m->is_elite = level >= ELITE_ALWAYS_FROM_LEVEL || r < elite_chance[level];
		}
	}

	// Tagebuch: Ebene 1 die Einträge 1–5, danach 6–10 in gemischter Reihenfolge
	u8 ids[MAX_JOURNALS];
	if (level > 1)
	{
		for (u8 i = 0; i < MAX_JOURNALS; i++)
			ids[i] = 6 + i;
		for (u8 i = MAX_JOURNALS - 1; i > 0; i--)
		{
			u8 j = rng_int(i + 1);
			u8 t = ids[i];
			ids[i] = ids[j];
			ids[j] = t;
		}
	}
	else
	{
		for (u8 i = 0; i < MAX_JOURNALS; i++)
			ids[i] = 1 + i;
	}
	journal_total = 0;
	for (u8 i = 0; i < MAX_JOURNALS; i++)
	{
		if (find_spawn(SPAWN_JOURNAL))
		{
			MapJournal * j = &journals[journal_total++];
			j->x = spawn_x;
			j->y = spawn_y;
			j->id = ids[i];
		}
	}

	// Fallen
	u8 trap_count = level >= MAX_TRAPS ? MAX_TRAPS : level + 1;
	trap_total = 0;
	for (u8 i = 0; i < trap_count; i++)
	{
		if (find_spawn(SPAWN_TRAP))
		{
			traps[trap_total].x = spawn_x;
			traps[trap_total].y = spawn_y;
			traps[trap_total].triggered = false;
			trap_total++;
		}
	}
}

// ---------------------------------------------------------------------------
// Monsterbewegung
// ---------------------------------------------------------------------------

void level_move_monsters(u8 px, u8 py)
{
	for (u8 i = 0; i < monster_total; i++)
	{
		MapMonster * m = &monsters[i];
		i8 nx = m->x;
		i8 ny = m->y;
		if (cells[m->y][m->x] & CELL_VISIBLE)
		{
			i8 dx = (i8)px - (i8)m->x;
			i8 dy = (i8)py - (i8)m->y;
			u8 ax = dx < 0 ? -dx : dx;
			u8 ay = dy < 0 ? -dy : dy;
			if (ax > ay)
				nx += dx > 0 ? 1 : -1;
			else if (dy != 0)
				ny += dy > 0 ? 1 : -1;
		}
		else if (rng_chance(CHANCE_WANDER))
		{
			u8 d = rng_int(4);
			nx += dir_x[d];
			ny += dir_y[d];
		}
		else
			continue;

		if (nx >= 0 && nx < MAZE_WIDTH && ny >= 0 && ny < MAZE_HEIGHT && !(cells[ny][nx] & CELL_WALL))
		{
			m->x = nx;
			m->y = ny;
		}
	}
}
