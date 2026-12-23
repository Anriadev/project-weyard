/* Lectura de los mapas de Golden Sun 1 y 2 desde la memoria y la ROM.
 * Direcciones y formatos: ver docs/RAM_MAP.md.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include "gs-mapdata.h"
#include "gs-region.h"

#include <stdlib.h>
#include <string.h>

#define EWRAM_SIZE 0x40000
#define IWRAM_SIZE 0x8000
#define ROM_BASE 0x08000000

/* Rejilla de 128 x 128 bloques de 16 x 16 pixeles, 4 bytes por bloque */
#define GRID 0x10000
#define GRID_SIZE 0x10000
/* Cada bloque son 2 x 2 tiles de la GBA, 8 bytes */
#define BLOCKS 0x20000
/* Terreno: clase de cada casilla (en el segundo juego, aparte) y altura de cada clase */
#define HEIGHTS 0x24000
#define HEIGHT_KINDS 0x2C000
/* Segundo juego: donde esta cada suceso */
#define SPOTS 0x2E008
#define SPOTS_MAX 256
/* Primer juego: IWRAM, puntero a los datos de la zona; en ellos, puntero a su lista de sucesos */
#define ZONE_SLOT 0x1EBC
#define ZONE_EVENTS 0x10
#define EVENTS_MAX 256
#define TAKEN_FLAGS 0x40

struct Layout {
	uint32_t state;      /* EWRAM: escena, entrada, zona, posicion */
	uint32_t slot;       /* IWRAM: puntero a los datos del mapa */
	int enabled, layers, layerSize, gridOffset;
	int picture;         /* recurso con el dibujo del mundo */
};

static const struct Layout layouts[2] = {
	{ 0x400, 0x1E70, 256, 260, 48, 44, 27 },
	{ 0x420, 0x0020, 260, 264, 56, 48, 36 },
};

enum {
	FLAGS = 0x40 + 0x100 / 8, /* indicadores del sistema, iguales en los dos juegos */
	FLAG_IN_BATTLE = 1 << 3,
	FLAG_HANDLING_REQUESTS = 1 << 4,
	FLAG_MENU_OPEN = 1 << 6,
	STATE_SCENE = 0x00,
	STATE_ENTRANCE = 0x02,
	STATE_AREA = 0x0C,
	STATE_MAP = 0x1A,
	STATE_X = 0x1C,
	STATE_Y = 0x24,
	FOLLOWED = 0x60, /* desde la posicion de la camara: puntero al personaje que sigue */
	MAP_LIMITS = 236,
	MAP_SIZE = 440,
};

static const struct Layout* layout = &layouts[0];
static struct GsWorldPicture picture;
static uint32_t pictureAt;
static uint32_t placeNames;

static uint32_t _r16(const uint8_t* p) {
	return p[0] | (p[1] << 8);
}

static uint32_t _r32(const uint8_t* p) {
	return _r16(p) | (_r16(p + 2) << 16);
}

/* Traduce una direccion de la GBA; NULL si no hay size bytes validos en ella */
static const uint8_t* _resolve(const struct GsMemory* m, uint32_t address, uint32_t size) {
	uint32_t offset = address & 0xFFFFFF;
	if (address & 3) {
		return NULL;
	}
	if (address >> 24 == 2 && offset + size <= EWRAM_SIZE) {
		return m->ewram + offset;
	}
	if (address >> 24 == 3 && offset + size <= IWRAM_SIZE) {
		return m->iwram + offset;
	}
	return NULL;
}

static uint16_t _color(uint32_t bgr555) {
	return ((bgr555 & 0x1F) << 11) | ((bgr555 & 0x3E0) << 1) | ((bgr555 >> 10) & 0x1F);
}

void gsMapDataInit(const struct GsMemory* m, int game) {
	layout = &layouts[game == 2];
	picture.width = picture.height = 0;
	pictureAt = 0;
	placeNames = 0;
	uint32_t entry = (m->rom ? gsRegionResources(m->rom, game == 2 ? 2 : 1) : 0) + layout->picture * 4;
	if (m->rom && entry + 4 <= m->romSize) {
		uint32_t at = _r32(m->rom + entry) - ROM_BASE;
		if (!(at & 3) && at + 0x200 < m->romSize) {
			pictureAt = at;
			picture.width = game == 2 ? 512 : 240;
			picture.height = game == 2 ? 384 : 160;
		}
	}
	/* La lista de nombres empieza siempre por las zonas 0, 1 y 2, sin entrada concreta */
	static const uint8_t start[24] = {
		0, 0, 0xFF, 0x7F, 0, 0, 0, 0, 1, 0, 0xFF, 0x7F, 1, 0, 0, 0, 2, 0, 0xFF, 0x7F, 2, 0, 0, 0
	};
	uint32_t i;
	for (i = 0; m->rom && i < 0x200000 && i + sizeof(start) <= m->romSize; i += 4) {
		if (!memcmp(m->rom + i, start, sizeof(start))) {
			placeNames = i;
			break;
		}
	}
}

