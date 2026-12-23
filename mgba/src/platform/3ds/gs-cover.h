/* Portada animada de la pantalla inicial (proyecto GoldenSun3DS).
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#ifndef GS_COVER_H
#define GS_COVER_H

#include <stdbool.h>

/* false si no hay memoria: entonces gsCoverDraw no hace nada */
bool gsCoverLoad(void);
void gsCoverFree(void);
/* Antes de empezar el fotograma: enciende o apaga el efecto 3D segun la palanca */
void gsCoverPrepare(void);
/* Con la pantalla superior como destino. Pinta los dos ojos si hace falta. */
void gsCoverDraw(void);

#endif
