/* Pestaña Mapa del panel tactil (proyecto GoldenSun3DS).
 *
 * La zona se dibuja punto a punto con los mismos bloques que usa el juego. Para no
 * frenar la emulacion se pinta por franjas en una textura oculta y, al completarla,
 * se cambia por la visible.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include "gs-map.h"

#include <mgba/core/core.h>
#include <mgba/internal/gba/gba.h>
#include <mgba-util/gui/font.h>

#include "ctr-gpu.h"
#include "gs-chests.h"
#include "gs-lang.h"
#include "gs-mapdata.h"
#include "gs-text.h"
#include "gs-tower.h"
#include "gs-ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Hueco del mapa en la pantalla */
#define VIEW_X 8
#define VIEW_Y 35
#define VIEW_W 304
#define VIEW_H viewH
/* Botones de la cabecera */
#define HEAD_H 31
#define BUTTON_W 68
#define SWITCH_X 184
#define ZOOM_X 252

#define TEX_W 512
#define TEX_H 512
#define ROWS_PER_FRAME 16
#define ROWS_FIRST 64
#define ROWS_DRAG 64
#define DRAG_MIN 6 /* menos que esto es un toque */

#define MARKS_EVERY 16 /* fotogramas entre lecturas de los tesoros */

#define ONE 0x10000
#define PLACE_WORLD -2

/* Trozo de la zona pintado en una textura, medido en puntos ya reducidos */
struct Sheet {
	C3D_Tex tex;
	int x, y, w, h;
	int step; /* pixeles del juego por punto, 16.16 */
	bool valid;
};

static int viewH = 165; /* menos, si hay algo debajo */
static struct Sheet sheets[2];
static bool sheetsReady = false;
static int front = 0;
static int row = 0; /* siguiente fila de la textura oculta */
static struct GsZone zone;       /* ultima lectura */
static struct GsZone painting;   /* la que se esta pintando */
static bool zoneKnown = false;
static u32 zoneKey;

static C3D_Tex world;
static int worldTexSize = 0; /* 0: sin crear; -1: no se puede */
static bool worldSeen = false;
static int worldX, worldY;

static int currentGame;
static unsigned names;
static bool wantWorld = false;
static bool wide = false; /* ver el mapa entero */
static bool onWorld = false;
static bool zoomable = true; /* las zonas pequeñas ya se ven enteras */
static u32 frames = 0;
static int pinX, pinY;
static struct GsMapEvent marks[GS_CHEST_MARKS];
static int markCount = 0;
static u32 markFrame = 0;

/* Nombres sobre el mapa del mundo */
#define PLACES_MAX 64
#define GS_EVENT_FLAGS 0x40 /* en la EWRAM */
#define LABEL_H 11
struct Box {
	int x, y, w, h;
};
static const struct GsWorldPlace* places;
static int placeCount = 0;
static int townCount = 0;
static char placeText[PLACES_MAX][32];
static struct Box covered;

/* Mover el mapa con el dedo. Las posiciones van en pixeles de la zona o puntos del mundo, 16.16. */
struct Look {
	s64 x, y;
};
static bool loose = false; /* se mira a otro lado; si no, el mapa sigue al grupo */
static struct Look look;   /* centro de lo que se mira */
static bool lookingWorld = false;
static int leftX, leftY;   /* donde estaba el grupo al empezar a mirar */
static bool held = false, moved = false;
static int heldX, heldY;
/* Lo ultimo que se dibujo: centro, tamaño de un punto de la pantalla y sitio del grupo */
static struct Look shownAt;
static int shownStep = ONE;
static int groupX, groupY;

/* Lo que decide donde va cada nombre: mientras no cambie, no hace falta recolocarlos */
struct View {
	struct Box map, source, covered, hero;
	struct Box gems[GS_CHEST_MARKS];
	bool visited[PLACES_MAX];
};
static struct View placed;
static struct Box dots[PLACES_MAX];   /* w = 0: fuera de lo que se ve */
static struct Box labels[PLACES_MAX]; /* w = 0: no cabe */
static int placedCount = 0;

static void _freeWorld(void) {
	if (worldTexSize > 0) {
		C3D_TexDelete(&world);
	}
	worldTexSize = 0;
}

