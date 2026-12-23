/* Mover, activar y poner en reserva Djinn desde el panel (proyecto GoldenSun3DS).
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#ifndef GS_DJINN_H
#define GS_DJINN_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "gs-stats.h"

struct mCore;

enum { DJINN_NONE, DJINN_SET, DJINN_STANDBY, DJINN_RECOVERING };

enum GsDjinnNote {
	DJINN_NOTE_NONE,
	DJINN_NOTE_SET,
	DJINN_NOTE_STANDBY,
	DJINN_NOTE_GIVEN,
	DJINN_NOTE_TRADED,
	DJINN_NOTE_FULL,
	DJINN_NOTE_RECOVERING,
	DJINN_NOTE_BUSY,
};

/* game: 1 o 2; 0 si no es un juego compatible */
void gsDjinnLoadGame(int game, const uint8_t* rom, size_t romSize);

/* false si esta version del juego no se conoce: el panel solo mira */
bool gsDjinnCanEdit(void);

/* Estado de un Djinn de un personaje. ram: EWRAM del juego. */
int gsDjinnState(const uint8_t* ram, int member, int element, int index);

/* La misma regla que el menu del juego: solo se puede dar un Djinn si el reparto queda
 * igualado; si no, hay que cambiarlo por otro */
bool gsDjinnCanGive(const uint8_t* ram, int member, int target);

/* Piden un cambio; se hace en gsDjinnRun, en cuanto el juego este en calma */
void gsDjinnToggle(int member, int element, int index);
void gsDjinnGive(int member, int element, int index, int target);
void gsDjinnTrade(int member, int element, int index, int target, int otherElement, int otherIndex);
void gsDjinnCancel(void);

/* Como quedarian los dos personajes (el segundo, solo si target >= 0) despues de uno de esos
 * cambios: target < 0 es activar o poner en reserva; otherIndex < 0, dar sin recibir. false
 * mientras no se sabe: se calcula en gsDjinnRun, en cuanto el juego este en calma. */
bool gsDjinnPreview(const uint8_t* ram, int member, int element, int index, int target, int otherElement, int otherIndex, struct GsStats after[2]);

/* Una vez por vuelta, entre dos fotogramas del juego */
void gsDjinnRun(struct mCore* core);

enum GsDjinnNote gsDjinnNote(void);

#endif
