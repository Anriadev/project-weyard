/* Letra, iconos y portadas de los propios juegos.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include "gs-skin.h"

#include "gs-faces.h"
#include "gs-mapdata.h"
#include "gs-gear.h"
#include "gs-region.h"

#include <stdlib.h>
#include <string.h>

#define COLORS 224
#define LARGE_BYTES (2 + GS_LARGE_ROWS * 2)
#define COMMAND_BYTES 1024
#define TITLE_RESOURCE 22
#define SPRITE_SIDE 32
#define ENEMY_SIDE 64
#define SHAPE_SIZE 20
#define SHAPE_OFF_FRAMES 12
#define SPRITES_MAX 256
#define DYES 5
#define UNPACKED_MAX 0xA000 /* el mayor ocupa 0x7F8B */
#define UNPACKED_SPARE 0x1000
#define HEAD_ROWS 15 /* del pelo a la barbilla */

static const struct Place {
	uint32_t palette;
	uint32_t small; /* cuadros de 4 bits: 1 es la letra */
	uint32_t large;
	uint32_t items; /* tablas de punteros */
	int itemCount;
	uint32_t spells;
	int spellCount;
	uint32_t resources;
	int faces;
	int commands;
	uint32_t titleColors;
	uint32_t hero; /* puntero al dibujo del protagonista de frente */
	uint32_t gem;
	uint32_t enemies; /* dibujo y tinte de cada enemigo */
	uint32_t sprites; /* recurso de cada dibujo comprimido */
	uint32_t shapes; /* medidas de cada dibujo */
	uint32_t dyes; /* cinco cambios de color */
	uint32_t itemsAt; /* donde el juego guarda la direccion de los iconos: la torre anade los suyos */
} places[2][2] = {
	{
		{ 0x779C, 0x3213B0, 0x32224, 0x29EE4, 255, 0x2DE88, 160, 0x320000, 240, 241, 256, 0x19BB04, 0x319CB0, 0xC7420, 0x12FA0, 0x185024, 0x92B8, 0 },
		{ 0x17B10, 0x682410, 0x5A4E0, 0x4EB58, 370, 0x54A14, 260, 0x680000, 470, 471, 224, 0x307D94, 0x311B10, 0x130D0C, 0x2E91C, 0x300000, 0x203A8, 0x3D4CC },
	},
	{
		{ 0x77FC, 0x322BB0, 0x314B4, 0x290A4, 255, 0x2D048, 160, 0x321800, 240, 241, 256, 0x19E304, 0x31C4B0, 0xCB438, 0x127A0, 0x187824, 0x8AB8, 0 },
		{ 0x17B3C, 0x682410, 0x5A760, 0x4ED4C, 370, 0x54C08, 260, 0x680000, 470, 471, 224, 0x307D94, 0x311B10, 0x130D24, 0x2E91C, 0x300000, 0x203A8, 0x3D52C },
	},
};

static const struct Place* _place(const uint8_t* rom, int game) {
	return &places[gsRegion(rom) == 1][game - 1];
}

static uint32_t _r16(const uint8_t* p) {
	return p[0] | (p[1] << 8);
}

static uint32_t _r32(const uint8_t* p) {
	return _r16(p) | (_r16(p + 2) << 16);
}

static uint16_t _color(uint32_t c) {
	return ((c & 0x1F) << 11) | ((c & 0x3E0) << 1) | ((c >> 9) & 0x3E) | 1;
}

static uint32_t _resource(const uint8_t* rom, const struct Place* p, int id) {
	return _r32(rom + p->resources + id * 4) - 0x08000000;
}

bool gsSkinCheck(const uint8_t* rom, size_t size, int game) {
	/* La A de las dos letras */
	static const uint8_t small[8] = { 0x04, 0x0A, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x00 };
	uint8_t rows[8];
	if (!rom || size < 0x800000) {
		return false;
	}
	const struct Place* p = _place(rom, game);
	gsSkinSmall(rom, game, 'A' - ' ', rows);
	const uint8_t* large = rom + p->large;
	return !memcmp(rows, small, sizeof(small)) && _r16(large) == (gsRegion(rom) == 1 ? 5 : 6) && _r16(large + ('A' - ' ') * LARGE_BYTES) == 9;
}

void gsSkinSmall(const uint8_t* rom, int game, int glyph, uint8_t rows[8]) {
	const uint8_t* tile = rom + _place(rom, game)->small + glyph * 32;
	int x, y;
	for (y = 0; y < 8; ++y) {
		rows[y] = 0;
		for (x = 0; x < 8; ++x) {
			if (((tile[y * 4 + x / 2] >> ((x & 1) * 4)) & 0xF) == 1) {
				rows[y] |= 1 << x;
			}
		}
	}
}

