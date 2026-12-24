/* Enemigos derrotados, con sus datos (proyecto GoldenSun3DS).
 *
 * El propio juego apunta en la partida a quien se ha derrotado; los datos salen de la ROM.
 * Direcciones: ver docs/RAM_MAP.md.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include "gs-bestiary.h"

#include "gs-items.h"
#include "gs-lang.h"
#include "gs-region.h"
#include "gs-shortcuts.h"
#include "gs-skin.h"
#include "gs-text.h"
#include "gs-tower.h"
#include "gs-ui.h"

#include <stdio.h>
#include <string.h>

#define EVENT_FLAGS 0x40
#define BEATEN_FLAGS 0x608 /* de la fila 0 */

/* Comienzo de la fila, igual en los dos juegos */
#define OFF_LEVEL 15
#define OFF_HP 16
#define OFF_PP 18
#define OFF_ATTACK 20
#define OFF_DEFENSE 22
#define OFF_AGILITY 24
#define OFF_LUCK 26

#define ELEMENT_ROWS 44
#define ELEMENT_SIZE 24
#define ELEMENT_OFF_RESIST 10 /* poder y resistencia de cada elemento, seguidos */

#define MOVES 8
#define MOVE_ATTACK 1
#define MOVE_DEFEND 2

#define NAME_SIZE 24
#define LEVEL_MAX 99

#define STRIP_Y 179
#define STRIP_H 27
#define BACK_W 67
#define ARROW_W 36
#define NEXT_X (320 - BACK_W - ARROW_W)
#define PREVIOUS_X (NEXT_X - ARROW_W)

#define ROW_H 29
#define ROWS 5
#define THUMB_W 42
#define HEAD_H 31
#define PAGE (ROWS * 2)

#define PICTURE_W (GS_ENEMY_W + 8)
#define TITLE_H 26
#define STATS_Y TITLE_H
#define ELEMENTS_Y (GS_ENEMY_H + 8)
#define LOOT_Y (ELEMENTS_Y + 26)
#define MOVES_Y (LOOT_Y + 36)

static const struct {
	u32 rows;
	u32 elements;
	u16 names[2]; /* mensaje con el nombre de la fila 0, en la inglesa y en la española */
	u16 count;
	u8 size;
	u8 element, moves, coins, item, chance, exp;
} games[2] = {
	{ 0x80EC8, 0x88E38, { 655, 902 }, 165, 0x54, 0x34, 0x38, 0x4C, 0x4E, 0x50, 0x52 },
	{ 0xB9E7C, 0xC6684, { 1068, 1529 }, 379, 0x4C, 0x2A, 0x2E, 0x42, 0x44, 0x46, 0x48 },
};

static int game; /* 0 si no hay datos */
static const u8* cart;
static size_t cartSize;
static const u8* table;
static const u8* elements;
static unsigned items;
static char names[GS_FOES_MAX][NAME_SIZE];
static u16 order[GS_FOES_MAX]; /* por nivel */
static u16 same[GS_FOES_MAX]; /* la primera fila identica a esta */
static int orderCount;

static bool shown = false;
static int page = 0;
static int picked = -1;
static int wanted = -1; /* fila que hay que buscar en la lista */
static bool direct = false;
static unsigned dropped = 0;

static unsigned _u16(const u8* p) {
	return p[0] | (p[1] << 8);
}

static const u8* _row(int i) {
	return &table[i * games[game - 1].size];
}

static const u8* _elements(int i) {
	int index = _row(i)[games[game - 1].element];
	return &elements[(index < ELEMENT_ROWS ? index : 0) * ELEMENT_SIZE];
}

/* Con otros ataques o botin son fichas distintas: los jefes con varias formas */
static bool _identical(int a, int b) {
	return !strcmp(names[a], names[b]) && !memcmp(_row(a) + OFF_LEVEL, _row(b) + OFF_LEVEL, games[game - 1].size - OFF_LEVEL);
}

/* Probabilidad de que suelte ese objeto: 1 de cada 2^(n - 1). 0 si no lo suelta. */
static int _chance(int row, unsigned item) {
	const u8* p = _row(row);
	return ITEM_ID(_u16(&p[games[game - 1].item])) == item ? _u16(&p[games[game - 1].chance]) : 0;
}

