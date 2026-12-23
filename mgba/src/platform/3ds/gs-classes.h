/* Guia de clases: cuales puede tener un personaje y con que Djinn (proyecto GoldenSun3DS).
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#ifndef GS_CLASSES_H
#define GS_CLASSES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define GS_CLASS_OPTIONS 64
#define GS_CLASS_SPELLS 16

enum GsClassRate { RATE_HP, RATE_PP, RATE_ATTACK, RATE_DEFENSE, RATE_AGILITY, RATE_LUCK, RATE_MAX };

struct GsClass {
	uint8_t rates[RATE_MAX]; /* decimas: 10 deja la estadistica como es */
	int spellCount;
	struct {
		uint16_t id;
		uint8_t level;
	} spells[GS_CLASS_SPELLS]; /* por nivel */
};

struct GsClassOption {
	uint8_t id;
	uint8_t djinn[4]; /* los activos, y ninguno mas, que hacen falta como poco */
};

/* game: 1 o 2; 0 si no es un juego compatible */
void gsClassesLoadGame(int game, const uint8_t* rom, size_t romSize);

/* El objeto de los que llevan aparejada una clase que este equipado, o 0 */
unsigned gsClassesItem(const uint16_t* items, int count);

/* La que da el juego con esos Djinn activos */
int gsClassesPick(int member, const uint8_t djinn[4], unsigned item);

/* Todas las que puede tener, en el orden de la ROM. 0 si no se conoce esta version. */
int gsClassesList(int member, unsigned item, struct GsClassOption options[GS_CLASS_OPTIONS]);

void gsClassesRead(int id, struct GsClass* out);

#endif