void gsMapDeinit(void) {
	_freeWorld();
	if (sheetsReady) {
		C3D_TexDelete(&sheets[0].tex);
		C3D_TexDelete(&sheets[1].tex);
		sheetsReady = false;
	}
}

static bool _memory(struct mCore* core, struct GsMemory* m) {
	size_t size;
	m->ewram = core->getMemoryBlock(core, GBA_REGION_EWRAM, &size);
	m->iwram = core->getMemoryBlock(core, GBA_REGION_IWRAM, &size);
	m->vram = core->getMemoryBlock(core, GBA_REGION_VRAM, &size);
	m->io = (const uint8_t*) ((struct GBA*) core->board)->memory.io;
	m->palette = core->getMemoryBlock(core, GBA_REGION_PALETTE_RAM, &size);
	m->romSize = 0;
	m->rom = core->getMemoryBlock(core, GBA_REGION_ROM0, &m->romSize);
	return m->ewram && m->iwram && m->vram && m->io && m->palette && m->rom;
}

void gsMapLoadGame(struct mCore* core, int game, unsigned placeNames, bool keep) {
	struct GsMemory m;
	currentGame = 0;
	names = placeNames;
	sheets[0].valid = sheets[1].valid = false;
	row = 0;
	markCount = 0;
	markFrame = 0;
	if (!keep) {
		_freeWorld();
		worldSeen = false;
		wantWorld = false;
		wide = false;
		loose = false;
	}
	held = false;
	placeCount = 0;
	placedCount = 0;
	memset(&placed, 0, sizeof(placed)); /* otros nombres: colocarlos de nuevo */
	if (_memory(core, &m)) {
		gsMapDataInit(&m, game);
		currentGame = game;
		if (game && names) {
			int i;
			places = gsWorldPlaces(game, &placeCount, &townCount);
			if (placeCount > PLACES_MAX) {
				placeCount = PLACES_MAX;
			}
			for (i = 0; i < placeCount; ++i) {
				if (!gsTextRead(names + places[i].name, placeText[i], sizeof(placeText[i]))) {
					placeText[i][0] = '\0';
				}
			}
		}
	}
}

static void _putWorld(void* context, int x, int y, uint16_t color) {
	gsUiTexel(context, x, y, color);
}

static bool _prepareWorld(const struct GsMemory* m) {
	if (!worldTexSize) {
		struct GsWorldPicture size = gsMapWorldSize();
		int side = size.width > 256 ? 512 : 256;
		worldTexSize = -1;
		if (size.width && C3D_TexInit(&world, side, side, GPU_RGB565)) {
			memset(world.data, 0, world.size);
			if (gsMapWorldDecode(m, _putWorld, &world)) {
				C3D_TexSetFilter(&world, GPU_LINEAR, GPU_LINEAR);
				C3D_TexSetWrap(&world, GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_EDGE);
				C3D_TexFlush(&world);
				worldTexSize = side;
			} else {
				C3D_TexDelete(&world);
			}
		}
	}
	return worldTexSize > 0;
}

static bool _prepareSheets(void) {
	if (sheetsReady) {
		return true;
	}
	if (!C3D_TexInit(&sheets[0].tex, TEX_W, TEX_H, GPU_RGB565)) {
		return false;
	}
	if (!C3D_TexInit(&sheets[1].tex, TEX_W, TEX_H, GPU_RGB565)) {
		C3D_TexDelete(&sheets[0].tex);
		return false;
	}
	C3D_TexSetFilter(&sheets[0].tex, GPU_NEAREST, GPU_NEAREST);
	C3D_TexSetFilter(&sheets[1].tex, GPU_NEAREST, GPU_NEAREST);
	sheets[0].valid = sheets[1].valid = false;
	sheetsReady = true;
	return true;
}

static int _clamp(int value, int low, int high) {
	return value > high ? (high < low ? low : high) : value < low ? low : value;
}

/* Reduccion necesaria para que quepa entero */
static int _fitStep(int w, int h) {
	int stepX = (w * ONE + VIEW_W - 1) / VIEW_W;
	int stepY = (h * ONE + VIEW_H - 1) / VIEW_H;
	int step = stepX > stepY ? stepX : stepY;
	return step < ONE ? ONE : step;
}

static int _shrink(int value, int step) {
	return ((s64) value << 16) / step;
}

