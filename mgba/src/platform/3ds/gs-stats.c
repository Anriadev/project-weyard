/* Estadisticas de un personaje, para comparar antes y despues de un cambio (proyecto GoldenSun3DS).
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include "gs-stats.h"

#include <string.h>

#define OFF_LEVEL 0x0F
#define OFF_SPELLS 0x58
#define OFF_ITEMS 0xD8
#define OFF_DJINN_END 0x118
#define OFF_CLASS 0x129

static int16_t _s16(const uint8_t* p) {
	return p[0] | (p[1] << 8);
}

void gsStatsRead(const uint8_t* unit, struct GsStats* stats) {
	static const uint8_t offsets[STAT_MAX] = { 0x3C, 0x3E, 0x40, 0, 0x34, 0x36 };
	int i;
	memset(stats, 0, sizeof(*stats));
	stats->known = true;
	stats->class = unit[OFF_CLASS];
	for (i = 0; i < STAT_MAX; ++i) {
		stats->values[i] = i == STAT_LUCK ? unit[0x42] : _s16(&unit[offsets[i]]);
	}
	for (i = 0; i < GS_UNIT_SPELLS; ++i) {
		stats->spells[i] = _s16(&unit[OFF_SPELLS + i * 4]) & 0x3FFF;
	}
}

uint32_t gsStatsHash(const uint8_t* unit, uint32_t hash) {
	int i;
	hash = (hash ^ unit[OFF_LEVEL]) * 16777619;
	hash = (hash ^ unit[OFF_CLASS]) * 16777619;
	for (i = OFF_ITEMS; i < OFF_DJINN_END; ++i) {
		hash = (hash ^ unit[i]) * 16777619;
	}
	return hash;
}
