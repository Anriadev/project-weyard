/* Guia de clases: cuales puede tener un personaje y con que Djinn (proyecto GoldenSun3DS).
 *
 * La tabla de clases se lee de la ROM y se elige igual que el juego: los dos elementos mas fuertes
 * dan la familia y, dentro de ella, vale la ultima cuyos niveles se alcanzan.
 * Direcciones: ver docs/RAM_MAP.md.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include "gs-classes.h"
#include "gs-region.h"

#include <string.h>

#define CLASS_SIZE 0x54
#define CLASS_NEEDS 4
#define CLASS_RATES 8
#define CLASS_SPELLS 16
#define MEMBER_SIZE 0xB4
#define MEMBER_POWER 0x92 /* lo que ya tiene de cada elemento sin Djinn */
#define POWER 10 /* lo que suma cada Djinn activo; tambien, un nivel de los que pide la clase */
#define CLASSES_MAX 256

/* En el segundo juego, los objetos que cambian la clase */
#define ITEM_FIRST 443
#define ITEM_LAST 445

static const struct {
	uint32_t classes;
	uint32_t families; /* por elemento mas fuerte y segundo */
	uint32_t members;
	int count;
	int djinnMax; /* los que caben a cada uno cuando se tienen todos */
} games[2] = {
	{ 0x84B1C, 0x88DB8, 0x844EC, 203, 7 },
	{ 0xC15F4, 0xC6604, 0xC0F4C, 244, 9 },
};

static int version = -1;
static const uint8_t* classes;
static const uint8_t* families;
static const uint8_t* members;

static uint32_t _u32(const uint8_t* p) {
	return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t) p[3] << 24);
}

void gsClassesLoadGame(int game, const uint8_t* rom, size_t romSize) {
	version = -1;
	if (game < 1 || game > 2 || gsRegion(rom) < 0 || romSize < 0x100000) {
		return;
	}
	classes = &rom[gsRegionData(rom, game, games[game - 1].classes)];
	families = &rom[gsRegionData(rom, game, games[game - 1].families)];
	members = &rom[gsRegionData(rom, game, games[game - 1].members)];
	/* Isaac, 54 de Venus; la clase 1 es de la familia 1 y pide 5 de Venus */
	if (members[MEMBER_POWER] == 54 && _u32(&classes[CLASS_SIZE]) == 1 && classes[CLASS_SIZE + CLASS_NEEDS] == 5 && _u32(families) == 1) {
		version = game - 1;
	}
}

unsigned gsClassesItem(const uint16_t* items, int count) {
	int i;
	for (i = 0; version == 1 && i < count; ++i) {
		unsigned id = items[i] & 0x1FF;
		if ((items[i] & 0x200) && id >= ITEM_FIRST && id <= ITEM_LAST) {
			return id;
		}
	}
	return 0;
}

int gsClassesPick(int member, const uint8_t djinn[4], unsigned item) {
	int power[4];
	int first = 0, second = -1;
	int i, j;
	if (version < 0 || member < 0 || member > 7) {
		return 0;
	}
	if (version == 0 && member == 5) {
		return 202; /* Nadia, en el prologo */
	}
	for (i = 0; i < 4; ++i) {
		power[i] = djinn[i] * POWER + members[member * MEMBER_SIZE + MEMBER_POWER + i];
		if (power[i] > power[first]) {
			first = i;
		}
	}
	for (i = 0; i < 4; ++i) {
		if (i != first && (second < 0 || power[i] > power[second])) {
			second = i;
		}
	}
	if (power[second] < POWER) {
		second = first;
	}
	uint32_t family = _u32(&families[(first * 4 + second) * 4]);
	if (version == 1) {
		/* Nadia y Piers tienen las suyas */
		if (family == 2 && member == 5) {
			family = 13;
		} else if (family == 6 && member == 7) {
			family = 14;
		}
		if (item >= ITEM_FIRST && item <= ITEM_LAST) {
			family = 15 + item - ITEM_FIRST;
		}
	}
	for (i = games[version].count - 1; i > 0; --i) {
		const uint8_t* p = &classes[i * CLASS_SIZE];
		if (_u32(p) != family) {
			continue;
		}
		for (j = 0; j < 4 && power[j] >= p[CLASS_NEEDS + j] * POWER; ++j) {
		}
		if (j == 4) {
			return i;
		}
	}
	return 0;
}

int gsClassesList(int member, unsigned item, struct GsClassOption options[GS_CLASS_OPTIONS]) {
	/* Se prueban todos los repartos: son 715 como mucho, y solo al cambiar de personaje */
	uint8_t best[CLASSES_MAX][4];
	uint8_t total[CLASSES_MAX];
	uint8_t d[4];
	int count = 0;
	int i;
	if (version < 0) {
		return 0;
	}
	const int max = games[version].djinnMax;
	memset(total, 0xFF, sizeof(total));
	for (d[0] = 0; d[0] <= max; ++d[0]) {
		for (d[1] = 0; d[0] + d[1] <= max; ++d[1]) {
			for (d[2] = 0; d[0] + d[1] + d[2] <= max; ++d[2]) {
				for (d[3] = 0; d[0] + d[1] + d[2] + d[3] <= max; ++d[3]) {
					int sum = d[0] + d[1] + d[2] + d[3];
					int id = gsClassesPick(member, d, item);
					if (sum < total[id]) {
						total[id] = sum;
						memcpy(best[id], d, sizeof(d));
					}
				}
			}
		}
	}
	for (i = 1; i < games[version].count && count < GS_CLASS_OPTIONS; ++i) {
		if (total[i] != 0xFF) {
			options[count].id = i;
			memcpy(options[count].djinn, best[i], sizeof(best[i]));
			++count;
		}
	}
	return count;
}

void gsClassesRead(int id, struct GsClass* out) {
	int i, j;
	memset(out, 0, sizeof(*out));
	if (version < 0 || id < 1 || id >= games[version].count) {
		return;
	}
	const uint8_t* p = &classes[id * CLASS_SIZE];
	memcpy(out->rates, &p[CLASS_RATES], RATE_MAX);
	for (i = 0; i < GS_CLASS_SPELLS; ++i) {
		const uint8_t* entry = &p[CLASS_SPELLS + i * 4];
		unsigned spell = version ? entry[0] | (entry[1] << 8) : entry[0];
		unsigned level = version ? entry[2] : entry[1];
		if (!spell) {
			continue;
		}
		for (j = out->spellCount++; j > 0 && out->spells[j - 1].level > level; --j) {
			out->spells[j] = out->spells[j - 1];
		}
		out->spells[j].id = spell;
		out->spells[j].level = level;
	}
}
