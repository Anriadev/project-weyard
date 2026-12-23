/* Lectura de los retratos de los personajes desde la ROM cargada.
 * No depende de la consola: se puede compilar y probar en un PC.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#ifndef GS_FACES_H
#define GS_FACES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { GS_FACE_SIDE = 32, GS_FACE_COUNT = 8 };

/* game: 1 o 2. Deja el retrato en RGB565, por filas. false si no se puede leer. */
bool gsFaceRead(const uint8_t* rom, size_t size, int game, int character, uint16_t out[GS_FACE_SIDE * GS_FACE_SIDE]);

/* Descomprime un dibujo de 16 colores; un byte por pixel. at: posicion en la ROM. */
bool gsFaceUnpack(const uint8_t* rom, size_t size, size_t at, uint8_t* out, int total);

#endif
