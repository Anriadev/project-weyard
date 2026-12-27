/* Panel tactil para la pantalla inferior (proyecto GoldenSun3DS).
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#ifndef GS_PANEL_H
#define GS_PANEL_H

#include <stdbool.h>

struct mCore;
struct GUIFont;

bool gsPanelInit(void);
void gsPanelDeinit(void);

/* Detecta el juego cargado. Devuelve false si no es uno de los compatibles. */
void gsPanelJumped(void); /* se ha cargado una ranura */
bool gsPanelLoadGame(struct mCore* core);

/* Lee el tactil y dibuja. La pantalla inferior ya debe ser el destino activo. */
/* keep: lo ultimo que se pinto sigue en la pantalla, asi que solo hace falta pintar si algo cambio.
 * Devuelve si la pantalla queda ocupada por el panel. */
bool gsPanelDraw(struct mCore* core, struct GUIFont* font, bool keep);

#endif
