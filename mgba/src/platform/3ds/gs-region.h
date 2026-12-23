/* Donde esta cada cosa en la version inglesa y en la española de los juegos (proyecto GoldenSun3DS).
 * El codigo, los datos y la RAM son los mismos; en la española solo cambia su sitio en la ROM.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#ifndef GS_REGION_H
#define GS_REGION_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Primer mensaje de cada lista de textos */
struct GsRegionTexts {
	unsigned items;
	unsigned itemTexts;
	unsigned spells;
	unsigned spellTexts;
	unsigned classes;
	unsigned places;
};

/* 0 inglesa, 1 española, -1 cualquier otra. Basta con la cabecera de la ROM. */
int gsRegion(const uint8_t* rom);

/* NULL si no se conoce esa version. game: 1 o 2 */
const struct GsRegionTexts* gsRegionTexts(const uint8_t* rom, int game);

/* Lugar de las tablas de objetos, Psinergias e invocaciones, a partir del que tienen en la inglesa */
uint32_t gsRegionData(const uint8_t* rom, int game, uint32_t english);

/* Tabla de recursos (dibujos, mapas...) */
uint32_t gsRegionResources(const uint8_t* rom, int game);

/* Rutina de la tabla de saltos, a partir de la entrada y la direccion que tiene en la inglesa.
 * 0 si en esa entrada no esta la rutina esperada. */
uint32_t gsRegionCall(const uint8_t* rom, size_t romSize, int game, uint32_t entry, uint32_t address);

#endif
