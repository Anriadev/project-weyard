/* Lectura de textos desde la ROM cargada (Golden Sun 1 y 2).
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#ifndef GS_TEXT_H
#define GS_TEXT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Busca las tablas de texto. La memoria de la ROM debe seguir valida mientras se use. */
bool gsTextInit(const uint8_t* rom, size_t size);
void gsTextDeinit(void);

/* Texto del mensaje indicado en UTF-8, sin codigos de control. false si no se puede leer. */
bool gsTextRead(unsigned message, char* out, size_t outSize);

/* Nombre guardado por el juego, de un byte por letra, en UTF-8 */
void gsTextName(const uint8_t* name, size_t length, char* out, size_t outSize);

#endif
