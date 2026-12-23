/* Cofres y tesoros que faltan en cada lugar (proyecto GoldenSun3DS).
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include "gs-chests.h"

#include "gs-items.h"
#include "gs-lang.h"
#include "gs-text.h"
#include "gs-ui.h"

#include <mgba/core/config.h>

#include <stdio.h>
#include <string.h>

#define FLAGS 0x40
#define PLACE_WORLD_MAP 2

#define STRIP_Y 179
#define STRIP_H 27
#define BACK_W 67
#define PAGE_W 60
#define MARKS_W 88
#define HEAD_H 31
#define ROW_H 21

#define PLACE_ROWS 7
#define PLACES_PAGE (PLACE_ROWS * 2)
#define CHEST_ROWS 7
#define CHESTS_PAGE (CHEST_ROWS * 2)

static const struct GsChest* chests;
static int count = 0;
static unsigned items;
static u32 stateAt;
static const struct GsChestEvent* events;
static int eventCount = 0;

/* Los de un lugar van seguidos: first a first + size */
static struct Zone {
	int first, size;
	char name[32];
} zones[GS_CHEST_PLACES];
static int zoneCount = 0;

static bool shown = false;
static int zone = -1;
static int page = 0;
static int seen = -1;
static int wasHere = -1;
static bool direct = false; /* abierto en un lugar: al volver se cierra */
static bool marks = true;
static bool marksChanged = false;

static void _placeName(unsigned names, int place, char* out, size_t size) {
	if (!names || !gsTextRead(names + place, out, size) || !out[0]) {
		snprintf(out, size, "%s", gsT("Zona actual"));
	}
}

static unsigned placeNames;

void gsChestsLoadGame(int game, unsigned places, unsigned itemNames) {
	int i;
	placeNames = places;
	items = itemNames;
	stateAt = game == 2 ? 0x420 : 0x400;
	zoneCount = 0;
	count = 0;
	eventCount = 0;
	seen = -1;
	/* Sin nombres no se sabria de que lugar es cada uno */
	if (!game || !places || !itemNames) {
		shown = false;
		return;
	}
	chests = gsChestsData(game, &count);
	if (game == 2) {
		events = gsChestsEventData(&eventCount);
	}
	for (i = 0; i < count; ++i) {
		if (!i || chests[i].place != chests[i - 1].place) {
			if (zoneCount == GS_CHEST_PLACES) {
				count = i;
				break;
			}
			zones[zoneCount].first = i;
			zones[zoneCount].size = 0;
			_placeName(places, chests[i].place, zones[zoneCount].name, sizeof(zones->name));
			++zoneCount;
		}
		++zones[zoneCount - 1].size;
	}
}

void gsChestsShow(bool open) {
	shown = open && count;
	/* Lo primero, el lugar en el que se esta */
	zone = wasHere;
	direct = zone >= 0;
	page = 0;
	seen = -1;
}

void gsChestsShowPlaces(void) {
	gsChestsShow(true);
	zone = -1;
	direct = false;
	page = wasHere < 0 ? 0 : wasHere / PLACES_PAGE;
}

void gsChestsLoad(const struct mCoreConfig* config) {
	int value;
	marks = !mCoreConfigGetIntValue(config, "gsMarks", &value) || value;
	marksChanged = false;
}

void gsChestsSave(struct mCoreConfig* config) {
	if (marksChanged) {
		marksChanged = false;
		mCoreConfigSetIntValue(config, "gsMarks", marks);
		mCoreConfigSave(config);
	}
}

static bool _flag(const u8* ram, unsigned flag) {
	return ram[FLAGS + (flag >> 3)] >> (flag & 7) & 1;
}

bool gsChestsMarked(void) {
	return marks && count;
}

int gsChestsEvents(const u8* ram, u8 ids[GS_CHEST_MARKS]) {
	unsigned scene = ram[stateAt] | (ram[stateAt + 1] << 8);
	int i, n = 0;
	for (i = 0; i < eventCount && n < GS_CHEST_MARKS; ++i) {
		if (events[i].scene == scene && !_flag(ram, events[i].flag)) {
			ids[n++] = events[i].id;
		}
	}
	return n;
}

/* Un mismo lugar puede tener varios numeros con igual nombre */
static int _here(int place) {
	static int lastPlace = -1;
	static int last = -1;
	static unsigned lastNames = 0;
	char name[32];
	int i;
	if (place == lastPlace && lastNames == placeNames) {
		return last;
	}
	lastPlace = place;
	lastNames = placeNames;
	last = -1;
	if (place != -1 && zoneCount) {
		_placeName(placeNames, place < 0 ? PLACE_WORLD_MAP : place, name, sizeof(name));
		for (i = 0; i < zoneCount; ++i) {
			if (!strcmp(zones[i].name, name)) {
				last = i;
			}
		}
	}
	return last;
}