void gsBestiaryLoadGame(int number, const u8* rom, size_t romSize, const struct GsRegionTexts* texts) {
	int region = gsRegion(rom);
	int i, j, level;
	game = 0;
	orderCount = 0;
	if (number < 1 || number > 2 || !texts || region < 0) {
		shown = false;
		return;
	}
	u32 rows = gsRegionData(rom, number, games[number - 1].rows);
	u32 at = gsRegionData(rom, number, games[number - 1].elements);
	int count = games[number - 1].count;
	if (romSize < rows + count * games[number - 1].size || romSize < at + ELEMENT_ROWS * ELEMENT_SIZE) {
		shown = false;
		return;
	}
	game = number;
	cart = rom;
	cartSize = romSize;
	table = &rom[rows];
	elements = &rom[at];
	items = texts->items;
	for (i = 0; i < count; ++i) {
		if (!gsTextRead(games[number - 1].names[region] + i, names[i], NAME_SIZE)) {
			names[i][0] = '\0';
		}
	}
	/* Las filas sin nivel no se usan */
	for (level = 1; level <= LEVEL_MAX; ++level) {
		int first = orderCount;
		for (i = 0; i < count; ++i) {
			if (_row(i)[OFF_LEVEL] != level || !names[i][0]) {
				continue;
			}
			same[i] = i;
			for (j = first; j < orderCount; ++j) {
				if (_identical(i, order[j])) {
					same[i] = same[order[j]];
					break;
				}
			}
			order[orderCount++] = i;
		}
	}
	/* Los del mismo nombre, seguidos y detras del mas debil: en la lista salen como uno */
	for (i = 0; i < orderCount; ++i) {
		int next = i + 1;
		for (j = i + 1; j < orderCount; ++j) {
			if (!strcmp(names[order[j]], names[order[i]])) {
				u16 row = order[j];
				memmove(&order[next + 1], &order[next], (j - next) * sizeof(*order));
				order[next++] = row;
			}
		}
		i = next - 1;
	}
}

bool gsBestiaryKnown(void) {
	return game;
}

void gsBestiaryShow(bool open) {
	shown = open && game;
	picked = -1;
	wanted = -1;
	direct = false;
	dropped = 0;
	if (!shown) {
		page = 0;
	}
}

static bool _beaten(const u8* ram, int row) {
	unsigned flag = BEATEN_FLAGS + row;
	if (gsTowerInside()) {
		return gsTowerBeaten(row);
	}
	return ram[EVENT_FLAGS + (flag >> 3)] >> (flag & 7) & 1;
}

bool gsBestiaryHas(const u8* ram, int enemy) {
	int row = enemy - GS_FIRST_ENEMY;
	int i;
	if (!game || row < 0 || row >= games[game - 1].count) {
		return false;
	}
	for (i = 0; i < orderCount && order[i] != row; ++i) {
	}
	if (i == orderCount) {
		return false;
	}
	/* Vale haber derrotado a otro identico: comparten ficha */
	for (i = 0; i < orderCount; ++i) {
		if (same[order[i]] == same[row] && _beaten(ram, order[i])) {
			return true;
		}
	}
	return false;
}

void gsBestiaryShowEnemy(int enemy) {
	gsBestiaryShow(true);
	wanted = same[enemy - GS_FIRST_ENEMY];
	direct = true;
}

/* Los derrotados, por nivel; o los que sueltan un objeto, del mas facil al mas raro. Devuelve cuantos hay. */
static int _list(const struct GsBestiaryView* view, u16* out) {
	int i, j, n = 0;
	for (i = 0; i < orderCount; ++i) {
		int row = order[i];
		int chance = view->item ? _chance(row, view->item) : 1;
		if (same[row] != row || !chance || !(view->beaten[row / 32] >> (row % 32) & 1)) {
			continue;
		}
		for (j = n++; view->item && j > 0 && _chance(out[j - 1], view->item) > chance; --j) {
			out[j] = out[j - 1];
		}
		out[j] = row;
	}
	return n;
}

/* De la lista entera, donde empieza cada nombre. Al buscar quien suelta algo van todos sueltos. */
static int _heads(const struct GsBestiaryView* view, const u16* list, int n, u16* heads) {
	int i, count = 0;
	for (i = 0; i < n; ++i) {
		if (!i || view->item || strcmp(names[list[i]], names[list[i - 1]])) {
			heads[count++] = i;
		}
	}
	return count;
}