int gsMapPlaceName(const struct GsMemory* m) {
	const uint8_t* state = m->ewram + layout->state;
	uint32_t scene = _r16(state + STATE_SCENE);
	uint32_t entrance = _r16(state + STATE_ENTRANCE);
	uint32_t area = _r16(state + STATE_AREA);
	uint32_t at;
	int i;
	for (i = 0, at = placeNames; at && i < 512 && at + 8 <= m->romSize; ++i, at += 8) {
		uint32_t place = _r16(m->rom + at);
		uint32_t rule = _r16(m->rom + at + 2);
		if (place == 0xFFFF) {
			break;
		}
		if (place == (rule & 0x8000 ? scene : area) && ((rule & 0x7FFF) == 0x7FFF || (rule & 0x7FFF) == entrance)) {
			return _r32(m->rom + at + 4) & 0x3FF;
		}
	}
	return -1;
}

static const uint8_t* _mapState(const struct GsMemory* m) {
	return _resolve(m, _r32(m->iwram + layout->slot), MAP_SIZE);
}

/* De la posicion en el mapa del mundo del segundo juego a su dibujo */
static void _worldPoint2(int* px, int* py) {
	int x = *px;
	int y = *py;
	/* Dos rincones lejanos estan guardados fuera de su sitio */
	if (y < 1832) {
		if (x < 12000) {
			x += 65;
			y += 1966;
		} else {
			x -= 627;
			y += 6084;
		}
	}
	x = x * 853 / 16384 - 269;
	y = y * 640 / 16384 - 112;
	*px = x;
	*py = y;
}

bool gsMapOnWorld(const struct GsMemory* m, int* px, int* py) {
	const uint8_t* state = m->ewram + layout->state;
	if (_r16(state + STATE_MAP) != GS_WORLD_MAP_INDEX) {
		return false;
	}
	/* El punto que sigue la camara es el mas reciente; si no esta, el que guarda la partida */
	const uint8_t* map = _mapState(m);
	const uint8_t* origin = map ? _resolve(m, _r32(map), 12) : NULL;
	int x = (int32_t) _r32(state + STATE_X) >> 16;
	int y = (int32_t) _r32(state + STATE_Y) >> 16;
	if (origin) {
		int ox = (int32_t) _r32(origin) >> 16;
		int oy = (int32_t) _r32(origin + 8) >> 16;
		if (ox > 0 && ox < 16384 && oy > 0 && oy < 16384) {
			x = ox;
			y = oy;
		}
	}
	if (layout == &layouts[0]) {
		x = (x - 4096) * 240 / 4096;
		y = y * 160 / 4096;
	} else {
		_worldPoint2(&x, &y);
	}
	*px = x < 0 ? 0 : x >= picture.width ? picture.width - 1 : x;
	*py = y < 0 ? 0 : y >= picture.height ? picture.height - 1 : y;
	return true;
}