void gsChestsRead(const u8* ram, int place, struct GsChestsView* view) {
	int i;
	memset(view, 0, sizeof(*view));
	for (i = 0; i < count; ++i) {
		if (_flag(ram, chests[i].flag)) {
			view->taken[i / 32] |= 1u << (i % 32);
		}
	}
	wasHere = _here(place);
	view->here = wasHere;
	view->scene = ram[stateAt] | (ram[stateAt + 1] << 8);
	view->open = shown;
	view->marks = marks;
	view->zone = zone;
	view->page = page;
	view->seen = seen;
}

static bool _taken(const struct GsChestsView* view, int i) {
	return view->taken[i / 32] >> (i % 32) & 1;
}

int gsChestsCount(const struct GsChestsView* view, int* done) {
	int i;
	*done = 0;
	for (i = 0; i < count; ++i) {
		*done += _taken(view, i);
	}
	return count;
}

static int _done(const struct GsChestsView* view, int z) {
	int i, done = 0;
	for (i = 0; i < zones[z].size; ++i) {
		done += _taken(view, zones[z].first + i);
	}
	return done;
}

/* Los que faltan, delante. Devuelve cuantos hay. */
static int _sorted(const struct GsChestsView* view, int* out) {
	const struct Zone* z = &zones[view->zone];
	int i, round, n = 0;
	for (round = 0; round < 2; ++round) {
		for (i = z->first; i < z->first + z->size; ++i) {
			if (_taken(view, i) == round) {
				out[n++] = i;
			}
		}
	}
	return n;
}

static int _pages(const struct GsChestsView* view) {
	return view->zone < 0 ? (zoneCount + PLACES_PAGE - 1) / PLACES_PAGE : (zones[view->zone].size + CHESTS_PAGE - 1) / CHESTS_PAGE;
}

void gsChestsTouch(const struct GsChestsView* view, int x, int y) {
	int side = x >= 160;
	if (y >= STRIP_Y) {
		if (x >= 320 - BACK_W) {
			if (view->zone < 0 || direct) {
				shown = false;
			} else {
				/* A la lista, por la pagina en la que esta ese lugar */
				page = view->zone / PLACES_PAGE;
				zone = -1;
				seen = -1;
			}
		} else if (_pages(view) > 1 && x >= 320 - BACK_W - PAGE_W) {
			page = (view->page + 1) % _pages(view);
			seen = -1;
		} else if (x < MARKS_W) {
			marks = !marks;
			marksChanged = true;
		}
		return;
	}
	if (view->zone < 0) {
		int row = (y - HEAD_H) / ROW_H;
		int picked = view->page * PLACES_PAGE + side * PLACE_ROWS + row;
		if (y >= HEAD_H && row < PLACE_ROWS && picked < zoneCount) {
			zone = picked;
			page = 0;
		}
		return;
	}
	int order[GS_CHESTS_MAX];
	int n = _sorted(view, order);
	int row = (y - HEAD_H) / ROW_H;
	int at = view->page * CHESTS_PAGE + side * CHEST_ROWS + row;
	seen = -1;
	if (y >= HEAD_H && row < CHEST_ROWS && at < n && !_taken(view, order[at]) && view->seen != order[at]) {
		seen = order[at];
	}
}

static void _drawPlaces(struct GUIFont* font, const struct GsChestsView* view) {
	int i, all;
	int total = gsChestsCount(view, &all);
	gsUiWindow(0, 0, 320, HEAD_H);
	gsUiTitle(font, 12, 20, GUI_ALIGN_LEFT, COL_TEXT, "Cofres");
	gsUiText(font, 308, 20, GUI_ALIGN_RIGHT, all == total ? COL_GOOD : COL_GOLD, "%i / %i", all, total);
	gsUiWindow(0, HEAD_H, 160, STRIP_Y - HEAD_H);
	gsUiWindow(160, HEAD_H, 160, STRIP_Y - HEAD_H);
	for (i = 0; i < PLACES_PAGE && view->page * PLACES_PAGE + i < zoneCount; ++i) {
		int z = view->page * PLACES_PAGE + i;
		int x = i / PLACE_ROWS * 160;
		int y = HEAD_H + i % PLACE_ROWS * ROW_H + 15;
		int done = _done(view, z);
		char text[16];
		snprintf(text, sizeof(text), "%i/%i", done, zones[z].size);
		int room = 140 - gsUiWidth(font, text, strlen(text));
		u32 color = z == view->here ? COL_GOLD : done == zones[z].size ? COL_OFF : COL_TEXT;
		gsUiText(font, x + 9, y, GUI_ALIGN_LEFT, color, "%.*s", gsUiFit(font, zones[z].name, room), zones[z].name);
		gsUiText(font, x + 152, y, GUI_ALIGN_RIGHT, color, "%s", text);
	}
}