bool gsBestiaryDrops(const u8* ram, unsigned item) {
	int i;
	for (i = 0; game && item && i < orderCount; ++i) {
		if (_chance(order[i], item) && _beaten(ram, order[i])) {
			return true;
		}
	}
	return false;
}

void gsBestiaryShowItem(unsigned item) {
	gsBestiaryShow(true);
	page = 0;
	dropped = item;
}

static int _distinct(const u8* ram, bool (*has)(int row)) {
	u32 seen[GS_FOES_MAX / 32] = { 0 };
	int i, n = 0;
	for (i = 0; i < orderCount; ++i) {
		int row = same[order[i]];
		if ((has ? has(order[i]) : _beaten(ram, order[i])) && !(seen[row / 32] >> (row % 32) & 1)) {
			seen[row / 32] |= 1u << (row % 32);
			++n;
		}
	}
	return n;
}

int gsBestiaryCount(const u8* ram) {
	return _distinct(ram, NULL);
}

int gsBestiaryTotal(bool (*has)(int row)) {
	return _distinct(NULL, has);
}

const char* gsBestiaryName(int row) {
	return game && row >= 0 && row < games[game - 1].count ? names[row] : "";
}

void gsBestiaryRead(const u8* ram, struct GsBestiaryView* view) {
	int i;
	memset(view, 0, sizeof(*view));
	view->open = shown;
	if (!shown) {
		return;
	}
	for (i = 0; i < orderCount; ++i) {
		int row = order[i];
		if (_beaten(ram, row)) {
			view->beaten[same[row] / 32] |= 1u << (same[row] % 32);
		}
	}
	if (wanted >= 0) {
		u16 list[GS_FOES_MAX];
		int n = _list(view, list);
		for (i = 0; i < n; ++i) {
			if (list[i] == wanted) {
				picked = i;
			}
		}
		wanted = -1;
		if (picked < 0) {
			/* No deberia: solo se piden los que gsBestiaryHas da por buenos */
			gsBestiaryShow(false);
			view->open = false;
			return;
		}
	}
	view->page = page;
	view->picked = picked;
	view->direct = direct;
	view->item = dropped;
}

void gsBestiaryTouch(const struct GsBestiaryView* view, int x, int y) {
	u16 list[GS_FOES_MAX];
	int n = _list(view, list);
	u16 heads[GS_FOES_MAX];
	int count = _heads(view, list, n, heads);
	int pages = (count + PAGE - 1) / PAGE;
	if (y >= STRIP_Y) {
		int step = x >= NEXT_X ? 1 : -1;
		if (x >= 320 - BACK_W) {
			if (view->picked < 0 || view->direct) {
				gsBestiaryShow(false);
			} else {
				/* A la lista, por la pagina en la que esta */
				int at = 0;
				while (at + 1 < count && heads[at + 1] <= view->picked) {
					++at;
				}
				page = at / PAGE;
				picked = -1;
			}
		} else if (x >= PREVIOUS_X && view->picked >= 0 && n) {
			picked = (view->picked + step + n) % n;
		} else if (x >= PREVIOUS_X && pages) {
			page = (view->page + step + pages) % pages;
		} else if (view->picked < 0 && pages > 1) {
			/* La barra: directo a esa parte de la lista */
			page = x < 10 ? 0 : (x - 10) * pages / (PREVIOUS_X - 66);
			page = page < pages ? page : pages - 1;
		}
		return;
	}
	if (view->picked < 0) {
		int row = (y - HEAD_H - 1) / ROW_H;
		int at = view->page * PAGE + (x >= 160) * ROWS + row;
		if (y >= HEAD_H + 1 && row < ROWS && at < count) {
			picked = heads[at];
		}
	}
}

/* El juego compara 2^17 >> chance con un numero al azar de 16 bits */
static int _oneIn(int chance) {
	return 1 << (chance < 16 ? chance - 1 : 15);
}