int gsSkinLarge(const uint8_t* rom, int game, int code, uint16_t rows[GS_LARGE_ROWS]) {
	const uint8_t* glyph = rom + _place(rom, game)->large + (code - ' ') * LARGE_BYTES;
	int y;
	for (y = 0; y < GS_LARGE_ROWS; ++y) {
		rows[y] = _r16(glyph + 2 + y * 2);
	}
	return _r16(glyph);
}

int gsSkinItems(int game) {
	return places[0][game - 1].itemCount + (game == 2 ? GS_GEAR : 0);
}

int gsSkinSpells(int game) {
	return places[0][game - 1].spellCount;
}

static bool _icon(const uint8_t* rom, size_t size, const struct Place* p, uint32_t table, int icon, GsSkinPut put, void* context) {
	uint8_t pixels[GS_ICON_SIDE * GS_ICON_SIDE];
	uint32_t at = _r32(rom + table + icon * 4) - 0x08000000;
	int i;
	if (at >= size || !gsFaceUnpack(rom, size, at, pixels, sizeof(pixels))) {
		return false;
	}
	for (i = 0; i < (int) sizeof(pixels); ++i) {
		if (pixels[i]) {
			put(context, i % GS_ICON_SIDE, i / GS_ICON_SIDE, _color(_r16(rom + p->palette + pixels[i] * 2)));
		}
	}
	return true;
}

bool gsSkinItem(const uint8_t* rom, size_t size, int game, int icon, GsSkinPut put, void* context) {
	const struct Place* p = _place(rom, game);
	uint32_t table = p->items;
	int count = p->itemCount;
	if (p->itemsAt) {
		uint32_t moved = _r32(rom + p->itemsAt) - 0x08000000;
		if (moved != table && moved < size - (count + GS_GEAR) * 4) {
			table = moved;
			count += GS_GEAR;
		}
	}
	return icon >= 0 && icon < count && _icon(rom, size, p, table, icon, put, context);
}

bool gsSkinSpell(const uint8_t* rom, size_t size, int game, int icon, GsSkinPut put, void* context) {
	const struct Place* p = _place(rom, game);
	return icon >= 0 && icon < p->spellCount && _icon(rom, size, p, p->spells, icon, put, context);
}

bool gsSkinCommand(const uint8_t* rom, size_t size, int game, int command, GsSkinPut put, void* context) {
	const struct Place* p = _place(rom, game);
	uint8_t pixels[COMMAND_BYTES];
	uint32_t at = _resource(rom, p, p->commands);
	int i;
	if (at >= size - 256) {
		return false;
	}
	at += _r16(rom + at + command * 2);
	if (at >= size || !gsUnpackBytes(rom + at, size - at, pixels, sizeof(pixels))) {
		return false;
	}
	for (i = 0; i < COMMAND_BYTES; ++i) {
		int tile = i >> 6;
		int x = (tile & 3) * 8 + (i & 7);
		int y = (tile >> 2) * 8 + ((i >> 3) & 7);
		if (pixels[i] && pixels[i] < COLORS && x < GS_COMMAND_SIDE && y < GS_COMMAND_SIDE) {
			put(context, x, y, _color(_r16(rom + p->palette + pixels[i] * 2)));
		}
	}
	return true;
}

/* Muñecos: de 0xE0 en adelante, tantos puntos transparentes; 0, fin */
static bool _sprite(const uint8_t* rom, size_t size, uint32_t at, uint8_t* pixels, int total) {
	int written = 0;
	memset(pixels, 0, total);
	if (at >= size || size - at < 2048) {
		return false;
	}
	/* En el primer juego hay dos bytes a cero delante */
	if (!rom[at] && !rom[at + 1]) {
		at += 2;
	}
	while (written < total && rom[at]) {
		uint8_t c = rom[at++];
		if (c >= COLORS) {
			written += c - COLORS + 1;
		} else {
			pixels[written++] = c;
		}
	}
	return written == total;
}

