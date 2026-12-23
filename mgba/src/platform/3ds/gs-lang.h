/* Idioma de los textos del port: el mismo de la ROM que se juega (proyecto GoldenSun3DS).
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#ifndef GS_LANG_H
#define GS_LANG_H

#include <stdbool.h>

/* Cuarta letra del codigo de juego: S es español; con cualquier otra, ingles */
void gsLangSet(char letter);
bool gsLangSpanish(void);

/* Los textos se escriben en español en el codigo y se traducen al dibujarlos: gsUiText, gsUiTitle,
 * gsUiButton y gsUiNote ya lo hacen. Solo hace falta llamarla para componer una frase por partes. */
const char* gsT(const char* spanish) __attribute__((format_arg(1)));

#endif
