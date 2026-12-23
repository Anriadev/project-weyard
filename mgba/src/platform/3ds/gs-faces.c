/* Lectura de los retratos de los personajes desde la ROM cargada.
 * Formato: ver docs/RAM_MAP.md.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include "gs-faces.h"
#include "gs-region.h"

#include <string.h>

/* Recurso de cada juego con los iconos de 32 x 32 */
static const uint32_t icons[2] = { 240, 470 };

struct Reader {
	const uint8_t* rom;
	size_t size;
	size_t at; /* en bits */
	bool ok;
};

static int _bit(struct Reader* r) {
	if (r->at >> 3 >= r->size) {
		r->ok = false;
		return 0;
	}
	int value = (r->rom[r->at >> 3] >> (r->at & 7)) & 1;
	++r->at;
	return value;
}

/* Puesto (1 a 15) en la lista de colores recientes; 16 es el final. El primer 1 ya se leyo. */
static int _place(struct Reader* r) {
	if (!_bit(r)) {
		return !_bit(r) ? 1 : 2 + _bit(r);
	}
	if (!_bit(r)) {
		return 4 + _bit(r);
	}
	if (!_bit(r)) {
		return 6;
	}
	if (!_bit(r)) {
		return 7 + _bit(r);
	}
	if (!_bit(r)) {
		return 9;
	}
	if (!_bit(r)) {
		return 10 + _bit(r);
	}
	if (!_bit(r)) {
		return 12;
	}
	if (!_bit(r)) {
		return 13 + _bit(r);
	}
	return 15 + _bit(r);
}

bool gsFaceUnpack(const uint8_t* rom, size_t size, size_t at, uint8_t* out, int total) {
	uint8_t recent[16];
	int i;
	for (i = 0; i < 16; ++i) {
		recent[i] = i;
	}
	struct Reader r = { rom, size, at * 8, true };
	int written = 0;
	int other = _bit(&r);
	while (r.ok) {
		int place = other ? _place(&r) : 0;
		if (place == 16) {
			return written == total;
		}
		uint8_t color = recent[place];
		memmove(recent + 1, recent, place);
		recent[0] = color;
		if (written >= total) {
			return false;
		}
		out[written++] = color;
		other = _bit(&r);
		if (!other) {
			if (written >= total) {
				return false;
			}
			out[written++] = color;
			other = _bit(&r);
		}
	}
	return false;
}

bool gsFaceRead(const uint8_t* rom, size_t size, int game, int character, uint16_t out[GS_FACE_SIDE * GS_FACE_SIDE]) {
	const int total = GS_FACE_SIDE * GS_FACE_SIDE;
	uint8_t pixels[GS_FACE_SIDE * GS_FACE_SIDE];
	int i;
	if (!rom || character < 0 || character >= GS_FACE_COUNT) {
		return false;
	}
	uint32_t entry = gsRegionResources(rom, game) + icons[game - 1] * 4;
	if (entry + 4 > size) {
		return false;
	}
	uint32_t base = rom[entry] | (rom[entry + 1] << 8) | (rom[entry + 2] << 16) | ((uint32_t) rom[entry + 3] << 24);
	base -= 0x08000000;
	if (base >= size || size - base < 0x10100) {
		return false;
	}
	uint32_t at = base + character * 2;
	at = base + (rom[at] | (rom[at + 1] << 8));
	if (!gsFaceUnpack(rom, size, at + 32, pixels, total)) {
		return false;
	}
	for (i = 0; i < total; ++i) {
		uint32_t c = rom[at + pixels[i] * 2] | (rom[at + pixels[i] * 2 + 1] << 8);
		out[i] = ((c & 0x1F) << 11) | ((c & 0x3E0) << 1) | ((c >> 10) & 0x1F);
	}
	return true;
}