bool gsSkinHead(const uint8_t* rom, size_t size, int game, GsSkinPut put, void* context) {
	static const uint8_t around[4][2] = { { 0, 1 }, { 2, 1 }, { 1, 0 }, { 1, 2 } };
	const struct Place* p = _place(rom, game);
	uint8_t pixels[SPRITE_SIDE * SPRITE_SIDE];
	uint8_t head[GS_HEAD_SIDE + 2][GS_HEAD_SIDE + 2];
	int top = 0;
	int x, y, i;
	if (!_sprite(rom, size, _r32(rom + p->hero) - 0x08000000, pixels, sizeof(pixels))) {
		return false;
	}
	while (top < SPRITE_SIDE * SPRITE_SIDE && !pixels[top]) {
		++top;
	}
	top /= SPRITE_SIDE;
	if (top + HEAD_ROWS > SPRITE_SIDE) {
		return false;
	}
	/* head lleva un punto de mas por cada lado, para mirar los vecinos sin salirse */
	memset(head, 0, sizeof(head));
	for (y = 0; y < HEAD_ROWS; ++y) {
		/* La ultima fila, mas corta: asi la barbilla queda redonda y no asoma la ropa */
		int cut = y == HEAD_ROWS - 1 ? 4 : 0;
		for (x = cut; x < GS_HEAD_SIDE - cut; ++x) {
			head[y + 3][x + 1] = pixels[(top + y) * SPRITE_SIDE + (SPRITE_SIDE - GS_HEAD_SIDE) / 2 - 1 + x];
		}
	}
	for (y = 0; y < GS_HEAD_SIDE; ++y) {
		for (x = 0; x < GS_HEAD_SIDE; ++x) {
			uint8_t c = head[y + 1][x + 1];
			bool edge = false;
			for (i = 0; i < 4; ++i) {
				edge = edge || head[y + around[i][1]][x + around[i][0]];
			}
			if (c) {
				put(context, x, y, _color(_r16(rom + p->palette + c * 2)));
			} else if (edge) {
				put(context, x, y, _color(0x0843));
			}
		}
	}
	return true;
}

bool gsSkinGem(const uint8_t* rom, size_t size, int game, GsSkinPut put, void* context) {
	/* Ocupa el centro, 8 x 8, de un dibujo de 16 x 16 */
	enum { W = 16, FIRST = 4 - (GS_GEM_SIDE - 8) / 2 };
	const struct Place* p = _place(rom, game);
	uint8_t pixels[W * W];
	int x, y;
	if (!_sprite(rom, size, _r32(rom + p->gem) - 0x08000000, pixels, sizeof(pixels))) {
		return false;
	}
	for (y = FIRST; y < FIRST + GS_GEM_SIDE; ++y) {
		for (x = FIRST; x < FIRST + GS_GEM_SIDE; ++x) {
			const uint8_t* c = &pixels[y * W + x];
			if (*c) {
				put(context, x - FIRST, y - FIRST, _color(_r16(rom + p->palette + *c * 2)));
			} else if (c[-1] || c[1] || c[-W] || c[W]) {
				put(context, x - FIRST, y - FIRST, _color(0x0843));
			}
		}
	}
	return true;
}

/* Una mitad: 64 x 64 puntos en pixels. Las de los jefes grandes van en dos dibujos seguidos. */
static bool _enemyPart(const uint8_t* rom, size_t size, const struct Place* p, int sprite, int dye, uint8_t pixels[ENEMY_SIDE * ENEMY_SIDE], int* side) {
	const uint8_t* shape = rom + p->shapes + sprite * SHAPE_SIZE;
	int total = shape[0] * shape[1];
	int i;
	bool ok = false;
	if (shape[0] != shape[1] || !shape[0] || shape[0] > ENEMY_SIDE) {
		return false;
	}
	*side = shape[0];
	uint32_t frames = _r32(shape + SHAPE_OFF_FRAMES);
	if (frames) {
		/* Sin comprimir: lista de punteros en la ROM */
		frames -= 0x08000000;
		return frames < size - 4 && _sprite(rom, size, _r32(rom + frames) - 0x08000000, pixels, total);
	}
	const uint8_t* entry = rom + p->sprites;
	for (i = 0; i < SPRITES_MAX && _r16(entry + 2) && _r16(entry + 2) != (uint32_t) sprite; ++i) {
		entry += 4;
	}
	if (_r16(entry + 2) != (uint32_t) sprite) {
		return false;
	}
	uint32_t at = _resource(rom, p, _r16(entry));
	/* A cero y con sitio de sobra: asi un dibujo roto termina antes de salirse */
	uint8_t* data = calloc(1, UNPACKED_MAX + UNPACKED_SPARE);
	if (!data) {
		return false;
	}
	if (at < size && gsUnpackSome(rom + at, size - at, data, UNPACKED_MAX)) {
		/* Empieza por el lugar de cada postura; la primera es la de espera, de frente */
		ok = _r32(data) < UNPACKED_MAX && _sprite(data, UNPACKED_MAX + UNPACKED_SPARE, _r32(data), pixels, total);
	}
	free(data);
	if (ok && dye) {
		const uint8_t* colors = rom + p->dyes + (dye <= DYES ? dye - 1 : 0) * 256;
		for (i = 0; i < total; ++i) {
			pixels[i] = pixels[i] ? colors[pixels[i]] : 0;
		}
	}
	return ok;
}