/* Primer punto visible de los full que hay: el sitio de siempre, o donde se haya llevado con el dedo.
 * position es el centro en origin + puntos * step; se corrige al llegar al borde. */
static int _viewStart(int usual, s64* position, int origin, int step, int size, int full) {
	int center = loose ? (*position - (s64) origin * ONE) / step : usual;
	int start = _clamp(center - size / 2, 0, full - size);
	if (!loose || start != center - size / 2) {
		*position = (s64) origin * ONE + (s64) (start + size / 2) * step;
	}
	return start;
}

/* La cara del protagonista, dando saltitos */
static void _marker(int x, int y, bool strong) {
	int step = (frames >> 3) & 3;
	if (x < VIEW_X || x >= VIEW_X + VIEW_W || y < VIEW_Y || y >= VIEW_Y + VIEW_H) {
		return; /* se esta mirando otra parte del mapa */
	}
	x = _clamp(x, VIEW_X + 10, VIEW_X + VIEW_W - 10);
	y = _clamp(y, VIEW_Y + 12, VIEW_Y + VIEW_H - 10);
	pinX = x;
	pinY = y;
	gsUiHead(currentGame == 2, x, y - (strong ? (step == 3 ? 1 : step) : 0), strong);
}

/* Un tesoro sin coger, si cae en lo que se ve */
static void _mark(const struct GsMapEvent* mark, int x, int y) {
	if (mark->found && x >= VIEW_X + 3 && x < VIEW_X + VIEW_W - 3 && y >= VIEW_Y + 3 && y < VIEW_Y + VIEW_H - 3) {
		gsUiGem(x, y);
	}
}

static bool _covers(const struct Sheet* sheet, int x, int y, int w, int h) {
	return x >= sheet->x && y >= sheet->y && x + w <= sheet->x + sheet->w && y + h <= sheet->y + sheet->h;
}

/* Pinta unas filas mas de la textura oculta; al acabarla pasa a ser la visible */
static void _paint(const struct GsMemory* m, int step, int viewX, int viewY, int viewW, int viewH, int fullW, int fullH) {
	const struct Sheet* shown = &sheets[front];
	struct Sheet* back = &sheets[!front];
	bool first = !shown->valid || shown->step != step;
	bool covered = !first && _covers(shown, viewX, viewY, viewW, viewH);
	if (!zone.drawable || (zone.busy && covered)) {
		row = 0;
		return;
	}
	if (row && (back->step != step || (!first && !covered && row <= back->h / 2 && !_covers(back, viewX, viewY, viewW, viewH)))) {
		row = 0;
	}
	if (!row) {
		/* El trozo pintado sobresale por todos lados, para poder desplazarse mientras tanto */
		painting = zone;
		back->valid = false;
		back->step = step;
		back->w = fullW < TEX_W ? fullW : TEX_W;
		back->h = fullH < TEX_H ? fullH : TEX_H;
		int marginX = (TEX_W - VIEW_W) / 2;
		int marginY = (TEX_H - VIEW_H) / 2;
		int spareX = 0, spareY = 0;
		if (held && moved) {
			/* Con el dedo, casi todo lo que sobresale va hacia donde se mueve */
			static int lastX, lastY;
			spareX = _clamp((lastX - viewX) * 4, -marginX * 3 / 4, marginX * 3 / 4);
			spareY = _clamp((lastY - viewY) * 4, -marginY * 3 / 4, marginY * 3 / 4);
			lastX = viewX;
			lastY = viewY;
		}
		back->x = _clamp(viewX - marginX - spareX, 0, fullW - back->w);
		back->y = _clamp(viewY - marginY - spareY, 0, fullH - back->h);
	}
	int end = row + (first ? ROWS_FIRST : covered ? ROWS_PER_FRAME : ROWS_DRAG);
	if (end > back->h) {
		end = back->h;
	}
	for (; row < end; ++row) {
		int y = painting.top + (((s64) (back->y + row) * step + step / 2) >> 16);
		int x;
		for (x = 0; x < back->w; ++x) {
			int px = painting.left + (((s64) (back->x + x) * step + step / 2) >> 16);
			gsUiTexel(&back->tex, x, row, gsMapZonePixel(m, &painting, px, y));
		}
	}
	if (row >= back->h) {
		C3D_TexFlush(&back->tex);
		back->valid = true;
		front = !front;
		row = 0;
	}
}

