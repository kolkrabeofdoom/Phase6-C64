#include "bot.h"
#include "run.h"

static const i8 dx[4] = {0, 0, -1, 1};
static const i8 dy[4] = {-1, 1, 0, 0};

#define CELLS (MAZE_WIDTH * MAZE_HEIGHT)
static u8 first_step[MAZE_HEIGHT][MAZE_WIDTH];  // 0 = unbesucht, sonst Richtung + 1 (5 = Start)
static u8 goal[MAZE_HEIGHT][MAZE_WIDTH];
static u8 queue_x[CELLS], queue_y[CELLS];

u8 bot_next_dir(void)
{
	for (u8 y = 0; y < MAZE_HEIGHT; y++)
		for (u8 x = 0; x < MAZE_WIDTH; x++)
		{
			first_step[y][x] = 0;
			goal[y][x] = 0;
		}
	if (monster_total)
		for (u8 i = 0; i < monster_total; i++)
			goal[monsters[i].y][monsters[i].x] = 1;
	else
		goal[EXIT_Y][EXIT_X] = 1;

	u16 head = 0, tail = 0;
	queue_x[0] = run.player.x;
	queue_y[0] = run.player.y;
	tail = 1;
	first_step[run.player.y][run.player.x] = 5;
	while (head < tail)
	{
		u8 x = queue_x[head], y = queue_y[head];
		head++;
		for (u8 d = 0; d < 4; d++)
		{
			i8 nx = (i8)x + dx[d], ny = (i8)y + dy[d];
			if (nx < 0 || nx >= MAZE_WIDTH || ny < 0 || ny >= MAZE_HEIGHT)
				continue;
			if (first_step[ny][nx] || (cells[ny][nx] & CELL_WALL))
				continue;
			u8 from = first_step[y][x];
			first_step[ny][nx] = from == 5 ? d + 1 : from;
			if (goal[ny][nx])
				return first_step[ny][nx] - 1;
			queue_x[tail] = nx;
			queue_y[tail] = ny;
			tail++;
		}
	}
	// Ziel steht auf dem eigenen Feld: einen Schritt zur Seite gehen
	for (u8 d = 0; d < 4; d++)
	{
		i8 nx = (i8)run.player.x + dx[d], ny = (i8)run.player.y + dy[d];
		if (nx >= 0 && nx < MAZE_WIDTH && ny >= 0 && ny < MAZE_HEIGHT && !(cells[ny][nx] & CELL_WALL))
			return d;
	}
	return 255;
}
