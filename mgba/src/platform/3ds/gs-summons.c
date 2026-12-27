/* Que invocaciones hay y cuales se pueden usar (proyecto GoldenSun3DS).
 * Los costes y el orden se leen de la ROM. Direcciones: ver docs/RAM_MAP.md.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include "gs-summons.h"
#include "gs-region.h"
#include "gs-tower.h"

#include <string.h>

/* Bits de las invocaciones encontradas y, detras, los Djinn fuera de activo */
#define LEARNED 0x24C
#define RECOVERY 0x254
#define ON_STANDBY -1

/* Las que salen de tener Djinn de un solo elemento las sabe todo el mundo */
#define ALWAYS 0xFFFF

static const struct {
	uint32_t order;
	uint32_t table;
	int count;
	unsigned recoveryMax;
	uint16_t first; /* la primera de la tabla: Venus */
} games[2] = {
	{ 0x84A8C, 0x84A9C, 16, 64, 380 },
	{ 0xC14EC, 0xC150C, 29, 72, 380 },
};

static int version = -1;
static const uint8_t* data;

static uint32_t _u32(const uint8_t* p) {
	return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t) p[3] << 24);
}

void gsSummonsLoadGame(int game, const uint8_t* rom, size_t romSize) {
	version = -1;
	if (game < 1 || game > 2 || !rom || romSize < 0x100000 || _u32(&rom[gsRegionData(rom, game, games[game - 1].table)]) != games[game - 1].first) {
		return;
	}
	data = rom;
	version = game - 1;
}

int gsSummonsRead(const uint8_t* ram, struct GsSummon* summons, uint8_t standby[4]) {
	unsigned i;
	int j;
	memset(standby, 0, 4);
	if (version < 0) {
		return 0;
	}
	unsigned out = _u32(&ram[RECOVERY + games[version].recoveryMax * 4]);
	for (i = 0; i < out && i < games[version].recoveryMax; ++i) {
		const uint8_t* entry = &ram[RECOVERY + i * 4];
		if ((int8_t) entry[3] == ON_STANDBY) {
			++standby[entry[0] & 3];
		}
	}
	/* En la torre hay que ganarselas todas */
	uint32_t learned = gsTowerOpened() ? gsTowerSummons() : _u32(&ram[LEARNED]) | ALWAYS;
	for (i = 0; i < (unsigned) games[version].count; ++i) {
		int id = data[gsRegionData(data, version + 1, games[version].order) + i];
		const uint8_t* p = &data[gsRegionData(data, version + 1, games[version].table) + id * 8];
		summons[i].spell = p[0] | (p[1] << 8);
		summons[i].id = id;
		summons[i].owned = learned >> id & 1;
		summons[i].ready = summons[i].owned;
		for (j = 0; j < 4; ++j) {
			summons[i].cost[j] = p[4 + j];
			summons[i].ready = summons[i].ready && standby[j] >= p[4 + j];
		}
	}
	return games[version].count;
}