static bool _drawZone(const struct GsMemory* m, bool canPaint) {
	int fit = _fitStep(zone.width, zone.height);
	int step = wide || fit < 2 * ONE ? fit : 2 * ONE;
	int fullW = _shrink(zone.width, step);
	int fullH = _shrink(zone.height, step);
	int markX = _shrink(zone.x - zone.left, step);
	int markY = _shrink(zone.y - zone.top, step);
	int w = fullW < VIEW_W ? fullW : VIEW_W;
	int h = fullH < VIEW_H ? fullH : VIEW_H;
	int viewX = _viewStart(markX, &look.x, zone.left, step, w, fullW);
	int viewY = _viewStart(markY, &look.y, zone.top, step, h, fullH);
	shownAt = look;
	shownStep = step;
	int left = VIEW_X + (VIEW_W - w) / 2;
	int top = VIEW_Y + (VIEW_H - h) / 2;

	if (canPaint) {
		_paint(m, step, viewX, viewY, w, h, fullW, fullH);
	}
	const struct Sheet* sheet = &sheets[front];
	if (!sheet->valid) {
		return false;
	}
	/* Parte de lo visible que ya esta pintada. Si se pinto con otra reduccion (zoom
	 * recien cambiado, o en un combate, cuando no se puede pintar) se estira. */
	int x0 = _clamp((s64) sheet->x * sheet->step / step, viewX, viewX + w);
	int y0 = _clamp((s64) sheet->y * sheet->step / step, viewY, viewY + h);
	int x1 = _clamp((s64) (sheet->x + sheet->w) * sheet->step / step, viewX, viewX + w);
	int y1 = _clamp((s64) (sheet->y + sheet->h) * sheet->step / step, viewY, viewY + h);
	if (x1 > x0 && y1 > y0) {
		int u0 = (s64) x0 * step / sheet->step;
		int v0 = (s64) y0 * step / sheet->step;
		int u1 = (s64) x1 * step / sheet->step;
		int v1 = (s64) y1 * step / sheet->step;
		ctrActivateTexture(&sheet->tex);
		ctrAddRectEx(0xFFFFFFFF, left + x0 - viewX, top + y0 - viewY, x1 - x0, y1 - y0, u0 - sheet->x, v0 - sheet->y, u1 - u0, v1 - v0, 0);
	}
	int i;
	for (i = 0; i < markCount; ++i) {
		/* De una casa se ve solo la habitacion en la que se esta */
		if (marks[i].x >= zone.left && marks[i].x < zone.left + zone.width && marks[i].y >= zone.top - 16 && marks[i].y < zone.top + zone.height) {
			_mark(&marks[i], left + _shrink(marks[i].x - zone.left, step) - viewX, top + _shrink(marks[i].y - zone.top, step) - viewY);
		}
	}
	_marker(left + markX - viewX, top + markY - viewY, true);
	return true;
}

void gsMapCover(int x, int y, int w, int h) {
	covered = (struct Box) { x, y, w, h };
}

static bool _overlap(const struct Box* a, const struct Box* b) {
	return a->x < b->x + b->w && b->x < a->x + a->w && a->y < b->y + b->h && b->y < a->y + a->h;
}

static int _onMap(int value, int from, int to, int src, int size) {
	return to + (value - from) * size / src;
}

