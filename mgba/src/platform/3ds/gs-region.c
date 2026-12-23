/* Donde esta cada cosa en la version inglesa y en la española de los juegos (proyecto GoldenSun3DS).
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include "gs-region.h"

#include "gs-call.h"

#define LANGUAGE 0xAF /* cuarta letra del codigo de juego, en la cabecera */

static const struct GsRegionTexts texts[2][2] = {
	{
		{ 386, 117, 819, 1338, 1857, 2459 },
		{ 607, 146, 1447, 2181, 2915, 3672 },
	},
	{
		{ 364, 95, 1066, 1585, 2104, 3039 },
		{ 607, 146, 1908, 2642, 3376, 4133 },
	},
};

static const uint32_t resources[2][2] = {
	{ 0x320000, 0x680000 },
	{ 0x321800, 0x680000 },
};

/* Lo que se desplazan en la española las tablas de datos y las de saltos */
static const uint32_t dataShift[2] = { 0x5000, 0x900C };
static const uint32_t entryShift[2] = { 0x5000, 0x9000 };

/* Las rutinas, por tramos: hasta esa direccion de la inglesa, ese desplazamiento */
static const struct {
	uint32_t end;
	uint32_t shift;
} codeShift[2][3] = {
	{ { 0x0808A000, 0x5000 }, { 0x08092000, 0x506C }, { 0, 0 } },
	{ { 0x080AE800, 0x9000 }, { 0x080B8000, 0x900C }, { 0x080D3000, 0x9000 } },
};

int gsRegion(const uint8_t* rom) {
	return !rom ? -1 : rom[LANGUAGE] == 'E' ? 0 : rom[LANGUAGE] == 'S' ? 1 : -1;
}

const struct GsRegionTexts* gsRegionTexts(const uint8_t* rom, int game) {
	int region = gsRegion(rom);
	return region < 0 || game < 1 || game > 2 ? NULL : &texts[region][game - 1];
}

uint32_t gsRegionData(const uint8_t* rom, int game, uint32_t english) {
	return english + (gsRegion(rom) == 1 ? dataShift[game - 1] : 0);
}

uint32_t gsRegionResources(const uint8_t* rom, int game) {
	return resources[gsRegion(rom) == 1][game - 1];
}

uint32_t gsRegionCall(const uint8_t* rom, size_t romSize, int game, uint32_t entry, uint32_t address) {
	int region = gsRegion(rom);
	int i;
	if (region < 0) {
		return 0;
	}
	if (region == 1) {
		entry += entryShift[game - 1];
		for (i = 0; i < 3 && address >= codeShift[game - 1][i].end; ++i) {
		}
		if (i == 3) {
			return 0;
		}
		address += codeShift[game - 1][i].shift;
	}
	return gsCallCheck(rom, romSize, entry, address) ? address : 0;
}
