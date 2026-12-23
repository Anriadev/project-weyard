/* Pantalla inicial para elegir entre Golden Sun 1 y 2.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#ifndef GS_SELECTOR_H
#define GS_SELECTOR_H

#include <stdbool.h>

struct mGUIRunner;

/* Vuelve cuando se pide salir de la aplicacion */
void gsSelectorRun(struct mGUIRunner* runner);

/* ROM encontrada del juego 1 o 2, en español o en otro idioma; cadena vacia si no hay */
const char* gsSelectorPath(int game, bool spanish);

#endif