bool gsMapReadZone(const struct GsMemory* m, struct GsZone* zone) {
	const uint8_t* map = _mapState(m);
	const uint8_t* origin = map ? _resolve(m, _r32(map), 12) : NULL;
	if (!origin || _r16(m->ewram + layout->state + STATE_MAP) == GS_WORLD_MAP_INDEX) {
		return false;
	}
	int limits[4];
	int i, j;
	for (i = 0; i < 4; ++i) {
		limits[i] = (int32_t) _r32(map + MAP_LIMITS + i * 4) >> 16;
	}
	zone->left = limits[0];
	zone->top = limits[1];
	zone->width = limits[2] - limits[0];
	zone->height = limits[3] - limits[1];
	if (limits[0] < 0 || limits[1] < 0 || limits[2] > 2048 || limits[3] > 2048 || zone->width < 16 || zone->height < 16) {
		return false;
	}
	/* La camara se detiene en los bordes; el personaje al que sigue, no */
	const uint8_t* follow = _resolve(m, _r32(map) + FOLLOWED, 4);
	const uint8_t* actor = follow ? _resolve(m, _r32(follow), 20) : NULL;
	if (actor) {
		origin = actor + 8;
	}
	zone->x = (int32_t) _r32(origin) >> 16;
	/* En pantalla, la altura del terreno sube la posicion */
	zone->y = ((int32_t) _r32(origin + 8) - (int32_t) _r32(origin + 4)) >> 16;

	uint32_t display = _r16(m->io);
	/* Los menus y los combates ocupan parte de los graficos de la zona */
	uint32_t flags = m->ewram[FLAGS];
	zone->busy = flags & FLAG_HANDLING_REQUESTS;
	/* Ademas, modo 0 y pantalla encendida */
	zone->drawable = !(display & 0x87) && !(flags & (FLAG_IN_BATTLE | FLAG_MENU_OPEN));
	/* Las capas 0, 1 y 2 usan los fondos 3, 2 y 1; se ordenan por prioridad */
	int depth[3];
	zone->layers = 0;
	zone->blended = -1;
	uint32_t blend = _r16(m->io + 0x50);
	uint32_t weights = _r16(m->io + 0x52);
	zone->front = (weights & 0x1F) > 16 ? 16 : weights & 0x1F;
	zone->behind = ((weights >> 8) & 0x1F) > 16 ? 16 : (weights >> 8) & 0x1F;
	int blendDepth = -1;
	for (i = 0; i < 3; ++i) {
		const uint8_t* layer = map + layout->layers + i * layout->layerSize;
		uint32_t grid = _r32(layer + layout->gridOffset) - 0x02000000;
		int bg = 3 - i;
		if (!map[layout->enabled + i]) {
			continue;
		}
		if (grid < GRID || grid >= GRID + GRID_SIZE || (grid & 3)) {
			return false;
		}
		if (!(display & (0x100 << bg))) {
			zone->drawable = false;
		}
		uint32_t control = _r16(m->io + 8 + bg * 2);
		if (control & 0x80) {
			zone->drawable = false; /* 256 colores: no es el mapa */
		}
		int order = (control & 3) * 4 + bg;
		if ((blend & 0xC0) == 0x40 && (blend & (1 << bg))) {
			blendDepth = order;
		}
		for (j = zone->layers; j > 0 && depth[j - 1] > order; --j) {
			depth[j] = depth[j - 1];
			zone->grid[j] = zone->grid[j - 1];
			zone->tiles[j] = zone->tiles[j - 1];
		}
		depth[j] = order;
		zone->grid[j] = grid - GRID;
		zone->tiles[j] = ((control >> 2) & 3) * 0x4000;
		++zone->layers;
	}
	for (i = 0; i < zone->layers; ++i) {
		if (depth[i] == blendDepth) {
			zone->blended = i;
		}
	}
	uint32_t seen = 0;
	for (i = 0; i < 256; ++i) {
		uint32_t color = _r16(m->palette + i * 2);
		if (i < 224) {
			seen |= color;
		}
		zone->colors[i] = _color(color);
	}
	/* Paleta en negro: el juego esta cambiando de pantalla */
	if (!(seen & 0x7FFF) || !zone->layers) {
		zone->drawable = false;
	}
	return true;
}

/* Altura del terreno en un punto, en pixeles: en pantalla lo sube */
static int _height(const struct GsMemory* m, int x, int y) {
	uint32_t cell = ((y >> 4) & 0x7F) * 128 + ((x >> 4) & 0x7F);
	uint32_t kind = layout == &layouts[0] ? m->ewram[GRID + cell * 4 + 3] : m->ewram[HEIGHTS + cell];
	return (int8_t) m->ewram[HEIGHT_KINDS + kind * 4 + 1] * 8;
}

int gsMapTreasures(const struct GsMemory* m, uint8_t* ids, int max) {
	const uint8_t* state = _resolve(m, _r32(m->iwram + ZONE_SLOT), ZONE_EVENTS + 4);
	uint32_t at = state ? _r32(state + ZONE_EVENTS) : 0;
	int i, n = 0;
	for (i = 0; i < EVENTS_MAX && n < max; ++i, at += 12) {
		/* Clase, numero, marca y contenido */
		const uint8_t* event = _resolve(m, at, 12);
		if (!event || _r32(event) == 0xFFFFFFFF) {
			break;
		}
		uint32_t id = _r16(event + 4);
		uint32_t flag = _r16(event + 6);
		uint32_t kind = _r32(event + 8) >> 20;
		if ((event[0] & 0xF) != 3 || id < 100 || id > 0xFF || flag >= 0x1000 || (kind != 1 && kind != 2 && kind != 5)) {
			continue;
		}
		if (!(m->ewram[TAKEN_FLAGS + (flag >> 3)] >> (flag & 7) & 1)) {
			ids[n++] = id;
		}
	}
	return n;
}

