#include "storage.h"
#include "sound.h"
#include "../core/combat.h"
#include <c64/kernalio.h>

SaveData save;
bool save_works = true;

// Datei auf der Diskette: Kennung, Version, Daten, Prüfsumme
#define FILE_SIZE 9
#define FILE_NUM 2
#define CMD_NUM 15

static u8 buffer[FILE_SIZE];

// Zuletzt benutztes Laufwerk (das, von dem geladen wurde), sonst 8
static u8 device(void)
{
	u8 d = *(u8 *)0xba;
	return d >= 8 && d <= 15 ? d : 8;
}

static u8 checksum(void)
{
	u8 sum = 0x5a;
	for (u8 i = 0; i < FILE_SIZE - 1; i++)
		sum = (sum << 1 | sum >> 7) ^ buffer[i];
	return sum;
}

void save_load(void)
{
	save.incarnations = 0;
	save.kill_bonus = 0;
	save.achievements = 0;
	save.defeated_types = 0;
#ifndef DEMO
	krnio_setnam("P6SAVE,S,R");
	if (!krnio_open(FILE_NUM, device(), 2))
	{
		// kein Laufwerk
		save_works = false;
		return;
	}
	int n = krnio_read(FILE_NUM, (char *)buffer, FILE_SIZE);
	krnio_close(FILE_NUM);
	if (n == FILE_SIZE && buffer[0] == 'P' && buffer[1] == '6' && buffer[2] == 1 && buffer[FILE_SIZE - 1] == checksum())
	{
		save.incarnations = buffer[3];
		save.kill_bonus = buffer[4];
		save.achievements = buffer[5] | ((u16)buffer[6] << 8);
		save.defeated_types = buffer[7];
	}
#endif
}

static void save_write(void);

// Geändert, aber noch nicht auf der Diskette
static bool dirty;

void save_flush(void)
{
	if (!dirty)
		return;
	dirty = false;
#ifndef DEMO
	if (!save_works)
		return;
	// Während das Laufwerk arbeitet, kommt der Ton-Interrupt nur unregelmäßig zum Zug:
	// Die Musik schweigt so lange, statt auf einem Ton hängen zu bleiben.
	snd_pause(true);
	save_write();
	snd_pause(false);
#endif
}

static void save_write(void)
{
#ifndef DEMO
	buffer[0] = 'P';
	buffer[1] = '6';
	buffer[2] = 1;
	buffer[3] = save.incarnations;
	buffer[4] = save.kill_bonus;
	buffer[5] = (u8)(save.achievements & 0xff);
	buffer[6] = (u8)(save.achievements >> 8);
	buffer[7] = save.defeated_types;
	buffer[FILE_SIZE - 1] = checksum();

	u8 d = device();
	// alte Datei löschen (Überschreiben mit "@" ist auf der 1541 unzuverlässig)
	krnio_setnam("S0:P6SAVE");
	if (!krnio_open(CMD_NUM, d, 15))
	{
		save_works = false;
		return;
	}
	krnio_close(CMD_NUM);

	krnio_setnam("P6SAVE,S,W");
	if (!krnio_open(FILE_NUM, d, 2))
	{
		save_works = false;
		return;
	}
	if (krnio_write(FILE_NUM, (char *)buffer, FILE_SIZE) != FILE_SIZE)
		save_works = false;
	krnio_close(FILE_NUM);
#endif
}

bool save_has(u8 achievement)
{
	return (save.achievements & ((u16)1 << achievement)) != 0;
}

bool save_unlock(u8 achievement)
{
	if (save_has(achievement))
		return false;
	save.achievements |= (u16)1 << achievement;
	dirty = true;
	return true;
}

bool save_defeated(u8 enemy_type)
{
	u8 bit = 1 << enemy_type;
	if (!(save.defeated_types & bit))
	{
		save.defeated_types |= bit;
		dirty = true;
	}
	return save.defeated_types == (1 << ENEMY_TYPE_COUNT) - 1;
}

void save_death(u16 kills)
{
	if (save.incarnations < 255)
		save.incarnations++;
	save.kill_bonus = kills > 200 ? 200 : (u8)kills;
	dirty = true;
}