static void _content(const struct GsChest* c, char* out, size_t size) {
	if (c->kind == CHEST_COINS) {
		snprintf(out, size, gsT("%u monedas"), c->content);
	} else if (c->kind == CHEST_MIMIC) {
		snprintf(out, size, "%s", gsT("Un mímico"));
	} else if (c->kind == CHEST_TABLET) {
		snprintf(out, size, "%s", gsT("Tablilla"));
	} else if (!gsTextRead(items + c->content, out, size)) {
		snprintf(out, size, gsT("Objeto %u"), c->content);
	}
}

static void _drawZone(struct GUIFont* font, const struct GsChestsView* view) {
	const struct Zone* z = &zones[view->zone];
	int order[GS_CHESTS_MAX];
	int n = _sorted(view, order);
	int done = _done(view, view->zone);
	int i;
	char text[48];
	gsUiWindow(0, 0, 320, HEAD_H);
	gsUiTitle(font, 12, 20, GUI_ALIGN_LEFT, COL_TEXT, z->name);
	if (done == z->size) {
		snprintf(text, sizeof(text), "%s", gsT("Completo"));
	} else {
		snprintf(text, sizeof(text), gsT(z->size - done == 1 ? "Falta %i de %i" : "Faltan %i de %i"), z->size - done, z->size);
	}
	gsUiText(font, 308, 20, GUI_ALIGN_RIGHT, done == z->size ? COL_GOOD : COL_GOLD, "%s", text);
	gsUiWindow(0, HEAD_H, 160, STRIP_Y - HEAD_H);
	gsUiWindow(160, HEAD_H, 160, STRIP_Y - HEAD_H);
	for (i = 0; i < CHESTS_PAGE && view->page * CHESTS_PAGE + i < n; ++i) {
		int at = order[view->page * CHESTS_PAGE + i];
		const struct GsChest* c = &chests[at];
		int x = i / CHEST_ROWS * 160;
		int y = HEAD_H + 1 + i % CHEST_ROWS * ROW_H;
		bool taken = _taken(view, at);
		bool near = !taken && view->scene && (c->scenes[0] == view->scene || c->scenes[1] == view->scene) && view->zone == view->here;
		if (taken || view->seen == at) {
			_content(c, text, sizeof(text));
			if (c->kind == CHEST_ITEM) {
				gsUiItem(gsItemsIcon(c->content), x + 8, y + 3);
			}
		} else if (c->kind == CHEST_TABLET) {
			snprintf(text, sizeof(text), "%s", gsT(near ? "Tablilla, por aquí" : "Tablilla"));
		} else {
			snprintf(text, sizeof(text), "%s", gsT(c->chest ? near ? "Cofre, por aquí" : "Cofre" : near ? "Otro tesoro, por aquí" : "Otro tesoro"));
		}
		if (!taken && view->seen != at) {
			gsUiText(font, x + 16, y + 15, GUI_ALIGN_HCENTER, near ? COL_GOLD : COL_LABEL, "?");
		}
		gsUiText(font, x + 28, y + 15, GUI_ALIGN_LEFT, taken ? COL_OFF : near || view->seen == at ? COL_GOLD : COL_TEXT, "%.*s", gsUiFit(font, text, 124), text);
	}
}

void gsChestsDraw(struct GUIFont* font, const struct GsChestsView* view) {
	int pages = _pages(view);
	int w = 320 - BACK_W - (pages > 1 ? PAGE_W : 0);
	const char* note = "Toca un lugar";
	if (view->zone < 0) {
		_drawPlaces(font, view);
	} else {
		_drawZone(font, view);
		note = _done(view, view->zone) == zones[view->zone].size ? "Ya está todo" : "Toca para ver";
	}
	gsUiButton(font, 0, STRIP_Y, MARKS_W, STRIP_H, BTN_ON, view->marks ? "En mapa: sí" : "En mapa: no");
	gsUiWindow(MARKS_W, STRIP_Y, w - MARKS_W, STRIP_H);
	gsUiText(font, MARKS_W + (w - MARKS_W) / 2, STRIP_Y + 18, GUI_ALIGN_HCENTER, COL_TEXT, "%s", gsT(note));
	if (pages > 1) {
		char text[16];
		snprintf(text, sizeof(text), gsT("Más %i/%i"), view->page + 1, pages);
		gsUiButton(font, w, STRIP_Y, PAGE_W, STRIP_H, BTN_ON, text);
	}
	gsUiButton(font, 320 - BACK_W, STRIP_Y, BACK_W, STRIP_H, BTN_ON, "Volver");
}

bool gsChestsButton(struct GUIFont* font, const struct GsChestsView* view, int x, int y, int w, int h) {
	char text[32];
	if (!count) {
		return false;
	}
	if (view->here < 0) {
		snprintf(text, sizeof(text), "%s", gsT("Cofres"));
	} else {
		snprintf(text, sizeof(text), "%s %i/%i", gsT("Cofres"), _done(view, view->here), zones[view->here].size);
	}
	gsUiButton(font, x, y, w, h, BTN_ON, text);
	return true;
}
