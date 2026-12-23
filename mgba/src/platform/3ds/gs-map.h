/* Pestaña Mapa del panel tactil (proyecto GoldenSun3DS).
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#ifndef GS_MAP_H
#define GS_MAP_H

#include <stdbool.h>
#include <stddef.h>

struct mCore;
struct GUIFont;

void gsMapDeinit(void);

/* game: 1 o 2. placeNames: mensaje con el primer nombre de lugar, 0 si no se conoce.
 * keep: se vuelve de la pausa al mismo juego, conservar lo que se veia. */
void gsMapLoadGame(struct mCore* core, int game, unsigned placeNames, bool keep);

/* Donde esta el grupo: numero de su nombre, -1 si no se conoce o -2 en el mapa del mundo */
int gsMapPlace(struct mCore* core);
void gsMapPlaceText(int place, char* out, size_t size);

/* Trozo que van a tapar los botones: alli no se ponen nombres. Antes de gsMapDraw. */
void gsMapCover(int x, int y, int w, int h);

/* bottom: donde acaba la pestaña, para dejar sitio a otra cosa debajo */
void gsMapTouch(int x, int y);
/* El dedo que empezo en gsMapTouch: sigue en la pantalla, o se ha levantado */
void gsMapDrag(int x, int y);
void gsMapRelease(void);
void gsMapDraw(struct mCore* core, struct GUIFont* font, int bottom);
/* true si el sitio del grupo esta pintado en ese rincon del mapa */
bool gsMapPinIn(int x, int y, int w, int h);

#endif
