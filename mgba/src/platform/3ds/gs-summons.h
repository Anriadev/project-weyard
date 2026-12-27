/* Que invocaciones hay y cuales se pueden usar (proyecto GoldenSun3DS).
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#ifndef GS_SUMMONS_H
#define GS_SUMMONS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define GS_SUMMONS_MAX 29

struct GsSummon {
	uint8_t id; /* su bit entre las aprendidas */
	uint16_t spell; /* su numero entre las Psinergias, para el nombre */
	uint8_t cost[4]; /* Djinn en espera de cada elemento */
	bool owned;
	bool ready;
};

/* game: 1 o 2; 0 si no es un juego compatible */
void gsSummonsLoadGame(int game, const uint8_t* rom, size_t romSize);

/* En el orden del juego. Devuelve cuantas hay, tengan o no; 0 si no se conoce esta version.
 * standby: Djinn en espera de cada elemento. ram: EWRAM del juego. */
int gsSummonsRead(const uint8_t* ram, struct GsSummon* summons, uint8_t standby[4]);

#endif