bool gsSkinEnemyDrawn(const uint8_t* rom, int game, int enemy) {
	return _r16(rom + _place(rom, game)->enemies + enemy * 8) != 0;
}

bool gsSkinEnemy(const uint8_t* rom, size_t size, int game, int enemy, GsSkinPut put, void* context) {
	/* Los que ocupan dos dibujos; el juego tambien los lleva escritos en el codigo */
	static const uint16_t wide[2][8] = { { 476, 483 }, { 561, 579, 581, 583, 585, 631, 638 } };
	static uint8_t pixels[2][ENEMY_SIDE * ENEMY_SIDE];
	const struct Place* p = _place(rom, game);
	const uint8_t* entry = rom + p->enemies + enemy * 8;
	int sprite = _r16(entry);
	int dye = entry[3] >> 1 & 0xF;
	int parts = 1;
	int left = GS_ENEMY_W, right = -1, top = GS_ENEMY_H, bottom = -1;
	int side, i, j, x, y;
	if (!sprite) {
		return false;
	}
	for (i = 0; i < 8; ++i) {
		if (wide[game - 1][i] == sprite) {
			parts = 2;
		}
	}
	for (i = 0; i < parts; ++i) {
		if (!_enemyPart(rom, size, p, sprite + i, dye, pixels[i], &side)) {
			return false;
		}
	}
	for (i = 0; i < parts; ++i) {
		for (j = 0; j < side * side; ++j) {
			if (pixels[i][j]) {
				x = i * side + j % side;
				y = j / side;
				left = x < left ? x : left;
				right = x > right ? x : right;
				top = y < top ? y : top;
				bottom = y > bottom ? y : bottom;
			}
		}
	}
	if (right < 0) {
		return false;
	}
	left = (GS_ENEMY_W - (right - left + 1)) / 2 - left;
	top = (GS_ENEMY_H - (bottom - top + 1)) / 2 - top;
	for (i = 0; i < parts; ++i) {
		for (j = 0; j < side * side; ++j) {
			if (pixels[i][j]) {
				put(context, i * side + j % side + left, j / side + top, _color(_r16(rom + p->palette + pixels[i][j] * 2)));
			}
		}
	}
	return true;
}

bool gsSkinTitle(const uint8_t* rom, size_t size, int game, GsSkinPut put, void* context) {
	const struct Place* p = _place(rom, game);
	const int total = GS_TITLE_W * GS_TITLE_H;
	uint32_t at = _resource(rom, p, TITLE_RESOURCE);
	uint32_t data = at + p->titleColors * 2;
	int i;
	if (at >= size || data >= size) {
		return false;
	}
	uint8_t* pixels = malloc(total);
	if (!pixels) {
		return false;
	}
	bool ok = (game == 1 ? gsUnpackBytes : gsUnpack)(rom + data, size - data, pixels, total);
	for (i = 0; ok && i < total; ++i) {
		int tile = i >> 6;
		uint32_t color = pixels[i] < p->titleColors ? _r16(rom + at + pixels[i] * 2) : 0;
		put(context, (tile % (GS_TITLE_W / 8)) * 8 + (i & 7), tile / (GS_TITLE_W / 8) * 8 + ((i >> 3) & 7), _color(color));
	}
	free(pixels);
	return ok;
}

bool gsSkinChunk(const uint8_t* rom, int game, int i, uint32_t* at, uint32_t* length) {
	const struct Place* p = _place(rom, game);
	const int resources[3] = { TITLE_RESOURCE, p->faces, p->commands };
	switch (i) {
	case 0:
		*at = p->palette;
		*length = COLORS * 2;
		return true;
	case 1:
		*at = p->large;
		*length = (256 - ' ') * LARGE_BYTES;
		return true;
	case 2:
		/* La tabla de recursos y, justo detras, la letra pequeña */
		*at = p->resources;
		*length = p->small + GS_SMALL_COUNT * 32 - p->resources;
		return true;
	case 3:
	case 4:
	case 5:
		/* Los recursos van seguidos: cada uno acaba donde empieza el siguiente */
		*at = _resource(rom, p, resources[i - 3]);
		*length = _resource(rom, p, resources[i - 3] + 1) - *at;
		/* Un poco mas, porque los lectores comprueban que haya sitio de sobra */
		*length += 256;
		return *at < 0x2000000 && *length < 0x20000;
	}
	return false;
}