void gsBestiaryPicture(int row, int x, int y, int w, int h, bool dark) {
	int i;
	if (!game || !gsUiSkinned() || row < 0 || row >= games[game - 1].count) {
		return;
	}
	if (!gsSkinEnemyDrawn(cart, game, GS_FIRST_ENEMY + row)) {
		/* Algunas formas de los jefes no lo llevan: vale el de otra con su nombre */
		for (i = 0; i < orderCount; ++i) {
			if (!strcmp(names[order[i]], names[row]) && gsSkinEnemyDrawn(cart, game, GS_FIRST_ENEMY + order[i])) {
				row = order[i];
				break;
			}
		}
	}
	gsUiEnemy(cart, cartSize, game, GS_FIRST_ENEMY + row, x, y, w, h, dark);
}

void gsBestiaryDjinni(int element, int x, int y, int w, int h, bool dark) {
	/* El primero de cada elemento: hay uno por combate, todos iguales */
	static const u8 first[2][4] = { { 158, 161, 165, 168 }, { 9, 23, 38, 52 } };
	if (game) {
		gsUiEnemy(cart, cartSize, game, first[game - 1][element], x, y, w, h, dark);
	}
}

static void _drawList(struct GUIFont* font, const struct GsBestiaryView* view, const u16* list, int n, const u16* heads, int count) {
	int i;
	gsUiWindow(0, HEAD_H, 320, STRIP_Y - HEAD_H);
	for (i = 0; i < PAGE && view->page * PAGE + i < count; ++i) {
		int at = view->page * PAGE + i;
		int row = list[heads[at]];
		int last = (at + 1 < count ? heads[at + 1] : n) - 1;
		int forms = last - heads[at] + 1;
		int x = i / ROWS * 160;
		int y = HEAD_H + i % ROWS * ROW_H;
		int h = i % ROWS == ROWS - 1 ? STRIP_Y - y : ROW_H;
		char level[16];
		int chance = view->item ? _chance(row, view->item) : 0;
		if (chance == 1) {
			snprintf(level, sizeof(level), "%s", gsT("Siempre"));
		} else if (chance) {
			snprintf(level, sizeof(level), "1/%i", _oneIn(chance));
		} else {
			int low = _row(row)[OFF_LEVEL];
			int high = _row(list[last])[OFF_LEVEL];
			if (high > low) {
				snprintf(level, sizeof(level), gsT("Nv %i-%i"), low, high);
			} else {
				snprintf(level, sizeof(level), gsT("Nv %i"), low);
			}
		}
		gsUiPanel(x, y, 160, h, BTN_ON);
		gsBestiaryPicture(row, x + 5, y + 3, THUMB_W, h - 6, false);
		gsUiText(font, x + THUMB_W + 10, y + 13, GUI_ALIGN_LEFT, COL_TEXT, "%.*s", gsUiFit(font, names[row], 154 - THUMB_W - 10), names[row]);
		gsUiText(font, x + THUMB_W + 10, y + 25, GUI_ALIGN_LEFT, chance ? COL_GOLD : COL_TEXT, "%s", level);
		if (forms > 1) {
			gsUiText(font, x + 152, y + 25, GUI_ALIGN_RIGHT, COL_GOLD, "x%i", forms);
		}
	}
}

static void _stat(struct GUIFont* font, int place, const char* label, int value) {
	int x = PICTURE_W + 10 + place % 2 * 88;
	int y = STATS_Y + 15 + place / 2 * 13;
	gsUiText(font, x, y, GUI_ALIGN_LEFT, COL_LABEL, "%s", label);
	gsUiText(font, x + 76, y, GUI_ALIGN_RIGHT, COL_TEXT, "%i", value);
}

static void _drawElements(struct GUIFont* font, int row) {
	const u8* resist = _elements(row) + ELEMENT_OFF_RESIST;
	unsigned low = 0xFFFF, high = 0;
	int i;
	for (i = 0; i < 4; ++i) {
		unsigned value = _u16(&resist[i * 4]);
		low = value < low ? value : low;
		high = value > high ? value : high;
	}
	gsUiWindow(0, ELEMENTS_Y, 320, LOOT_Y - ELEMENTS_Y);
	gsUiText(font, 10, ELEMENTS_Y + 17, GUI_ALIGN_LEFT, COL_LABEL, "Resiste");
	for (i = 0; i < 4; ++i) {
		int x = 70 + i * 62;
		unsigned value = _u16(&resist[i * 4]);
		bool weak = value == low && low != high;
		gsUiOrb(i, ORB_FULL, x, ELEMENTS_Y + 8);
		gsUiText(font, x + 14, ELEMENTS_Y + 17, GUI_ALIGN_LEFT, weak ? COL_GOLD : COL_TEXT, "%u", value);
	}
}