static void _place(struct GUIFont* font, const struct View* v) {
	struct Box boxes[PLACES_MAX + 2 + GS_CHEST_MARKS];
	const struct Box* map = &v->map;
	int used = 0;
	int i, j, side;
	boxes[used++] = v->covered;
	boxes[used++] = v->hero;
	for (i = 0; i < GS_CHEST_MARKS; ++i) {
		if (v->gems[i].w) {
			boxes[used++] = v->gems[i];
		}
	}
	/* Con el mundo entero a la vista, solo los pueblos: no hay sitio para mas */
	placedCount = v->source.w > VIEW_W / 2 ? townCount : placeCount;
	for (i = 0; i < placedCount; ++i) {
		int x = _onMap(places[i].x, v->source.x, map->x, v->source.w, map->w);
		int y = _onMap(places[i].y, v->source.y, map->y, v->source.h, map->h);
		bool visible = v->visited[i] && x >= map->x + 2 && x <= map->x + map->w - 2 && y >= map->y + 2 && y <= map->y + map->h - 2;
		dots[i] = (struct Box) { x - 2, y - 2, visible ? 4 : 0, 4 };
	}
	for (i = 0; i < placedCount; ++i) {
		labels[i].w = 0;
		if (!dots[i].w || !placeText[i][0]) {
			continue;
		}
		int w = gsUiWidth(font, placeText[i], strlen(placeText[i])) + 3;
		int x = dots[i].x + 2;
		int y = dots[i].y + 2;
		const struct Box tries[4] = {
			{ x + 4, y - LABEL_H / 2, w, LABEL_H },
			{ x - 4 - w, y - LABEL_H / 2, w, LABEL_H },
			{ x - w / 2, y - 4 - LABEL_H, w, LABEL_H },
			{ x - w / 2, y + 4, w, LABEL_H },
		};
		for (side = 0; side < 4 && !labels[i].w; ++side) {
			const struct Box* box = &tries[side];
			bool fits = box->x >= VIEW_X && box->x + w <= VIEW_X + VIEW_W && box->y >= VIEW_Y && box->y + LABEL_H <= VIEW_Y + VIEW_H;
			for (j = 0; fits && j < used; ++j) {
				fits = !_overlap(box, &boxes[j]);
			}
			for (j = 0; fits && j < placedCount; ++j) {
				fits = !dots[j].w || !_overlap(box, &dots[j]);
			}
			if (fits) {
				labels[i] = *box;
				boxes[used++] = *box;
			}
		}
	}
}

/* El propio juego apunta en la partida los lugares por los que se ha pasado */
static bool _visited(const u8* ram, const struct GsWorldPlace* place) {
	unsigned i;
	for (i = 0; i < sizeof(place->seen) && place->seen[i]; ++i) {
		unsigned flag = GS_SEEN_FLAGS + place->seen[i];
		if (place->seen[i] == GS_SEEN_ALWAYS || ram[GS_EVENT_FLAGS + (flag >> 3)] >> (flag & 7) & 1) {
			return true;
		}
	}
	return false;
}

/* Un punto en cada lugar visitado y su nombre al lado, si cabe sin pisar a otro. Los pueblos eligen antes. */
static void _drawPlaces(const u8* ram, struct GUIFont* font, const struct Box* map, const struct Box* source) {
	struct View view;
	int i;
	memset(&view, 0, sizeof(view));
	view.map = *map;
	view.source = *source;
	view.covered = covered;
	if (worldSeen) {
		view.hero = (struct Box) { _onMap(worldX, source->x, map->x, source->w, map->w) - 9, _onMap(worldY, source->y, map->y, source->h, map->h) - 11, 18, 20 };
	}
	for (i = 0; onWorld && i < markCount; ++i) {
		if (marks[i].found) {
			view.gems[i] = (struct Box) { _onMap(marks[i].x, source->x, map->x, source->w, map->w) - 5, _onMap(marks[i].y, source->y, map->y, source->h, map->h) - 5, 10, 10 };
		}
	}
	for (i = 0; i < placeCount; ++i) {
		view.visited[i] = _visited(ram, &places[i]);
	}
	if (memcmp(&view, &placed, sizeof(view))) {
		placed = view;
		_place(font, &placed);
	}
	for (i = 0; i < placedCount; ++i) {
		if (dots[i].w) {
			gsRect(dots[i].x, dots[i].y, 4, 4, 0xFF281800);
			gsRect(dots[i].x + 1, dots[i].y + 1, 2, 2, i < townCount ? COL_TEXT : COL_LABEL);
		}
	}
	for (i = 0; i < placedCount; ++i) {
		if (labels[i].w) {
			gsRect(labels[i].x, labels[i].y, labels[i].w, LABEL_H, 0xA0281800);
			gsUiText(font, labels[i].x + 2, labels[i].y + 9, GUI_ALIGN_LEFT, i < townCount ? COL_TEXT : COL_LABEL, "%s", placeText[i]);
		}
	}
}

