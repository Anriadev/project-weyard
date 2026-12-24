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

/* Cambia textos de la ROM cargada por otros. Todos los de changes tienen que ser del mismo grupo de 256,
 * que se copia entero en to, un hueco libre de la ROM. Un byte por letra, como en los juegos.
 * Devuelve los bytes ocupados, o 0 si no se pudo; entonces nada ha cambiado para el juego. */
struct GsTextChange {
	unsigned message;
	const char* text;
};
size_t gsTextReplace(uint8_t* rom, uint32_t to, size_t room, const struct GsTextChange* changes, int count);
/* Donde esta el par de punteros de su grupo, por si se quiere volver a los textos de antes */
uint32_t gsTextBank(unsigned message);

#endif
