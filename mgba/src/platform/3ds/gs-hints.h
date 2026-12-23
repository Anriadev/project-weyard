/* Pistas de donde esta cada Djinn (proyecto GoldenSun3DS).
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#ifndef GS_HINTS_H
#define GS_HINTS_H

struct GsRegionTexts;

struct GsHint {
	char place[64];
	char how[80];
};

/* Un Djinn suelto y los lugares desde los que se llega a el */
struct GsWhere {
	unsigned char element, index;
	unsigned char places[4]; /* numeros de nombre; 2, el mapa del mundo; 0, ninguno mas */
};

#define GS_WHERE_MAX 44

/* Los que se consiguen en ese juego, mas o menos en el orden de la historia */
const struct GsWhere* gsHintOrder(int game, int* count);

/* game: 1 o 2. index: 0-6 los del primero, 7-17 los que añade el segundo. */
void gsHint(const struct GsRegionTexts* texts, int game, int element, int index, struct GsHint* out);

#endif