static void _drawWorld(const u8* ram, struct GUIFont* font) {
	struct GsWorldPicture size = gsMapWorldSize();
	int w, h, srcX, srcY, srcW, srcH;
	if (wide) {
		/* Entero, lo mas grande que quepa */
		h = VIEW_H;
		w = size.width * h / size.height;
		if (w > VIEW_W) {
			w = VIEW_W;
			h = size.height * w / size.width;
		}
		srcX = srcY = 0;
		srcW = size.width;
		srcH = size.height;
		look = (struct Look) { (s64) srcW * ONE / 2, (s64) srcH * ONE / 2 };
	} else {
		const int zoom = 2;
		srcW = VIEW_W / zoom < size.width ? VIEW_W / zoom : size.width;
		srcH = VIEW_H / zoom < size.height ? VIEW_H / zoom : size.height;
		w = srcW * zoom;
		h = srcH * zoom;
		srcX = _viewStart(worldSeen ? worldX : size.width / 2, &look.x, 0, ONE, srcW, size.width);
		srcY = _viewStart(worldSeen ? worldY : size.height / 2, &look.y, 0, ONE, srcH, size.height);
	}
	shownAt = look;
	shownStep = srcW * ONE / w;
	int left = VIEW_X + (VIEW_W - w) / 2;
	int top = VIEW_Y + (VIEW_H - h) / 2;
	ctrActivateTexture(&world);
	ctrAddRectEx(0xFFFFFFFF, left, top, w, h, srcX, srcY, srcW, srcH, 0);
	_drawPlaces(ram, font, &(struct Box) { left, top, w, h }, &(struct Box) { srcX, srcY, srcW, srcH });
	int i;
	for (i = 0; onWorld && i < markCount; ++i) {
		_mark(&marks[i], left + (marks[i].x - srcX) * w / srcW, top + (marks[i].y - srcY) * h / srcH);
	}
	if (worldSeen) {
		_marker(left + (worldX - srcX) * w / srcW, top + (worldY - srcY) * h / srcH, onWorld);
	}
}

static bool _showingWorld(void) {
	return onWorld || (wantWorld && !gsTowerOpened());
}

bool gsMapPinIn(int x, int y, int w, int h) {
	return !held && pinX > x - 12 && pinX < x + w + 12 && pinY > y - 12 && pinY < y + h + 14;
}

int gsMapPlace(struct mCore* core) {
	struct GsMemory m;
	int x, y;
	if (!currentGame || !_memory(core, &m)) {
		return -1;
	}
	return gsMapOnWorld(&m, &x, &y) ? PLACE_WORLD : gsMapPlaceName(&m);
}

void gsMapPlaceText(int place, char* out, size_t size) {
	if (place < 0 || !names || !gsTextRead(names + place, out, size) || !out[0]) {
		snprintf(out, size, "%s", gsT(place == PLACE_WORLD ? "Mundo" : "Zona actual"));
	}
}

/* Empieza a mirar a otra parte, partiendo de lo que se ve */
static void _lookFrom(struct Look from) {
	look = from;
	if (!loose) {
		loose = true;
		leftX = groupX;
		leftY = groupY;
	}
}

void gsMapTouch(int x, int y) {
	held = false;
	if (y < HEAD_H && x >= SWITCH_X && x < ZOOM_X) {
		/* La torre no esta en el mundo */
		if (!onWorld && !gsTowerOpened()) {
			wantWorld = !wantWorld;
			if (!worldSeen) {
				/* Sin saber donde esta el grupo, el mundo empieza entero */
				wide = wantWorld;
			}
		}
	} else if (y < HEAD_H && x >= ZOOM_X) {
		if (zoomable) {
			wide = !wide;
			loose = false;
		}
	} else if (y >= HEAD_H) {
		held = true;
		moved = false;
		heldX = x;
		heldY = y;
	}
}

void gsMapDrag(int x, int y) {
	if (!held) {
		return;
	}
	int dx = x - heldX;
	int dy = y - heldY;
	if (!moved && dx * dx + dy * dy < DRAG_MIN * DRAG_MIN) {
		return;
	}
	moved = true;
	heldX = x;
	heldY = y;
	if (!wide && (dx || dy)) {
		_lookFrom((struct Look) { shownAt.x - (s64) dx * shownStep, shownAt.y - (s64) dy * shownStep });
	}
}

