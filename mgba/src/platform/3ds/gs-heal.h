/* Curar desde el panel con objetos o Psinergias (proyecto GoldenSun3DS).
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#ifndef GS_HEAL_H
#define GS_HEAL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

struct mCore;

enum GsHealKind {
	HEAL_NOTHING, /* no cura, o no se sabe */
	HEAL_HP,
	HEAL_PP,
	HEAL_POISON,
	HEAL_REVIVE,
};

enum GsHealNote {
	HEAL_NOTE_NONE,
	HEAL_NOTE_DONE,
	HEAL_NOTE_NO_EFFECT,
	HEAL_NOTE_NO_PP,
	HEAL_NOTE_BUSY,
};

/* Con que se cura: una Psinergia de alguien (slot < 0, id de la Psinergia) o lo que lleva en un
 * hueco (id: contenido del hueco) */
struct GsHealing {
	int member;
	int slot;
	uint16_t id;
};

/* game: 1 o 2; 0 si no es un juego compatible */
void gsHealLoadGame(int game, const uint8_t* rom, size_t romSize);

enum GsHealKind gsHealSpell(uint16_t spell);
enum GsHealKind gsHealItem(uint16_t item);
/* true si cura a todo el grupo de una vez */
bool gsHealAll(const struct GsHealing* with);
int gsHealCost(const struct GsHealing* with);

/* true si a ese personaje le serviria de algo. ram: EWRAM del juego. */
bool gsHealNeeds(const uint8_t* ram, enum GsHealKind kind, int target);

/* Pide una cura; se hace en gsHealRun, en cuanto el juego este en calma */
void gsHealUse(const struct GsHealing* with, int target);
void gsHealCancel(void);

/* Una vez por vuelta, entre dos fotogramas del juego */
void gsHealRun(struct mCore* core);

enum GsHealNote gsHealNote(void);

#endif
