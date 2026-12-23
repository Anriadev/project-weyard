/* Estadisticas de un personaje, para comparar antes y despues de un cambio (proyecto GoldenSun3DS).
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#ifndef GS_STATS_H
#define GS_STATS_H

#include <stdbool.h>
#include <stdint.h>

#define GS_UNIT_SIZE 0x14C
#define GS_UNIT_SPELLS 32

enum { STAT_ATTACK, STAT_DEFENSE, STAT_AGILITY, STAT_LUCK, STAT_HP, STAT_PP, STAT_MAX };

struct GsStats {
	bool known;
	uint8_t class;
	int16_t values[STAT_MAX]; /* los PV y PP, los maximos */
	uint16_t spells[GS_UNIT_SPELLS];
};

/* unit: ficha del personaje en la EWRAM del juego */
void gsStatsRead(const uint8_t* unit, struct GsStats* stats);

/* Cambia si cambia algo de lo que dependen las estadisticas: objetos, Djinn, nivel o clase */
uint32_t gsStatsHash(const uint8_t* unit, uint32_t hash);

#endif