void gsMapRelease(void) {
	if (held && !moved && zoomable) {
		/* Un toque: de entero a cerca se va al sitio tocado */
		wide = !wide;
		loose = false;
		if (!wide) {
			_lookFrom((struct Look) {
				shownAt.x + (s64) (heldX - VIEW_X - VIEW_W / 2) * shownStep,
				shownAt.y + (s64) (heldY - VIEW_Y - VIEW_H / 2) * shownStep
			});
		}
	}
	held = false;
}

/* El mapa vuelve con el grupo en cuanto echa a andar, o al cambiar de mapa */
static void _follow(void) {
	bool showing = _showingWorld();
	int limit = showing ? 0 : 16;
	groupX = showing ? worldX : zone.x;
	groupY = showing ? worldY : zone.y;
	if (showing != lookingWorld) {
		loose = false;
		held = false;
	} else if (!held && loose && (abs(groupX - leftX) > limit || abs(groupY - leftY) > limit)) {
		loose = false;
	}
	lookingWorld = showing;
}

void gsMapDraw(struct mCore* core, struct GUIFont* font, int bottom) {
	struct GsMemory m;
	char name[32] = "";
	const char* message = NULL;
	++frames;
	viewH = bottom - VIEW_Y - 6;
	if (!currentGame || !_memory(core, &m)) {
		return;
	}
	int x, y;
	onWorld = gsMapOnWorld(&m, &x, &y);
	if (onWorld) {
		worldX = x;
		worldY = y;
		worldSeen = true;
		wantWorld = false;
		zoneKnown = false;
	}
	bool fresh = !onWorld && gsMapReadZone(&m, &zone);
	if (fresh) {
		/* Al cambiar de sitio lo pintado ya no sirve */
		u32 key = gsMapZoneKey(&m, &zone);
		if (!zoneKnown || key != zoneKey) {
			sheets[0].valid = sheets[1].valid = false;
			row = 0;
			zoneKey = key;
			zoneKnown = true;
			markFrame = 0;
			if (!_showingWorld()) {
				loose = false;
				held = false;
			}
		}
	}
	_follow();
	pinX = pinY = -100;
	if ((onWorld || fresh) && frames >= markFrame) {
		u8 ids[GS_CHEST_MARKS];
		if (!gsChestsMarked()) {
			markCount = 0;
		} else if (currentGame == 2) {
			markCount = gsChestsEvents(m.ewram, ids);
		} else {
			markCount = gsMapTreasures(&m, ids, GS_CHEST_MARKS);
		}
		gsMapFindEvents(&m, ids, markCount, marks);
		markFrame = frames + MARKS_EVERY;
	}

	zoomable = _showingWorld() || (zoneKnown && _fitStep(zone.width, zone.height) > 2 * ONE);

	bool alone = onWorld || gsTowerOpened();
	gsUiWindow(0, 0, alone ? ZOOM_X : SWITCH_X, HEAD_H);
	gsUiWindow(0, HEAD_H, 320, bottom - HEAD_H);
	gsRect(VIEW_X, VIEW_Y, VIEW_W, VIEW_H, COL_BLACK);
	if (_showingWorld()) {
		if (_prepareWorld(&m)) {
			_drawWorld(m.ewram, font);
		} else {
			message = "Mapa del mundo no disponible";
		}
	} else if (!zoneKnown || !_prepareSheets()) {
		message = "Aquí no hay mapa";
	} else if (!_drawZone(&m, fresh)) {
		message = fresh && zone.drawable ? "Dibujando el mapa..." : "El mapa vuelve al seguir andando";
	}

	gsMapPlaceText(_showingWorld() ? PLACE_WORLD : gsMapPlaceName(&m), name, sizeof(name));
	gsUiTitle(font, 12, 20, GUI_ALIGN_LEFT, COL_TEXT, name);
	if (!alone) {
		gsUiButton(font, SWITCH_X, 0, BUTTON_W, HEAD_H, BTN_ON, _showingWorld() ? "Ver zona" : "Ver mundo");
	}
	gsUiButton(font, ZOOM_X, 0, BUTTON_W, HEAD_H, zoomable ? BTN_ON : BTN_OFF, wide || !zoomable ? "Acercar" : "Alejar");
	if (message) {
		gsUiText(font, 160, VIEW_Y + VIEW_H / 2, GUI_ALIGN_HCENTER, COL_TEXT, "%s", message);
	}
}
