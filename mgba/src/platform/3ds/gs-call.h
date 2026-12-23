/* Llamar a rutinas del propio juego desde el panel (proyecto GoldenSun3DS).
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#ifndef GS_CALL_H
#define GS_CALL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

struct mCore;

/* Combate, dialogo o menu abierto: ver docs/RAM_MAP.md */
#define GS_FLAGS 0x60
#define GS_FLAGS_BUSY 0x58

/* true si la entrada de la tabla de saltos de la ROM lleva a esa rutina */
bool gsCallCheck(const uint8_t* rom, size_t romSize, uint32_t entry, uint32_t address);

/* true si el juego esta parado esperando al fotograma siguiente: solo entonces se le puede llamar */
bool gsCallCalm(struct mCore* core, const uint8_t* ram);

/* Entre las dos, tantas gsCall como hagan falta; al acabar el procesador queda como estaba */
void gsCallBegin(struct mCore* core);
int32_t gsCall(struct mCore* core, uint32_t address, int r0, int r1, int r2, int r3);
void gsCallEnd(struct mCore* core);

#endif