static void _drawLoot(struct GUIFont* font, const u8* p) {
	unsigned item = _u16(&p[games[game - 1].item]);
	int chance = _u16(&p[games[game - 1].chance]);
	char text[48];
	gsUiWindow(0, LOOT_Y, 320, MOVES_Y - LOOT_Y);
	gsUiText(font, 10, LOOT_Y + 15, GUI_ALIGN_LEFT, COL_LABEL, "Exp");
	gsUiText(font, 107, LOOT_Y + 15, GUI_ALIGN_RIGHT, COL_TEXT, "%u", _u16(&p[games[game - 1].exp]));
	gsUiText(font, 10, LOOT_Y + 28, GUI_ALIGN_LEFT, COL_LABEL, "Monedas");
	gsUiText(font, 107, LOOT_Y + 28, GUI_ALIGN_RIGHT, COL_TEXT, "%u", _u16(&p[games[game - 1].coins]));
	gsUiGroove(118, LOOT_Y + 6, MOVES_Y - LOOT_Y - 12);
	if (!item || !chance) {
		gsUiText(font, 130, LOOT_Y + 22, GUI_ALIGN_LEFT, COL_OFF, "No suelta nada");
		return;
	}
	if (!gsTextRead(items + ITEM_ID(item), text, sizeof(text))) {
		snprintf(text, sizeof(text), gsT("Objeto %u"), ITEM_ID(item));
	}
	gsUiItem(gsItemsIcon(item), 128, LOOT_Y + 10);
	gsUiText(font, 150, LOOT_Y + 15, GUI_ALIGN_LEFT, COL_TEXT, "%.*s", gsUiFit(font, text, 158), text);
	if (chance <= 1) {
		gsUiText(font, 150, LOOT_Y + 28, GUI_ALIGN_LEFT, COL_GOOD, "Siempre");
	} else {
		snprintf(text, sizeof(text), gsT("1 de cada %i"), _oneIn(chance));
		gsUiText(font, 150, LOOT_Y + 28, GUI_ALIGN_LEFT, COL_LABEL, "%s", text);
	}
}

static void _drawMoves(struct GUIFont* font, const u8* p) {
	char seen[MOVES][32];
	int i, j, n = 0;
	gsUiWindow(0, MOVES_Y, 320, STRIP_Y - MOVES_Y);
	for (i = 0; i < MOVES; ++i) {
		unsigned move = _u16(&p[games[game - 1].moves + i * 2]);
		if (!move || move == MOVE_ATTACK || move == MOVE_DEFEND) {
			continue;
		}
		snprintf(seen[n], sizeof(*seen), "%s", gsSpellsName(move));
		for (j = 0; j < n && strcmp(seen[j], seen[n]); ++j) {
		}
		n += j == n;
	}
	for (i = 0; i < n; ++i) {
		gsUiText(font, 10 + i % 3 * 103, MOVES_Y + 14 + i / 3 * 12, GUI_ALIGN_LEFT, COL_TEXT, "%.*s", gsUiFit(font, seen[i], 98), seen[i]);
	}
	if (!n) {
		gsUiText(font, 10, MOVES_Y + 14, GUI_ALIGN_LEFT, COL_OFF, "Solo ataques normales");
	}
}