void gsMapFindEvents(const struct GsMemory* m, const uint8_t* ids, int count, struct GsMapEvent* out) {
	bool world = _r16(m->ewram + layout->state + STATE_MAP) == GS_WORLD_MAP_INDEX;
	int i, j;
	memset(out, 0, count * sizeof(*out));
	if (!count) {
		return;
	}
	if (layout == &layouts[0]) {
		/* Cada casilla lleva el numero de su suceso; la rejilla del mundo es otra cosa */
		for (i = 0; !world && i < GRID_SIZE / 4; ++i) {
			uint8_t id = m->ewram[GRID + i * 4 + 2];
			for (j = 0; id && j < count; ++j) {
				if (ids[j] == id && !out[j].found) {
					out[j].found = true;
					out[j].x = (i & 127) * 16 + 8;
					out[j].y = (i >> 7) * 16 + 8;
					out[j].y -= _height(m, out[j].x, out[j].y);
				}
			}
		}
		return;
	}
	/* Lista propia: numero, x, y; acaba en 255 */
	const uint8_t* at = m->ewram + SPOTS;
	for (i = 0; i < SPOTS_MAX && *at != 0xFF; ++i, at += 5) {
		for (j = 0; j < count; ++j) {
			if (ids[j] == *at && !out[j].found) {
				out[j].found = true;
				out[j].x = (int16_t) _r16(at + 1);
				out[j].y = (int16_t) _r16(at + 3);
				if (world) {
					_worldPoint2(&out[j].x, &out[j].y);
				} else {
					out[j].y -= _height(m, out[j].x, out[j].y);
				}
			}
		}
	}
}

uint32_t gsMapZoneKey(const struct GsMemory* m, const struct GsZone* zone) {
	uint32_t map = _r16(m->ewram + layout->state + STATE_MAP);
	return (map << 22) ^ (zone->left << 12) ^ (zone->top << 1) ^ (zone->width << 11) ^ zone->height;
}

static uint32_t _mix(uint32_t a, uint32_t b, int front, int behind, uint32_t mask) {
	uint32_t sum = ((a & mask) * front + (b & mask) * behind) >> 4;
	return sum > mask ? mask : sum & mask;
}

uint16_t gsMapZonePixel(const struct GsMemory* m, const struct GsZone* zone, int x, int y) {
	uint32_t cell = (((y >> 4) & 0x7F) * 128 + ((x >> 4) & 0x7F)) * 4;
	uint32_t corner = ((y >> 3) & 1) * 4 + ((x >> 3) & 1) * 2;
	int i;
	int light = -1;
	uint32_t color = zone->colors[0];
	for (i = 0; i < zone->layers; ++i) {
		uint32_t block = _r16(m->ewram + GRID + ((zone->grid[i] + cell) & (GRID_SIZE - 1))) & 0xFFF;
		uint32_t tile = _r16(m->ewram + BLOCKS + block * 8 + corner);
		int tx = x & 7;
		int ty = y & 7;
		if (tile & 0x400) {
			tx = 7 - tx;
		}
		if (tile & 0x800) {
			ty = 7 - ty;
		}
		uint32_t pixel = m->vram[zone->tiles[i] + (tile & 0x3FF) * 32 + ty * 4 + (tx >> 1)];
		pixel = tx & 1 ? pixel >> 4 : pixel & 0xF;
		if (pixel) {
			color = zone->colors[(tile >> 12) * 16 + pixel];
			if (i != zone->blended) {
				break;
			}
			light = color;
			color = zone->colors[0];
		}
	}
	if (light >= 0) {
		return _mix(light, color, zone->front, zone->behind, 0xF800) | _mix(light, color, zone->front, zone->behind, 0x07E0) | _mix(light, color, zone->front, zone->behind, 0x001F);
	}
	return color;
}

/* Lector de bits, del menos al mas significativo */
struct Bits {
	const uint8_t* data;
	uint32_t size;
	uint32_t at;
};

static uint32_t _bits(struct Bits* b, int count) {
	uint32_t value = 0;
	int i;
	for (i = 0; i < count; ++i, ++b->at) {
		if (b->at >> 3 < b->size) {
			value |= ((b->data[b->at >> 3] >> (b->at & 7)) & 1) << i;
		}
	}
	return value;
}