static void _drawFoe(struct GUIFont* font, int row) {
	const u8* p = _row(row);
	char level[16];
	snprintf(level, sizeof(level), gsT("Nv %i"), p[OFF_LEVEL]);
	gsUiWindow(0, 0, PICTURE_W, ELEMENTS_Y);
	gsBestiaryPicture(row, 4, 4, GS_ENEMY_W, GS_ENEMY_H, false);
	gsUiWindow(PICTURE_W, 0, 320 - PICTURE_W, TITLE_H);
	gsUiTitle(font, PICTURE_W + 10, 17, GUI_ALIGN_LEFT, COL_TEXT, names[row]);
	gsUiText(font, 310, 17, GUI_ALIGN_RIGHT, COL_GOLD, "%s", level);
	gsUiWindow(PICTURE_W, STATS_Y, 320 - PICTURE_W, ELEMENTS_Y - STATS_Y);
	_stat(font, 0, "PV", _u16(&p[OFF_HP]));
	_stat(font, 2, "Ataque", _u16(&p[OFF_ATTACK]));
	_stat(font, 4, "Agilidad", _u16(&p[OFF_AGILITY]));
	_stat(font, 1, "PP", _u16(&p[OFF_PP]));
	_stat(font, 3, "Defensa", _u16(&p[OFF_DEFENSE]));
	_stat(font, 5, "Suerte", p[OFF_LUCK]);
	_drawElements(font, row);
	_drawLoot(font, p);
	_drawMoves(font, p);
}

void gsBestiaryDraw(struct GUIFont* font, const struct GsBestiaryView* view) {
	u16 list[GS_FOES_MAX];
	int n = _list(view, list);
	u16 heads[GS_FOES_MAX];
	int count = _heads(view, list, n, heads);
	int pages = (count + PAGE - 1) / PAGE;
	bool one = view->picked >= 0 && view->picked < n;
	bool many = one ? n > 1 : pages > 1;
	char text[48];
	int i;
	if (one) {
		_drawFoe(font, list[view->picked]);
		snprintf(text, sizeof(text), gsT("%i de %i"), view->picked + 1, n);
	} else {
		_drawList(font, view, list, n, heads, count);
		gsUiWindow(0, 0, 320, HEAD_H);
		if (view->item) {
			if (!gsTextRead(items + view->item, text, sizeof(text))) {
				snprintf(text, sizeof(text), gsT("Objeto %u"), view->item);
			}
			gsUiItem(gsItemsIcon(view->item), 10, 8);
			gsUiTitle(font, 32, 20, GUI_ALIGN_LEFT, COL_TEXT, text);
			gsUiText(font, 308, 20, GUI_ALIGN_RIGHT, COL_GOLD, "Lo sueltan");
		} else {
			gsUiTitle(font, 12, 20, GUI_ALIGN_LEFT, COL_TEXT, "Bestiario");
			gsUiText(font, 308, 20, GUI_ALIGN_RIGHT, COL_GOLD, n == 1 ? "%i derrotado" : "%i derrotados", n);
		}
		snprintf(text, sizeof(text), "%s", n ? gsT("Toca uno para verlo") : "");
	}
	if (!n) {
		gsUiWindow(0, HEAD_H, 320, STRIP_Y - HEAD_H);
		gsUiText(font, 160, 100, GUI_ALIGN_HCENTER, COL_LABEL, "Aún no has derrotado a nadie");
	}
	gsUiWindow(0, STRIP_Y, PREVIOUS_X, STRIP_H);
	if (one || !many) {
		gsUiText(font, 10, STRIP_Y + 18, GUI_ALIGN_LEFT, COL_TEXT, "%s", text);
	} else {
		int track = PREVIOUS_X - 66;
		int thumb = track / pages > 12 ? track / pages : 12;
		gsRect(10, STRIP_Y + 11, track, 6, 0xFF281800);
		gsRect(10 + (track - thumb) * view->page / (pages - 1), STRIP_Y + 9, thumb, 10, 0xFFFFFAFF);
		gsRect(11 + (track - thumb) * view->page / (pages - 1), STRIP_Y + 10, thumb - 2, 8, 0xFFE7A629);
		gsUiText(font, PREVIOUS_X - 10, STRIP_Y + 18, GUI_ALIGN_RIGHT, COL_LABEL, "%i/%i", view->page + 1, pages);
	}
	for (i = 0; i < 2; ++i) {
		int x = i ? NEXT_X : PREVIOUS_X;
		gsUiPanel(x, STRIP_Y, ARROW_W, STRIP_H, many ? BTN_ON : BTN_OFF);
		gsUiArrow(x + ARROW_W / 2 - 3, STRIP_Y + STRIP_H / 2 - 4, i);
	}
	gsUiButton(font, 320 - BACK_W, STRIP_Y, BACK_W, STRIP_H, BTN_ON, "Volver");
}