/* Formato 1: ocho indicadores por byte, literal o copia de 12 bits de distancia */
bool gsUnpackBytes(const uint8_t* in, uint32_t inSize, uint8_t* out, uint32_t size) {
	uint32_t at = 0;
	uint32_t written = 0;
	int i;
	while (at < inSize) {
		uint32_t flags = in[at++];
		for (i = 7; i >= 0 && at < inSize; --i) {
			if (!((flags >> i) & 1)) {
				if (written >= size) {
					return false;
				}
				out[written++] = in[at++];
				continue;
			}
			if (at + 3 > inSize) {
				return false;
			}
			uint32_t distance = ((in[at] & 0xF0) << 4) | in[at + 1];
			uint32_t length = in[at] & 0xF;
			at += 2;
			if (!length) {
				if (!distance) {
					return written == size;
				}
				length = in[at++] + 16;
			}
			++length;
			if (!distance || distance > written || length > size - written) {
				return false;
			}
			for (; length; --length, ++written) {
				out[written] = out[written - distance];
			}
		}
	}
	return false;
}

uint32_t gsUnpackSome(const uint8_t* in, uint32_t inSize, uint8_t* out, uint32_t size) {
	uint32_t written = 0;
	uint32_t length, distance;
	if (!inSize || in[0]) {
		return 0;
	}
	struct Bits b = { in + 1, inSize - 1, 0 };
	while (b.at >> 3 < b.size) {
		if (_bits(&b, 1)) {
			if (written >= size) {
				return 0;
			}
			out[written++] = _bits(&b, 8);
			continue;
		}
		for (length = 2; length < 6 && _bits(&b, 1); ++length) {
		}
		if (length == 6) {
			if (!_bits(&b, 1)) {
				length = 6 + _bits(&b, 1);
			} else {
				length = _bits(&b, 2);
				if (length) {
					length += 7;
				} else {
					length = _bits(&b, 7);
					if (!length) {
						return written;
					}
					length += 10;
				}
			}
		}
		if (_bits(&b, 1)) {
			distance = _bits(&b, 5) + 1;
		} else if (written < 33 || written - 33 >= 2048) {
			distance = _bits(&b, 12) + 33;
		} else {
			int width = 0;
			while ((written - 33) >> width) {
				++width;
			}
			distance = _bits(&b, width) + 33;
		}
		if (distance > written || length > size - written) {
			return 0;
		}
		for (; length; --length, ++written) {
			out[written] = out[written - distance];
		}
	}
	return 0;
}

/* Descompresor de los dibujos: true solo si salen exactamente size bytes */
bool gsUnpack(const uint8_t* in, uint32_t inSize, uint8_t* out, uint32_t size) {
	if (inSize && in[0] == 1) {
		return gsUnpackBytes(in + 1, inSize - 1, out, size);
	}
	return size && gsUnpackSome(in, inSize, out, size) == size;
}

struct GsWorldPicture gsMapWorldSize(void) {
	return picture;
}

bool gsMapWorldDecode(const struct GsMemory* m, void (*put)(void* context, int x, int y, uint16_t color), void* context) {
	if (!picture.width) {
		return false;
	}
	/* Golden Sun: paleta y un solo bloque. Golden Sun 2: indice, paleta y 48 filas de tiles. */
	bool rows = layout == &layouts[1];
	const uint8_t* base = m->rom + pictureAt;
	uint32_t available = m->romSize - pictureAt;
	uint32_t paletteAt = rows ? _r32(base) : 0;
	uint32_t colors = rows ? 240 : 224;
	uint32_t blockSize = picture.width * (rows ? 8 : picture.height);
	int blockHeight = rows ? 8 : picture.height;
	int y, i;
	if (paletteAt + 512 > available) {
		return false;
	}
	uint8_t* pixels = malloc(blockSize);
	if (!pixels) {
		return false;
	}
	bool ok = true;
	for (y = 0; ok && y < picture.height; y += blockHeight) {
		uint32_t at = rows ? _r32(base + 4 + (y >> 3) * 4) : colors * 2;
		ok = at < available && gsUnpack(base + at, available - at, pixels, blockSize);
		for (i = 0; ok && i < (int) blockSize; ++i) {
			int tile = i >> 6;
			int across = picture.width >> 3;
			uint32_t color = pixels[i] && pixels[i] < colors ? _r16(base + paletteAt + pixels[i] * 2) : 0;
			put(context, (tile % across) * 8 + (i & 7), y + (tile / across) * 8 + ((i >> 3) & 7), _color(color));
		}
	}
	free(pixels);
	return ok;
}
