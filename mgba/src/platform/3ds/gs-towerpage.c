/* Pagina de la Torre de Weyard en la pantalla tactil: como va la subida y lo que hace cada pieza que se
 * vende, la recompensa de cada jefe y el diario. Subir, comprar y curarse se hace en el recibidor.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include "gs-towerpage.h"

#include "gs-bestiary.h"
#include "gs-items.h"
#include "gs-lang.h"
#include "gs-shortcuts.h"
#include "gs-text.h"
#include "gs-ui.h"

#include <stdio.h>
#include <string.h>

#define HEAD_H 30
#define STRIP_Y 179
#define STRIP_H 27
#define BACK_W 67
#define ARROW_W 36
#define HELP_W 67
#define DAYS_Y 104 /* pagina del reto: sus enemigos, la semana y el boton */
#define DAYS_H 46
#define FIGHT_Y (DAYS_Y + DAYS_H)
#define TAB_W 100 /* comprar y mejorar */
#define FACES_H 34
#define FORGE_Y (HEAD_H + FACES_H)
#define FORGE_H ((STRIP_Y - FORGE_Y) / GS_TOWER_ROWS)
#define LAP_W 196
#define LAP_Y 135
#define LAP_ROWS 5
#define NEXT_X (320 - BACK_W - ARROW_W)
#define PREVIOUS_X (NEXT_X - ARROW_W)
/* Pagina principal: el piso que toca, el camino del tramo, los saltos y los tres botones */
#define PATH_Y 95
#define PATH_H 33
#define PART_Y (PATH_Y + PATH_H)
#define PART_H 22
#define DOORS_Y (PART_Y + PART_H)
#define DOORS_H (STRIP_Y - DOORS_Y)
#define DOOR_W 80
#define FOES_X 112
#define HARD_X 112
#define HARD_Y 4
#define HARD_W 124
#define HARD_H 20
#define MEDAL_ICON CHOSEN_ICON
#define HELP_ROWS 7
#define HELP_PAGES 2
#define FOES_Y 24
#define ROW_H ((STRIP_Y - HEAD_H) / GS_TOWER_ROWS)
#define ROW_STATS 190 /* ancho de lo que hace; a su derecha, quien lo lleva */
#define FACES 8
#define FACE_W 20
#define FACES_X 226
#define FACES_W (4 * (FACE_W + 1))
#define STEP_W 31
#define STEP_X 5
#define PART_W 44
#define HALF_W 160
#define DIARY_DOORS 4
#define DIARY_H 52
#define ALBUM_H ((STRIP_Y - HEAD_H) / (ALBUM_MAX / 2))
#define CELL_COLUMNS 10
#define CELL_X 5
#define CELL_Y (HEAD_H + 5)
#define CELL_W 31
#define CELL_H 23
#define CARD_Y (CELL_Y + GS_TOWER_CELLS / CELL_COLUMNS * CELL_H + 5)
#define DJINN_EACH 20
#define DJINN_SPELLS 300
#define BOSS_COLUMNS 3
#define BOSS_PAGE (BOSS_COLUMNS * 2)
#define BOSS_W 107
#define BOSS_H ((STRIP_Y - HEAD_H + 1) / 2)
#define DEED_ROWS 5
#define DEED_PAGE (DEED_ROWS * 2)
#define LEAP 10 /* tramos de los botones de saltar */
#define DEED_H ((STRIP_Y - HEAD_H) / DEED_ROWS)
#define CHOICES 3
#define CHOICE_Y (HEAD_H + 21)
#define CHOICE_H ((STRIP_Y - CHOICE_Y) / CHOICES)

/* Iconos del juego, por su numero: de objeto, de Psinergia o el orbe de un elemento */
struct Icon {
	enum { ICON_ITEM, ICON_SPELL, ICON_ORB } kind;
	int id;
};

#define SHARD_ICON 183
#define CHOSEN_ICON 137

static const struct {
	const char* name;
	const char* text;
	struct Icon icon;
} rules[RULE_MAX] = {
	[RULE_NO_DJINN] = { "Sin Djinn", "Los Djinn duermen", { ICON_SPELL, 136 } },
	[RULE_NO_PSYNERGY] = { "Sin Psinergia", "No hay Psinergia", { ICON_SPELL, 135 } },
	[RULE_STEEL] = { "Sin armas", "Las armas no les hacen nada", { ICON_ITEM, 82 } },
	[RULE_FAST] = { "Muy rápidos", "Enemigos muy rápidos", { ICON_SPELL, 172 } },
	[RULE_POISON] = { "Veneno", "Empiezas envenenado", { ICON_SPELL, 86 } },
	[RULE_GOLD] = { "Gran botín", "Enemigos con muchos fragmentos", { ICON_ITEM, SHARD_ICON } },
	[RULE_VENUS] = { "Solo Venus", "Solo temen a Venus", { ICON_ORB, 0 } },
	[RULE_VENUS + 1] = { "Solo Mercurio", "Solo temen a Mercurio", { ICON_ORB, 1 } },
	[RULE_VENUS + 2] = { "Solo Marte", "Solo temen a Marte", { ICON_ORB, 2 } },
	[RULE_JUPITER] = { "Solo Júpiter", "Solo temen a Júpiter", { ICON_ORB, 3 } },
};

static const struct {
	const char* name;
	const char* text;
	int icon; /* de Psinergia */
} blessings[BLESSING_MAX] = {
	[BLESSING_STRENGTH] = { "Ayuda: fuerza", "Tus enemigos tienen menos PV", 91 },
	[BLESSING_SHIELD] = { "Ayuda: escudo", "Tus enemigos pegan menos fuerte", 75 },
	[BLESSING_FORTUNE] = { "Ayuda: fortuna", "Ganas más fragmentos", 118 },
	[BLESSING_WISDOM] = { "Ayuda: sabiduría", "Ganas más experiencia", 164 },
	[BLESSING_REST] = { "Ayuda: descanso", "Te curas más entre pisos", 72 },
	[BLESSING_WIND] = { "Ayuda: viento", "Tus enemigos son más lentos", 58 },
};

/* Que se cuenta para cada logro */
enum Count { COUNT_NONE, COUNT_FLOOR, COUNT_ENEMIES, COUNT_DJINN, COUNT_ITEMS, COUNT_SPECIALS, COUNT_WINS, COUNT_BOSSES, COUNT_DAILIES, COUNT_STREAK, COUNT_MEDALS };

static const struct {
	const char* name;
	struct Icon icon;
	enum Count count;
	int total; /* 0: todos los enemigos */
} deeds[GS_TOWER_DEEDS] = {
	{ "Vence al primer jefe", { ICON_SPELL, 89 }, COUNT_FLOOR, 5 },
	{ "Supera el piso 50", { ICON_SPELL, 141 }, COUNT_FLOOR, 50 },
	{ "Supera el piso 100", { ICON_SPELL, 164 }, COUNT_FLOOR, 100 },
	{ "Supera el piso 200", { ICON_SPELL, 192 }, COUNT_FLOOR, 200 },
	{ "Supera el piso 300", { ICON_ITEM, 178 }, COUNT_FLOOR, 300 },
	{ "Vence a 100 enemigos", { ICON_ITEM, 1 }, COUNT_ENEMIES, 100 },
	{ "Vence a todos", { ICON_ITEM, 20 }, COUNT_ENEMIES, 0 },
	{ "Reúne los 80 Djinn", { ICON_SPELL, 223 }, COUNT_DJINN, 80 },
	{ "Consigue 100 objetos", { ICON_SPELL, 142 }, COUNT_ITEMS, 100 },
	{ "10 pisos especiales", { ICON_SPELL, 135 }, COUNT_SPECIALS, 10 },
	{ "Un jefe en un minuto", { ICON_SPELL, 100 }, COUNT_NONE, 1 },
	{ "Un jefe sin caídos", { ICON_SPELL, 157 }, COUNT_NONE, 1 },
	{ "Supera el piso 500", { ICON_ITEM, 103 }, COUNT_FLOOR, 500 },
	{ "Supera el piso 999", { ICON_ITEM, CHOSEN_ICON }, COUNT_FLOOR, GS_TOWER_LAST },
	{ "Gana 500 combates", { ICON_SPELL, 199 }, COUNT_WINS, 500 },
	{ "50 pisos especiales", { ICON_SPELL, 87 }, COUNT_SPECIALS, 50 },
	{ "Vence a todos los jefes", { ICON_SPELL, 90 }, COUNT_BOSSES, GS_TOWER_BOSSES },
	{ "Todo lo eterno", { ICON_ITEM, 151 }, COUNT_NONE, 1 },
	{ "10 retos diarios", { ICON_SPELL, 89 }, COUNT_DAILIES, 10 },
	{ "7 retos seguidos", { ICON_ITEM, CHOSEN_ICON }, COUNT_STREAK, GS_TOWER_WEEK },
	{ "La primera medalla", { ICON_ITEM, MEDAL_ICON }, COUNT_MEDALS, 1 },
	{ "10 medallas", { ICON_ITEM, MEDAL_ICON }, COUNT_MEDALS, 10 },
	{ "25 medallas", { ICON_ITEM, MEDAL_ICON }, COUNT_MEDALS, 25 },
	{ "Todas las medallas", { ICON_ITEM, MEDAL_ICON }, COUNT_MEDALS, GS_TOWER_BOSSES },
};

static const char* const albums[ALBUM_MAX] = { "Armas", "Armaduras", "Escudos", "Cascos", "Accesorios", "Objetos", "Psinergias", "Djinn" };

static void _spell(unsigned icon, int x, int y) {
	gsUiSpell(icon, x, y, true);
}

/* icon: su esquina, en un hueco de 16 x 16 */
static void _icon(struct Icon icon, int x, int y, bool bright) {
	switch (icon.kind) {
	case ICON_ITEM:
		gsUiItemDim(icon.id, x, y, bright);
		break;
	case ICON_SPELL:
		gsUiSpell(icon.id, x, y, bright);
		break;
	case ICON_ORB:
		gsUiOrb(icon.id, bright ? ORB_FULL : ORB_RING, x + 3, y + 3);
		break;
	}
}

static const char* const notes[] = {
	[TOWER_NOTE_NONE] = "",
	[TOWER_NOTE_BUSY] = "Cierra antes el menú",
	[TOWER_NOTE_NO_ROOM] = "Sin hueco: lo tendrás luego",
	[TOWER_NOTE_FAILED] = "Aquí no se puede",
};

static unsigned names = 0;
static unsigned abouts = 0;
static unsigned spells = 0;
static enum GsTowerAlbum album = ALBUM_WEAPONS;
static int cell = 0;
static int smith = 0;
static bool shown = false;
static enum GsTowerPage which = TOWER_PAGE_MAIN;
static int pick = 0;
static int offered = 0; /* piso de la recompensa que ya se ha enseñado */
static bool sure = false;
static int doubt = 0; /* falta confirmar: DOUBT_PART o DOUBT_HARD */
enum { DOUBT_PART = 1, DOUBT_HARD };
static int page = 0;
static bool told = false; /* el resumen del tramo ya ha salido */
static bool helped = false; /* la explicacion ya ha salido */

void gsTowerPageLoadGame(unsigned itemNames, unsigned itemTexts, unsigned spellTexts) {
	names = itemNames;
	abouts = itemTexts;
	spells = spellTexts;
}

void gsTowerPageShow(bool open) {
	shown = open;
	which = TOWER_PAGE_MAIN;
	pick = 0;
	sure = false;
	doubt = false;
	page = 0;
}

static int _part(const struct GsTowerView* t) {
	return (t->floor - 1) / GS_TOWER_PART;
}

void gsTowerPageRead(struct GsTowerPageView* view) {
	int i;
	memset(view, 0, sizeof(*view));
	gsTowerRead(&view->tower);
	const struct GsTowerOffer* offer = &view->tower.offer;
	if (offer->floor != offered) {
		/* Al ganar a un jefe se abre sola; una vez elegida se cierra */
		offered = offer->floor;
		pick = 0;
		if (offered) {
			shown = true;
			which = TOWER_PAGE_CHOICE;
		} else if (which == TOWER_PAGE_CHOICE) {
			which = TOWER_PAGE_MAIN;
		}
	}
	/* El resumen se abre solo, despues de elegir la recompensa del jefe */
	view->over = gsTowerLap(&view->lap);
	if (view->over && !told) {
		shown = true;
		which = TOWER_PAGE_LAP;
	} else if (!view->over && which == TOWER_PAGE_LAP) {
		which = TOWER_PAGE_MAIN;
	}
	told = view->over;
	if (!helped && shown && gsTowerInside()) {
		helped = true;
		if (!view->tower.best && which == TOWER_PAGE_MAIN) {
			which = TOWER_PAGE_HELP;
		}
	}
	gsTowerDaily(&view->daily);
	view->open = shown && gsTowerInside();
	view->which = which;
	view->sure = sure;
	view->doubt = doubt;
	if (!view->open) {
		return;
	}
	if (which == TOWER_PAGE_GEAR) {
		uint16_t items[GS_TOWER_SHELF];
		int count = gsTowerStock(items);
		view->pages = (count + GS_TOWER_ROWS - 1) / GS_TOWER_ROWS;
		if (page >= view->pages) {
			page = 0;
		}
		for (i = 0; i < GS_TOWER_ROWS && page * GS_TOWER_ROWS + i < count; ++i) {
			view->rows[i].item = items[page * GS_TOWER_ROWS + i];
			gsGearStats(view->rows[i].item, &view->rows[i].stats);
		}
	} else if (which == TOWER_PAGE_FORGE) {
		struct GsTowerForge all[GS_TOWER_FORGES];
		int count = gsTowerForges(smith, all);
		view->smith = smith;
		view->pages = count > GS_TOWER_ROWS ? 2 : 1;
		page %= view->pages;
		for (i = 0; i < GS_TOWER_ROWS && page * GS_TOWER_ROWS + i < count; ++i) {
			view->forges[i] = all[page * GS_TOWER_ROWS + i];
		}
		view->pick = pick;
	} else if (which == TOWER_PAGE_CHOICE) {
		view->pick = pick;
		gsGearStats(offer->item, &view->prize);
	} else if (which == TOWER_PAGE_ALBUM) {
		for (i = 0; i < ALBUM_MAX; ++i) {
			view->total[i] = gsTowerAlbum(i, 0, &view->cells[i], 1, &view->have[i]);
		}
	} else if (which == TOWER_PAGE_SHELF) {
		int total = gsTowerAlbum(album, page * GS_TOWER_CELLS, view->cells, GS_TOWER_CELLS, &view->have[album]);
		view->total[album] = total;
		view->album = album;
		view->pages = (total + GS_TOWER_CELLS - 1) / GS_TOWER_CELLS;
		view->count = total - page * GS_TOWER_CELLS;
		view->count = view->count > GS_TOWER_CELLS ? GS_TOWER_CELLS : view->count;
		if (cell >= view->count) {
			cell = 0;
		}
		view->cell = cell;
		if (album < ALBUM_SPELLS) {
			gsGearStats(view->cells[cell].id, &view->prize);
		}
	} else if (which == TOWER_PAGE_HELP) {
		view->pages = HELP_PAGES;
		page %= HELP_PAGES;
	} else if (which != TOWER_PAGE_MAIN && which != TOWER_PAGE_HELP && which != TOWER_PAGE_LAP && which != TOWER_PAGE_DAILY) {
		gsTowerDiary(&view->diary);
		view->enemies = gsBestiaryCount(NULL);
		for (i = 0; which == TOWER_PAGE_DIARY && i < ALBUM_MAX; ++i) {
			view->total[i] = gsTowerAlbum(i, 0, NULL, 0, &view->have[i]);
		}
		view->pages = which == TOWER_PAGE_DIARY ? 1 : which == TOWER_PAGE_DEEDS ? (GS_TOWER_DEEDS + DEED_PAGE - 1) / DEED_PAGE : (GS_TOWER_BOSSES + BOSS_PAGE - 1) / BOSS_PAGE;
		page %= view->pages;
	}
	view->page = page;
}

static void _go(enum GsTowerPage to) {
	which = to;
	page = 0;
	pick = 0;
}

static void _touchStrip(const struct GsTowerPageView* view, int x) {
	if (x >= 320 - BACK_W) {
		if (view->which == TOWER_PAGE_MAIN) {
			shown = false;
		} else {
			_go(view->which == TOWER_PAGE_HELP && view->tower.best ? TOWER_PAGE_DIARY : view->which == TOWER_PAGE_SHELF ? TOWER_PAGE_ALBUM : view->which == TOWER_PAGE_ALBUM || view->which == TOWER_PAGE_BOSSES || view->which == TOWER_PAGE_DEEDS ? TOWER_PAGE_DIARY : TOWER_PAGE_MAIN);
		}
	} else if (x < HELP_W && view->which == TOWER_PAGE_DIARY) {
		_go(TOWER_PAGE_HELP);
	} else if (x >= PREVIOUS_X && view->pages > 1) {
		page = (view->page + (x >= NEXT_X ? 1 : -1) + view->pages) % view->pages;
		cell = 0;
		pick = 0;
	}
}

static void _touchMain(const struct GsTowerView* t, int x, int y, bool wasSure, int wasDoubt) {
	bool can = t->state == TOWER_LOBBY && !t->busy;
	if (y >= DOORS_Y) {
		if (x < DOOR_W) {
			_go(TOWER_PAGE_GEAR);
		} else if (x < DOOR_W * 2) {
			_go(TOWER_PAGE_DAILY);
		} else if (x < DOOR_W * 3) {
			_go(TOWER_PAGE_DIARY);
		} else if (can && wasSure) {
			gsTowerLeave();
		} else {
			sure = can;
		}
	} else if (y >= PART_Y && (t->offer.floor || told) && x >= PART_W * (t->parts > LEAP ? 2 : 1) && x < 320 - PART_W * (t->parts > LEAP ? 2 : 1)) {
		_go(t->offer.floor ? TOWER_PAGE_CHOICE : TOWER_PAGE_LAP);
	} else if (y >= PART_Y && can) {
		/* De fuera adentro: con muchos tramos, primero los saltos de cien pisos */
		int near = (x < 160 ? x : 319 - x) / PART_W;
		int step = t->parts > LEAP ? near == 0 ? LEAP : near == 1 : near == 0;
		int part = _part(t) + (x < 160 ? -step : step);
		if (step == LEAP) {
			part = part < 0 ? 0 : part >= t->parts ? t->parts - 1 : part;
		}
		if (part == _part(t) || part < 0 || part >= t->parts) {
			return;
		}
		/* A medio tramo se pierden los pisos que se llevan, y con la ayuda de un jefe, la ayuda */
		if (((t->floor - 1) % GS_TOWER_PART || t->blessing) && wasDoubt != DOUBT_PART) {
			doubt = DOUBT_PART;
		} else {
			gsTowerStart(part);
		}
	} else if (y < HARD_Y + HARD_H + 4 && x >= HARD_X && x < HARD_X + HARD_W && t->canHard && can) {
		if ((t->floor - 1) % GS_TOWER_PART && wasDoubt != DOUBT_HARD) {
			doubt = DOUBT_HARD;
		} else {
			gsTowerHard(!t->hard);
		}
	}
}

void gsTowerPageTouch(const struct GsTowerPageView* view, int x, int y) {
	bool wasSure = sure;
	int wasDoubt = doubt;
	int row;
	sure = false;
	doubt = false;
	if (y >= STRIP_Y) {
		_touchStrip(view, x);
		return;
	}
	switch (view->which) {
	case TOWER_PAGE_MAIN:
		_touchMain(&view->tower, x, y, wasSure, wasDoubt);
		break;
	case TOWER_PAGE_FORGE:
		if (y < HEAD_H) {
			if (x < TAB_W) {
				_go(TOWER_PAGE_GEAR);
			}
			break;
		}
		if (y < FORGE_Y) {
			smith = x * FACES / 320;
			_go(TOWER_PAGE_FORGE);
			break;
		}
		row = (y - FORGE_Y) / FORGE_H + 1;
		if (row > GS_TOWER_ROWS || !view->forges[row - 1].price || view->tower.shards < view->forges[row - 1].price) {
			pick = row <= GS_TOWER_ROWS && view->forges[row - 1].price ? row : 0;
		} else if (pick == row) {
			gsTowerForge(view->forges[row - 1].item);
			pick = 0;
		} else {
			pick = row;
		}
		break;
	case TOWER_PAGE_CHOICE:
		row = (y - CHOICE_Y) / CHOICE_H + 1;
		if (y < CHOICE_Y || row > CHOICES) {
			pick = 0;
		} else if (pick == row) {
			gsTowerPick(row);
		} else {
			pick = row;
		}
		break;
	case TOWER_PAGE_DIARY:
		row = (y - HEAD_H) / DIARY_H * 2 + x / HALF_W;
		if (y < HEAD_H) {
			break;
		} else if (row == 0) {
			gsBestiaryShow(true);
		} else if (row == 1) {
			_go(TOWER_PAGE_BOSSES);
		} else if (row == 2) {
			_go(TOWER_PAGE_ALBUM);
		} else if (row == 3) {
			_go(TOWER_PAGE_DEEDS);
		}
		break;
	case TOWER_PAGE_ALBUM:
		row = (y - HEAD_H) / ALBUM_H * 2 + x / HALF_W;
		if (y >= HEAD_H && row < ALBUM_MAX) {
			album = row;
			cell = 0;
			_go(TOWER_PAGE_SHELF);
		}
		break;
	case TOWER_PAGE_SHELF:
		row = (y - CELL_Y) / CELL_H * CELL_COLUMNS + (x - CELL_X) / CELL_W;
		if (y >= CELL_Y && y < CARD_Y && x >= CELL_X && x < CELL_X + CELL_COLUMNS * CELL_W && row < view->count) {
			cell = row;
		}
		break;
	case TOWER_PAGE_BOSSES:
		/* Al tocar a uno ya vencido se abre su ficha */
		row = view->page * BOSS_PAGE + (y - HEAD_H) / BOSS_H * BOSS_COLUMNS + x / BOSS_W;
		if (y >= HEAD_H && row < GS_TOWER_BOSSES && view->diary.times[row] && gsBestiaryHas(NULL, GS_FIRST_ENEMY + gsTowerBossRow(row))) {
			gsBestiaryShowEnemy(GS_FIRST_ENEMY + gsTowerBossRow(row));
		}
		break;
	case TOWER_PAGE_DAILY:
		if (y >= FIGHT_Y) {
			gsTowerDare();
		}
		break;
	case TOWER_PAGE_GEAR:
		if (y < HEAD_H && x >= TAB_W && x < TAB_W * 2) {
			_go(TOWER_PAGE_FORGE);
		}
		break;
	case TOWER_PAGE_DEEDS:
	case TOWER_PAGE_HELP:
	case TOWER_PAGE_LAP:
		break;
	}
}

/* Los fragmentos que se tienen, arriba a la derecha */
static void _drawShards(struct GUIFont* font, const struct GsTowerView* t) {
	char text[16];
	snprintf(text, sizeof(text), "%i", t->shards);
	gsUiText(font, 308, 20, GUI_ALIGN_RIGHT, COL_GOLD, "%s", text);
	gsUiItem(SHARD_ICON, 308 - gsUiWidth(font, text, sizeof(text)) - 19, 7);
}

static void _drawHead(struct GUIFont* font, const struct GsTowerView* t, enum GsCommand icon, const char* title) {
	gsUiWindow(0, 0, 320, HEAD_H);
	gsUiCommand(icon, 6, 3, true);
	gsUiTitle(font, 37, 20, GUI_ALIGN_LEFT, COL_TEXT, title);
	_drawShards(font, t);
}

/* La tira de abajo: el aviso, o si no hay la ayuda de siempre; y las flechas, si hay mas paginas */
static void _drawStrip(struct GUIFont* font, const struct GsTowerPageView* view, u32 color, const char* help) {
	enum GsTowerNote note = view->tower.note;
	int right = view->pages > 1 ? PREVIOUS_X : 320 - BACK_W;
	int i;
	int left = view->which == TOWER_PAGE_DIARY ? HELP_W : 0;
	if (left) {
		gsUiButton(font, 0, STRIP_Y, HELP_W, STRIP_H, BTN_ON, "Ayuda");
	}
	gsUiWindow(left, STRIP_Y, right - left, STRIP_H);
	if (view->pages > 1) {
		gsUiText(font, right - 10, STRIP_Y + 18, GUI_ALIGN_RIGHT, COL_LABEL, "%i/%i", view->page + 1, view->pages);
		gsUiText(font, 10, STRIP_Y + 18, GUI_ALIGN_LEFT, note ? COL_GOLD : color, "%s", gsT(note ? notes[note] : help));
		for (i = 0; i < 2; ++i) {
			int x = i ? NEXT_X : PREVIOUS_X;
			gsUiPanel(x, STRIP_Y, ARROW_W, STRIP_H, BTN_ON);
			gsUiArrow(x + ARROW_W / 2 - 3, STRIP_Y + STRIP_H / 2 - 4, i);
		}
	} else {
		gsUiText(font, (left + right) / 2, STRIP_Y + 18, GUI_ALIGN_HCENTER, note ? COL_GOLD : color, "%s", gsT(note ? notes[note] : help));
	}
	gsUiButton(font, 320 - BACK_W, STRIP_Y, BACK_W, STRIP_H, BTN_ON, "Volver");
}

/* Quien espera en el piso, como se le vera en el combate; un jefe sin vencer, en sombra */
static void _drawFoes(const uint16_t foes[GS_TOWER_FOES], int top, int bottom, bool dark) {
	int count = 0;
	int i;
	while (count < GS_TOWER_FOES && foes[count]) {
		++count;
	}
	for (i = 0; i < count; ++i) {
		int step = (314 - FOES_X) / count;
		/* Si son muchos, se tapan un poco unos a otros */
		int wide = count > 2 ? step * 4 / 3 : step;
		gsBestiaryPicture(foes[i] - 1, FOES_X + i * step + (step - wide) / 2, top, wide, bottom - top - 5 - (count > 1 && i & 1 ? 5 : 0), dark);
	}
}

/* Los diez pisos del tramo, con lo que hay en cada uno y el grupo en el que toca */
static void _drawPath(struct GUIFont* font, const struct GsTowerView* t) {
	int first = _part(t) * GS_TOWER_PART + 1;
	int i;
	gsUiWindow(0, PATH_Y, 320, PATH_H);
	for (i = 0; i < GS_TOWER_PART; ++i) {
		int x = STEP_X + i * STEP_W;
		int floor = first + i;
		int step = floor % GS_TOWER_PART;
		int middle = x + STEP_W / 2;
		bool boss = step % 5 == 0 || floor == GS_TOWER_LAST;
		bool now = floor == t->floor;
		bool done = floor < t->floor;
		if (floor > GS_TOWER_LAST) {
			break;
		}
		if (now) {
			gsRect(x, PATH_Y + 4, STEP_W, PATH_H - 8, 0xFFE7A629);
		}
		gsUiText(font, middle, PATH_Y + 13, GUI_ALIGN_HCENTER, now ? COL_TEXT : done ? COL_OFF : boss ? COL_BAD : COL_TEXT, "%i", floor);
		if (now) {
			gsUiHead(1, middle, PATH_Y + 21, true);
		} else if (boss) {
			gsUiSpell(89, middle - 8, PATH_Y + 14, !done);
		} else if (t->way[i]) {
			_icon(rules[t->way[i]].icon, middle - 8, PATH_Y + 14, !done);
		} else if (step == 2 && floor > t->best) {
			gsUiGem(middle, PATH_Y + 22);
		} else if (step == 4) {
			gsUiSpell(142, middle - 8, PATH_Y + 14, !done);
		} else if (step == 7) {
			gsUiSpell(29, middle - 8, PATH_Y + 14, !done);
		} else {
			gsUiItemDim(1, middle - 8, PATH_Y + 14, !done);
		}
	}
}

/* Para volver a un tramo ya superado, a por mas experiencia y fragmentos */
static void _drawPart(struct GUIFont* font, const struct GsTowerPageView* view) {
	const struct GsTowerView* t = &view->tower;
	bool can = t->state == TOWER_LOBBY && !t->busy;
	bool leaps = t->parts > LEAP;
	int part = _part(t);
	int left = leaps ? PART_W * 2 : PART_W;
	enum GsButton on = view->doubt == DOUBT_PART ? BTN_LIT : BTN_ON;
	enum GsButton down = can && part > 0 ? on : BTN_OFF;
	enum GsButton up = can && part + 1 < t->parts ? on : BTN_OFF;
	gsUiButton(font, left - PART_W, PART_Y, PART_W, PART_H, down, "-10");
	gsUiButton(font, 320 - left, PART_Y, PART_W, PART_H, up, "+10");
	if (leaps) {
		/* Con muchos tramos, tambien de cien en cien pisos */
		gsUiButton(font, 0, PART_Y, PART_W, PART_H, down, "-100");
		gsUiButton(font, 320 - PART_W, PART_Y, PART_W, PART_H, up, "+100");
	}
	if (t->offer.floor) {
		gsUiButton(font, left, PART_Y, 320 - left * 2, PART_H, BTN_LIT, "Elige tu recompensa");
		return;
	}
	if (view->over) {
		gsUiButton(font, left, PART_Y, 320 - left * 2, PART_H, BTN_ON, "Resumen del tramo");
		return;
	}
	gsUiWindow(left, PART_Y, 320 - left * 2, PART_H);
	if (t->best) {
		gsUiText(font, 160, PART_Y + 15, GUI_ALIGN_HCENTER, COL_GOLD, "Tu récord: piso %i", t->best);
	} else {
		gsUiText(font, 160, PART_Y + 15, GUI_ALIGN_HCENTER, COL_LABEL, "Aún no has subido");
	}
}

static void _drawTower(struct GUIFont* font, const struct GsTowerPageView* view) {
	const struct GsTowerView* t = &view->tower;
	const char* help = "Pisa el círculo para subir";
	u32 color = COL_LABEL;
	char text[32];
	int y = 42;
	gsUiWindow(0, 0, 320, PATH_Y);
	_drawFoes(t->foes, FOES_Y, PATH_Y, t->boss && !t->met);
	snprintf(text, sizeof(text), gsT("Piso %i"), t->floor);
	gsUiTitle(font, 12, 20, GUI_ALIGN_LEFT, COL_TEXT, text);
	gsUiText(font, 12, 36, GUI_ALIGN_LEFT, t->boss ? COL_BAD : COL_LABEL, t->boss ? "Jefe de nivel %i" : "Nivel %i", t->level);
	_drawShards(font, t);
	if (t->canHard) {
		gsUiButton(font, HARD_X, HARD_Y, HARD_W, HARD_H, t->state != TOWER_LOBBY || t->busy ? BTN_OFF : t->hard || view->doubt == DOUBT_HARD ? BTN_LIT : BTN_ON, t->hard ? "Modo difícil: sí" : "Modo difícil: no");
		if (t->hard) {
			help = "Pegan más y dan el doble";
			color = COL_GOLD;
		}
	}
	if (t->rule) {
		_icon(rules[t->rule].icon, 10, y, true);
		gsUiText(font, 30, y + 12, GUI_ALIGN_LEFT, COL_BAD, "%s", gsT(rules[t->rule].name));
		help = rules[t->rule].text;
		color = COL_BAD;
		y += 20;
	}
	if (t->blessing) {
		gsUiSpell(blessings[t->blessing].icon, 10, y, true);
		gsUiText(font, 30, y + 12, GUI_ALIGN_LEFT, COL_GOOD, "%s", gsT(blessings[t->blessing].name));
		if (!t->rule) {
			help = blessings[t->blessing].text;
			color = COL_GOOD;
		}
	}
	_drawPath(font, t);
	_drawPart(font, view);
	gsUiIconButton(font, 0, DOORS_Y, DOOR_W, DOORS_H, BTN_ON, CMD_COINS, "Tienda");
	gsUiIconButton(font, DOOR_W, DOORS_Y, DOOR_W, DOORS_H, view->daily.height && !view->daily.won ? BTN_LIT : BTN_ON, CMD_FIGHT, "Reto");
	gsUiIconButton(font, DOOR_W * 2, DOORS_Y, DOOR_W, DOORS_H, BTN_ON, CMD_GUIDE, "Diario");
	gsUiIconButton(font, DOOR_W * 3, DOORS_Y, 320 - DOOR_W * 3, DOORS_H, t->state != TOWER_LOBBY || t->busy ? BTN_OFF : view->sure ? BTN_LIT : BTN_ON, CMD_LEAVE, view->sure ? "¿Seguro?" : "Salir");
	if (view->doubt) {
		help = "Tendrás que repetir este tramo";
		color = COL_BAD;
	}
	_drawStrip(font, view, color, help);
}

/* Lo que da un objeto puesto, en el orden del juego: del 7 al 14, en decimas */
static const char* const effects[] = {
	[1] = "PV +%i", [2] = "PV/turno +%i", [3] = "PP +%i", [4] = "PP/turno +%i", [5] = "Agilidad +%i", [6] = "Suerte +%i",
	[7] = "PV x%i.%i", [9] = "PP x%i.%i", [11] = "Ataque x%i.%i", [12] = "Defensa x%i.%i", [13] = "Agilidad x%i.%i",
	[15] = "Venus +%i", [16] = "Mercurio +%i", [17] = "Marte +%i", [18] = "Júpiter +%i", [23] = "Crítico +%i", [26] = "Acciones +%i",
};

/* Añade algo si cabe en la fila */
static void _add(struct GUIFont* font, char* out, size_t size, const char* more) {
	char all[96];
	snprintf(all, sizeof(all), "%s%s%s", out, out[0] && more[0] ? ", " : "", more);
	if (strlen(all) < size && gsUiWidth(font, all, strlen(all)) <= ROW_STATS) {
		strcpy(out, all);
	}
}

static void _describe(struct GUIFont* font, int item, const struct GsGearStats* s, char* out, size_t size) {
	char text[96];
	int i;
	out[0] = 0;
	if (s->attack) {
		snprintf(text, sizeof(text), gsT("Ataque +%i"), s->attack);
		_add(font, out, size, text);
	}
	if (s->defense) {
		snprintf(text, sizeof(text), gsT("Defensa +%i"), s->defense);
		_add(font, out, size, text);
	}
	if (s->unleash) {
		_add(font, out, size, gsSpellsName(s->unleash));
	}
	for (i = 0; i < 4; ++i) {
		int kind = s->effects[i].kind;
		int amount = s->effects[i].amount;
		if (kind < (int) (sizeof(effects) / sizeof(*effects)) && effects[kind] && amount > 0) {
			if (kind >= 7 && kind <= 14) {
				snprintf(text, sizeof(text), gsT(effects[kind]), amount / 10, amount % 10);
			} else {
				snprintf(text, sizeof(text), gsT(effects[kind]), amount);
			}
			_add(font, out, size, text);
		}
	}
	/* Lo que se gasta lo explica el propio juego */
	if (!out[0] && gsTextRead(abouts + item, text, sizeof(text))) {
		text[gsUiFit(font, text, ROW_STATS + FACES_W)] = 0;
		snprintf(out, size, "%s", text);
	}
}

/* Las caras de quienes lo pueden llevar, a la derecha */
static void _drawUsers(struct GUIFont* font, int who, int y, int h) {
	int users = __builtin_popcount(who & 0xFF);
	int j;
	if (users == FACES) {
		gsUiText(font, 311, y + h / 2 + 4, GUI_ALIGN_RIGHT, COL_LABEL, "Todos");
		return;
	}
	/* Si no caben, unos un poco por encima de otros */
	int step = users > 4 ? (FACES_W - FACE_W) / (users - 1) : FACE_W + 1;
	int x = 311 - FACE_W - (users - 1) * step;
	for (j = 0; j < FACES; ++j) {
		if (who >> j & 1) {
			gsUiFace(font, j, x, y + (h - FACE_W) / 2, FACE_W);
			x += step;
		}
	}
}

/* Las dos partes de la tienda */
static void _drawTabs(struct GUIFont* font, const struct GsTowerView* t, bool forge) {
	gsUiButton(font, 0, 0, TAB_W, HEAD_H, forge ? BTN_ON : BTN_LIT, "Comprar");
	gsUiButton(font, TAB_W, 0, TAB_W, HEAD_H, forge ? BTN_LIT : BTN_ON, "Mejorar");
	gsUiWindow(TAB_W * 2, 0, 320 - TAB_W * 2, HEAD_H);
	_drawShards(font, t);
}

/* El nombre de un objeto, con sus mejoras detras */
static void _nameOf(int item, char* out, size_t size) {
	int forged = gsGearForged(item);
	if (!gsTextRead(names + item, out, size)) {
		out[0] = 0;
	}
	size_t used = strlen(out);
	if (forged) {
		snprintf(&out[used], size - used, " +%i", forged);
	}
}

/* De quien, que lleva puesto y cuanto cuesta y suma cada mejora */
static void _drawForge(struct GUIFont* font, const struct GsTowerPageView* view) {
	const struct GsTowerView* t = &view->tower;
	const struct GsTowerForge* picked = view->pick ? &view->forges[view->pick - 1] : NULL;
	char name[64];
	int i;
	_drawTabs(font, t, true);
	for (i = 0; i < FACES; ++i) {
		int x = i * 320 / FACES;
		gsUiPanel(x, HEAD_H, 320 / FACES, FACES_H, i == view->smith ? BTN_LIT : BTN_ON);
		gsUiFace(font, i, x + (320 / FACES - 26) / 2, HEAD_H + (FACES_H - 26) / 2, 26);
	}
	for (i = 0; i < GS_TOWER_ROWS; ++i) {
		const struct GsTowerForge* f = &view->forges[i];
		int y = FORGE_Y + i * FORGE_H;
		int h = i == GS_TOWER_ROWS - 1 ? STRIP_Y - y : FORGE_H;
		if (!f->item) {
			gsUiWindow(0, y, 320, STRIP_Y - y);
			if (!i) {
				gsUiText(font, 160, y + 60, GUI_ALIGN_HCENTER, COL_LABEL, "No lleva nada que se pueda mejorar");
			}
			break;
		}
		gsUiPanel(0, y, 320, h, f->price ? view->pick == i + 1 ? BTN_LIT : BTN_ON : BTN_OFF);
		gsUiItem(gsItemsIcon(f->item), 8, y + (h - GS_ICON_SIDE) / 2);
		_nameOf(f->item, name, sizeof(name));
		gsUiText(font, 30, y + h / 2 + 4, GUI_ALIGN_LEFT, f->level ? COL_GOLD : COL_TEXT, "%.*s", gsUiFit(font, name, 138), name);
		if (f->price) {
			gsUiText(font, 176, y + h / 2 + 4, GUI_ALIGN_LEFT, COL_GOOD, f->attack ? "Ataque +%i" : "Defensa +%i", f->more);
			gsUiItem(SHARD_ICON, 248, y + (h - GS_ICON_SIDE) / 2);
			gsUiText(font, 311, y + h / 2 + 4, GUI_ALIGN_RIGHT, t->shards >= f->price ? COL_GOLD : COL_BAD, "%i", f->price);
		} else {
			gsUiText(font, 311, y + h / 2 + 4, GUI_ALIGN_RIGHT, COL_GOLD, "Al máximo");
		}
	}
	_drawStrip(font, view, picked ? COL_GOLD : COL_LABEL, !picked ? "Las piezas iguales mejoran a la vez" : t->shards < picked->price ? "Te faltan fragmentos" : "Toca otra vez para mejorarlo");
}

/* Lo que vende el tendero, que alli solo dice el nombre */
static void _drawGear(struct GUIFont* font, const struct GsTowerPageView* view) {
	const struct GsTowerView* t = &view->tower;
	char text[96];
	int i;
	_drawTabs(font, t, false);
	for (i = 0; i < GS_TOWER_ROWS; ++i) {
		const struct GsGearStats* s = &view->rows[i].stats;
		int item = view->rows[i].item;
		int y = HEAD_H + i * ROW_H;
		int h = i == GS_TOWER_ROWS - 1 ? STRIP_Y - y : ROW_H;
		gsUiWindow(0, y, 320, h);
		if (!item) {
			continue;
		}
		gsUiItem(gsItemsIcon(item), 8, y + (h - GS_ICON_SIDE) / 2);
		_nameOf(item, text, sizeof(text));
		gsUiText(font, 30, y + 13, GUI_ALIGN_LEFT, COL_TEXT, "%s", text);
		gsUiText(font, s->kind && s->kind != 6 ? FACES_X - 6 : 311, y + 13, GUI_ALIGN_RIGHT, t->shards >= s->price ? COL_GOLD : COL_BAD, "%i", s->price);
		_describe(font, item, s, text, sizeof(text));
		gsUiText(font, 30, y + 25, GUI_ALIGN_LEFT, COL_LABEL, "%s", text);
		if (s->kind == 0 || s->kind == 6) {
			continue;
		}
		_drawUsers(font, s->users, y, h);
	}
	_drawStrip(font, view, COL_LABEL, "Habla con el tendero");
}

/* Objeto, fragmentos o ayuda: se toca una vez para verlo elegido y otra para quedarselo */
static void _drawChoice(struct GUIFont* font, const struct GsTowerPageView* view) {
	const struct GsTowerOffer* offer = &view->tower.offer;
	char name[64];
	char text[96];
	int i;
	_drawHead(font, &view->tower, CMD_ITEM, "Tu recompensa");
	gsUiWindow(0, HEAD_H, 320, CHOICE_Y - HEAD_H);
	gsUiText(font, 160, HEAD_H + 14, GUI_ALIGN_HCENTER, COL_GOLD, view->tower.picked ? "Cierra el menú o el diálogo" : view->pick ? "Toca otra vez para quedártelo" : offer->medal ? "¡Medalla nueva! Elige una de las tres" : "Elige una de las tres");
	for (i = 0; i < CHOICES; ++i) {
		int y = CHOICE_Y + i * CHOICE_H;
		int h = i == CHOICES - 1 ? STRIP_Y - y : CHOICE_H;
		gsUiPanel(0, y, 320, h, view->pick == i + 1 ? BTN_LIT : BTN_ON);
		if (i == PICK_ITEM - 1) {
			gsUiItemBig(gsItemsIcon(offer->item), 12, y + (h - GS_ICON_SIDE * 2) / 2);
			if (!gsTextRead(names + offer->item, name, sizeof(name))) {
				name[0] = 0;
			}
			_describe(font, offer->item, &view->prize, text, sizeof(text));
		} else if (i == PICK_SHARDS - 1) {
			gsUiItemBig(SHARD_ICON, 12, y + (h - GS_ICON_SIDE * 2) / 2);
			snprintf(name, sizeof(name), gsT("%i fragmentos"), offer->shards);
			snprintf(text, sizeof(text), "%s", gsT("Para gastarlos en la tienda"));
		} else {
			gsUiSpellBig(blessings[offer->blessing].icon, 12, y + (h - GS_ICON_SIDE * 2) / 2);
			snprintf(name, sizeof(name), "%s", gsT(blessings[offer->blessing].name));
			snprintf(text, sizeof(text), "%s", gsT(blessings[offer->blessing].text));
		}
		gsUiTitle(font, 56, y + h / 2 - 1, GUI_ALIGN_LEFT, COL_TEXT, name);
		gsUiText(font, 56, y + h / 2 + 13, GUI_ALIGN_LEFT, COL_TEXT, "%s", text);
	}
	_drawStrip(font, view, COL_LABEL, "La ayuda dura hasta que se guarde");
}

static void _drawDiary(struct GUIFont* font, const struct GsTowerPageView* view) {
	const struct GsTowerDiary* d = &view->diary;
	int bosses = 0;
	int i;
	for (i = 0; i < GS_TOWER_BOSSES; ++i) {
		bosses += d->times[i] != 0;
	}
	int things = 0, all = 0;
	for (i = 0; i < ALBUM_MAX; ++i) {
		things += view->have[i];
		all += view->total[i];
	}
	const struct {
		const char* title;
		enum GsCommand icon;
		int have, total;
	} doors[DIARY_DOORS] = {
		{ "Bestiario", CMD_MONSTER, view->enemies, gsBestiaryTotal(gsTowerHas) },
		{ "Jefes", CMD_SUMMON, bosses, GS_TOWER_BOSSES },
		{ "Colección", CMD_ITEM, things, all },
		{ "Logros", CMD_CONTINUE, __builtin_popcount(d->deeds), GS_TOWER_DEEDS },
	};
	_drawHead(font, &view->tower, CMD_GUIDE, "Diario de la torre");
	for (i = 0; i < DIARY_DOORS; ++i) {
		int x = i % 2 * HALF_W;
		int y = HEAD_H + i / 2 * DIARY_H;
		gsUiPanel(x, y, HALF_W, DIARY_H, BTN_ON);
		gsUiCommand(doors[i].icon, x + 10, y + (DIARY_H - GS_COMMAND_SIDE) / 2, true);
		gsUiTitle(font, x + 43, y + DIARY_H / 2 - 2, GUI_ALIGN_LEFT, COL_TEXT, doors[i].title);
		gsUiText(font, x + 43, y + DIARY_H / 2 + 13, GUI_ALIGN_LEFT, doors[i].have >= doors[i].total ? COL_GOOD : COL_GOLD, "%i/%i", doors[i].have, doors[i].total);
		gsUiArrow(x + HALF_W - 17, y + DIARY_H / 2 - 4, true);
	}
	int y = HEAD_H + DIARY_DOORS / 2 * DIARY_H;
	gsUiWindow(0, y, 320, STRIP_Y - y);
	gsUiText(font, 12, y + 19, GUI_ALIGN_LEFT, COL_TEXT, "Combates ganados: %i", d->wins);
	gsUiText(font, 170, y + 19, GUI_ALIGN_LEFT, COL_TEXT, "Derrotas: %i", d->losses);
	gsUiText(font, 12, y + 35, GUI_ALIGN_LEFT, COL_TEXT, "Retos superados: %i", d->dailies);
	gsUiText(font, 170, y + 35, GUI_ALIGN_LEFT, COL_TEXT, "Pisos especiales: %i", d->specials);
	_drawStrip(font, view, COL_LABEL, "Solo cuenta lo de la torre");
}

/* Los jefes, cada uno con su dibujo: hasta vencerlo solo se ve la sombra */
static void _drawBosses(struct GUIFont* font, const struct GsTowerPageView* view) {
	int i;
	_drawHead(font, &view->tower, CMD_SUMMON, "Jefes");
	gsUiWindow(0, HEAD_H, 320, STRIP_Y - HEAD_H);
	for (i = 0; i < BOSS_PAGE && view->page * BOSS_PAGE + i < GS_TOWER_BOSSES; ++i) {
		int boss = view->page * BOSS_PAGE + i;
		int time = view->diary.times[boss];
		int column = i % BOSS_COLUMNS;
		int x = column * BOSS_W;
		int y = HEAD_H + i / BOSS_COLUMNS * BOSS_H;
		int w = column == BOSS_COLUMNS - 1 ? 320 - x : BOSS_W;
		int h = i / BOSS_COLUMNS ? STRIP_Y - y : BOSS_H;
		const char* name = time ? gsBestiaryName(gsTowerBossRow(boss)) : "???";
		if (time) {
			gsUiPanel(x, y, w, h, BTN_ON);
		} else {
			gsUiWindow(x, y, w, h);
		}
		gsBestiaryPicture(gsTowerBossRow(boss), x + 5, y + 5, w - 10, h - 23, !time);
		gsUiText(font, x + 8, y + 15, GUI_ALIGN_LEFT, time ? COL_GOLD : COL_LABEL, "%i", boss * 5 + 5);
		if (time) {
			gsUiText(font, x + w - 8, y + 15, GUI_ALIGN_RIGHT, COL_TEXT, "%i:%02i", time / 60, time % 60);
			/* La medalla, en sombra hasta ganarla en el modo dificil */
			(view->diary.medal >> boss & 1 ? gsUiItem : gsUiItemShadow)(MEDAL_ICON, x + w - 22, y + 19);
		}
		gsUiText(font, x + w / 2, y + h - 7, GUI_ALIGN_HCENTER, time ? COL_TEXT : COL_LABEL, "%.*s", gsUiFit(font, name, w - 10), name);
	}
	char text[32];
	snprintf(text, sizeof(text), gsT("Medallas: %i/%i"), view->diary.medals, GS_TOWER_BOSSES);
	_drawStrip(font, view, view->diary.medals ? COL_GOLD : COL_LABEL, text);
}

/* Con su dibujo si se tiene; si no, solo la sombra */
static void _drawPiece(enum GsTowerAlbum album, const struct GsTowerPiece* piece, int x, int y) {
	if (album == ALBUM_DJINN) {
		gsBestiaryDjinni(piece->id / DJINN_EACH, x - 2, y - 2, 20, 20, !piece->have);
	} else if (album == ALBUM_SPELLS) {
		(piece->have ? _spell : gsUiSpellShadow)(gsSpellsIcon(piece->id), x, y);
	} else {
		(piece->have ? gsUiItem : gsUiItemShadow)(gsItemsIcon(piece->id), x, y);
	}
}

static void _drawAlbum(struct GUIFont* font, const struct GsTowerPageView* view) {
	int i;
	_drawHead(font, &view->tower, CMD_ITEM, "Colección");
	for (i = 0; i < ALBUM_MAX; ++i) {
		int x = i % 2 * HALF_W;
		int y = HEAD_H + i / 2 * ALBUM_H;
		int h = i / 2 == ALBUM_MAX / 2 - 1 ? STRIP_Y - y : ALBUM_H;
		int total = view->total[i] ? view->total[i] : 1;
		int have = view->have[i];
		struct GsTowerPiece first = view->cells[i];
		first.have = true;
		gsUiPanel(x, y, HALF_W, h, BTN_ON);
		_drawPiece(i, &first, x + 10, y + (h - GS_ICON_SIDE) / 2);
		gsUiText(font, x + 34, y + 16, GUI_ALIGN_LEFT, COL_TEXT, "%s", gsT(albums[i]));
		gsUiText(font, x + HALF_W - 10, y + 16, GUI_ALIGN_RIGHT, have >= total ? COL_GOOD : COL_GOLD, "%i/%i", have, total);
		gsRect(x + 34, y + 23, 116, 4, 0xFF281800);
		gsRect(x + 35, y + 24, 114 * have / total, 2, have >= total ? 0xFF00C3F7 : 0xFFFFAA5A);
	}
	_drawStrip(font, view, COL_LABEL, "Todo lo que da la torre");
}

static void _where(const struct GsTowerPiece* piece, char* out, size_t size) {
	switch (piece->source) {
	case SOURCE_SHOP:
		if (piece->last) {
			snprintf(out, size, gsT("En la tienda, del piso %i al %i"), piece->first, piece->last);
		} else {
			snprintf(out, size, gsT("En la tienda, desde el piso %i"), piece->first);
		}
		break;
	case SOURCE_BOSS:
		snprintf(out, size, gsT("Lo guarda el jefe del piso %i"), piece->first);
		break;
	case SOURCE_FLOOR:
		snprintf(out, size, gsT("Se une al superar el piso %i"), piece->first);
		break;
	case SOURCE_LEVEL:
		snprintf(out, size, gsT("Se aprende en el nivel %i"), piece->first);
		break;
	default:
		snprintf(out, size, "%s", gsT("En cofres, retos y jefes repetidos"));
		break;
	}
}

/* Los huecos de una clase y, debajo, el que se ha tocado: que es y donde se consigue */
static void _drawShelf(struct GUIFont* font, const struct GsTowerPageView* view) {
	const struct GsTowerPiece* piece = &view->cells[view->cell];
	char title[48], name[64], text[96];
	int i;
	snprintf(title, sizeof(title), "%s  %i/%i", gsT(albums[view->album]), view->have[view->album], view->total[view->album]);
	_drawHead(font, &view->tower, CMD_ITEM, title);
	gsUiWindow(0, HEAD_H, 320, CARD_Y - HEAD_H);
	for (i = 0; i < view->count; ++i) {
		int x = CELL_X + i % CELL_COLUMNS * CELL_W;
		int y = CELL_Y + i / CELL_COLUMNS * CELL_H;
		if (i == view->cell) {
			gsRect(x, y, CELL_W, CELL_H, 0xFFE7A629);
		}
		_drawPiece(view->album, &view->cells[i], x + (CELL_W - GS_ICON_SIDE) / 2, y + (CELL_H - GS_ICON_SIDE) / 2);
	}
	gsUiWindow(0, CARD_Y, 320, STRIP_Y - CARD_Y);
	name[0] = 0;
	text[0] = 0;
	if (piece->have && view->album < ALBUM_SPELLS) {
		_nameOf(piece->id, name, sizeof(name));
		_describe(font, piece->id, &view->prize, text, sizeof(text));
	} else if (piece->have) {
		int spell = view->album == ALBUM_DJINN ? DJINN_SPELLS + piece->id : piece->id;
		snprintf(name, sizeof(name), "%s", gsSpellsName(spell));
		if (gsTextRead(spells + spell, text, sizeof(text))) {
			text[gsUiFit(font, text, 270)] = 0;
		}
	}
	gsUiText(font, 12, CARD_Y + 15, GUI_ALIGN_LEFT, piece->have ? COL_GOLD : COL_LABEL, "%s", piece->have ? name : "???");
	gsUiText(font, 12, CARD_Y + 27, GUI_ALIGN_LEFT, COL_TEXT, "%s", piece->have ? text : gsT("Aún no lo has conseguido"));
	_where(piece, text, sizeof(text));
	gsUiText(font, 12, CARD_Y + 39, GUI_ALIGN_LEFT, COL_LABEL, "%s", text);
	if (view->album == ALBUM_SPELLS) {
		_drawUsers(font, 1 << piece->who, CARD_Y, STRIP_Y - CARD_Y);
	} else if (view->album < ALBUM_THINGS) {
		_drawUsers(font, view->prize.users, CARD_Y, STRIP_Y - CARD_Y);
	}
	_drawStrip(font, view, COL_LABEL, "Toca uno para verlo");
}

static int _count(const struct GsTowerPageView* view, enum Count count) {
	const struct GsTowerDiary* d = &view->diary;
	int i, bosses = 0;
	switch (count) {
	case COUNT_FLOOR:
		return view->tower.best;
	case COUNT_ENEMIES:
		return view->enemies;
	case COUNT_DJINN:
		return d->djinn;
	case COUNT_ITEMS:
		return d->items;
	case COUNT_SPECIALS:
		return d->specials;
	case COUNT_WINS:
		return d->wins;
	case COUNT_DAILIES:
		return d->dailies;
	case COUNT_STREAK:
		return d->streak;
	case COUNT_MEDALS:
		return d->medals;
	case COUNT_BOSSES:
		for (i = 0; i < GS_TOWER_BOSSES; ++i) {
			bosses += d->times[i] != 0;
		}
		return bosses;
	case COUNT_NONE:
		break;
	}
	return 0;
}

/* Cada logro con su icono y lo que falta para el */
static void _drawDeeds(struct GUIFont* font, const struct GsTowerPageView* view) {
	int i;
	_drawHead(font, &view->tower, CMD_CONTINUE, "Logros");
	gsUiWindow(0, HEAD_H, HALF_W, STRIP_Y - HEAD_H);
	gsUiWindow(HALF_W, HEAD_H, 320 - HALF_W, STRIP_Y - HEAD_H);
	for (i = 0; i < DEED_PAGE && view->page * DEED_PAGE + i < GS_TOWER_DEEDS; ++i) {
		int deed = view->page * DEED_PAGE + i;
		bool done = view->diary.deeds >> deed & 1;
		int x = i / DEED_ROWS * HALF_W;
		int y = HEAD_H + 2 + i % DEED_ROWS * DEED_H;
		int total = deeds[deed].total ? deeds[deed].total : gsBestiaryTotal(gsTowerHas);
		int have = done ? total : _count(view, deeds[deed].count);
		int fill = have >= total ? 121 : 121 * have / total;
		_icon(deeds[deed].icon, x + 8, y + 6, done);
		gsUiText(font, x + 29, y + 15, GUI_ALIGN_LEFT, done ? COL_GOLD : COL_TEXT, "%s", gsT(deeds[deed].name));
		gsRect(x + 29, y + 20, 123, 4, 0xFF281800);
		gsRect(x + 30, y + 21, fill, 2, done ? 0xFF00C3F7 : 0xFFFFAA5A);
	}
	i = __builtin_popcount(view->diary.deeds);
	_drawStrip(font, view, COL_LABEL, i == GS_TOWER_DEEDS ? "¡Los tienes todos!" : "La barra es lo que llevas");
}

static void _drawLap(struct GUIFont* font, const struct GsTowerPageView* view) {
	const struct GsTowerLap* lap = &view->lap;
	bool record = !lap->bestSeconds || lap->seconds < lap->bestSeconds;
	char time[16], levels[16], text[48];
	int i;
	snprintf(time, sizeof(time), "%i:%02i", lap->seconds / 60, lap->seconds % 60);
	snprintf(levels, sizeof(levels), "%i", lap->levels[1]);
	const struct {
		struct Icon icon;
		const char* name;
		const char* value; /* NULL: la cantidad */
		unsigned amount;
		bool good;
	} rows[LAP_ROWS] = {
		{ { ICON_SPELL, 100 }, record ? "Tiempo: ¡récord!" : "Tiempo", time, 0, record },
		{ { ICON_ITEM, 1 }, "Enemigos vencidos", NULL, lap->foes, false },
		{ { ICON_ITEM, SHARD_ICON }, "Fragmentos", NULL, lap->shards, false },
		{ { ICON_SPELL, 164 }, "Experiencia", NULL, lap->experience, false },
		{ { ICON_ITEM, CHOSEN_ICON }, lap->levels[1] > lap->levels[0] ? "Nivel: ¡ha subido!" : "Nivel", levels, 0, lap->levels[1] > lap->levels[0] },
	};
	snprintf(text, sizeof(text), gsT("Pisos %i a %i"), lap->first, lap->last);
	_drawHead(font, &view->tower, CMD_CONTINUE, text);
	gsUiWindow(0, HEAD_H, LAP_W, LAP_Y - HEAD_H);
	for (i = 0; i < LAP_ROWS; ++i) {
		int y = HEAD_H + 6 + i * 19;
		_icon(rows[i].icon, 9, y, true);
		gsUiText(font, 31, y + 12, GUI_ALIGN_LEFT, rows[i].good ? COL_GOLD : COL_LABEL, "%s", gsT(rows[i].name));
		if (rows[i].value) {
			gsUiText(font, LAP_W - 10, y + 12, GUI_ALIGN_RIGHT, rows[i].good ? COL_GOLD : COL_TEXT, "%s", rows[i].value);
		} else {
			gsUiText(font, LAP_W - 10, y + 12, GUI_ALIGN_RIGHT, COL_TEXT, "%u", rows[i].amount);
		}
	}
	/* El ultimo jefe, ya vencido */
	const char* name = gsBestiaryName(lap->boss);
	gsUiWindow(LAP_W, HEAD_H, 320 - LAP_W, LAP_Y - HEAD_H);
	gsBestiaryPicture(lap->boss, LAP_W + 5, HEAD_H + 6, 310 - LAP_W, 66, false);
	gsUiText(font, (LAP_W + 320) / 2, LAP_Y - 10, GUI_ALIGN_HCENTER, COL_GOLD, "%.*s", gsUiFit(font, name, 308 - LAP_W), name);
	/* Todo lo conseguido, tambien la recompensa que se haya elegido */
	gsUiWindow(0, LAP_Y, 320, STRIP_Y - LAP_Y);
	gsUiText(font, 10, LAP_Y + 15, GUI_ALIGN_LEFT, COL_LABEL, lap->prizes ? "Has conseguido" : "Nada nuevo esta vez");
	for (i = 0; i < lap->prizes; ++i) {
		int x = 10 + i * 19;
		int y = LAP_Y + 22;
		int id = lap->prize[i].id;
		switch (lap->prize[i].kind) {
		case PRIZE_ITEM:
			gsUiItem(gsItemsIcon(id), x, y);
			break;
		case PRIZE_DJINNI:
			gsBestiaryDjinni(id, x - 1, y - 2, 18, 18, false);
			break;
		case PRIZE_SPELL:
			gsUiSpell(gsSpellsIcon(id), x, y, true);
			break;
		}
	}
	if (record) {
		_drawStrip(font, view, COL_LABEL, "Tu avance está guardado");
	} else {
		snprintf(text, sizeof(text), gsT("Tu mejor tiempo: %i:%02i"), lap->bestSeconds / 60, lap->bestSeconds % 60);
		_drawStrip(font, view, COL_LABEL, text);
	}
}

/* El combate de hoy, lo que da y los dias seguidos que se llevan */
static void _drawDaily(struct GUIFont* font, const struct GsTowerPageView* view) {
	const struct GsTowerDaily* d = &view->daily;
	const struct GsTowerView* t = &view->tower;
	bool can = t->state == TOWER_LOBBY && !t->busy;
	char text[48];
	int i;
	_drawHead(font, t, CMD_FIGHT, "Reto diario");
	if (!d->height) {
		gsUiWindow(0, HEAD_H, 320, STRIP_Y - HEAD_H);
		gsUiText(font, 160, 92, GUI_ALIGN_HCENTER, COL_TEXT, "Cada día, un combate distinto con premio");
		gsUiText(font, 160, 116, GUI_ALIGN_HCENTER, COL_GOLD, "Supera el piso %i para abrirlo", GS_TOWER_DAILY);
		_drawStrip(font, view, COL_LABEL, "Pisa el círculo para subir");
		return;
	}
	gsUiWindow(0, HEAD_H, 320, DAYS_Y - HEAD_H);
	_drawFoes(d->foes, HEAD_H + 5, DAYS_Y, false);
	gsUiText(font, 12, HEAD_H + 17, GUI_ALIGN_LEFT, d->boss ? COL_BAD : COL_LABEL, d->boss ? "Jefe de nivel %i" : "Nivel %i", d->level);
	_icon(rules[d->rule].icon, 10, HEAD_H + 25, true);
	gsUiText(font, 30, HEAD_H + 37, GUI_ALIGN_LEFT, COL_BAD, "%s", gsT(rules[d->rule].name));
	gsUiItem(SHARD_ICON, 10, HEAD_H + 47);
	gsUiText(font, 30, HEAD_H + 59, GUI_ALIGN_LEFT, COL_GOLD, "%i", d->shards);
	/* La semana: al completarla, el objeto */
	int done = d->streak % GS_TOWER_WEEK;
	if (!done && d->won) {
		done = GS_TOWER_WEEK;
	}
	gsUiWindow(0, DAYS_Y, 320, DAYS_H);
	gsUiText(font, 12, DAYS_Y + 20, GUI_ALIGN_LEFT, COL_LABEL, "Días seguidos");
	gsUiText(font, 12, DAYS_Y + 35, GUI_ALIGN_LEFT, d->streak ? COL_GOLD : COL_TEXT, "%i", d->streak);
	for (i = 0; i < GS_TOWER_WEEK; ++i) {
		int x = 104 + i * 29;
		bool last = i == GS_TOWER_WEEK - 1;
		if (i == done && !d->won) {
			gsRect(x, DAYS_Y + 5, 28, DAYS_H - 10, 0xFFE7A629);
		}
		gsUiItemDim(last ? gsItemsIcon(d->item) : SHARD_ICON, x + 6, DAYS_Y + 9, i <= done);
		gsUiText(font, x + 14, DAYS_Y + 37, GUI_ALIGN_HCENTER, i < done ? COL_GOOD : i == done && !d->won ? COL_TEXT : COL_OFF, "%i", i + 1);
	}
	if (d->won) {
		gsUiWindow(0, FIGHT_Y, 320, STRIP_Y - FIGHT_Y);
		gsUiText(font, 160, FIGHT_Y + 18, GUI_ALIGN_HCENTER, COL_GOOD, d->hours > 1 ? "¡Superado! El siguiente, en %i horas" : "¡Superado! El siguiente, en una hora", d->hours);
	} else {
		gsUiButton(font, 0, FIGHT_Y, 320, STRIP_Y - FIGHT_Y, can ? BTN_LIT : BTN_OFF, "Luchar");
	}
	if (d->won || !can) {
		_drawStrip(font, view, COL_LABEL, d->won ? "Vuelve cada día para no cortar la racha" : "Cierra antes el menú");
	} else {
		snprintf(text, sizeof(text), "%s", gsT(rules[d->rule].text));
		_drawStrip(font, view, COL_BAD, text);
	}
}

/* Lo que hay que saber para empezar, con los mismos iconos que luego salen en el camino */
static void _drawHelp(struct GUIFont* font, const struct GsTowerPageView* view) {
	static const struct {
		struct Icon icon;
		const char* text;
	} rows[] = {
		{ { ICON_ITEM, 1 }, "Pisa el círculo y lucha: cada combate es un piso" },
		{ { ICON_ITEM, SHARD_ICON }, "Ganas fragmentos para gastar en la tienda" },
		{ { ICON_SPELL, 89 }, "Cada cinco pisos hay un jefe, con recompensa" },
		{ { ICON_SPELL, 72 }, "Entre pisos te curas poco: visita al sanador" },
		{ { ICON_SPELL, 142 }, "En el camino hay mercader, cofre y fuente" },
		{ { ICON_SPELL, 135 }, "Algunos pisos tienen una regla especial" },
		{ { ICON_ITEM, CHOSEN_ICON }, "Se guarda cada diez pisos; si caes, sigues ahí" },
		/* Segunda pagina */
		{ { ICON_ITEM, 191 }, "Tras un jefe eliges una de tres recompensas" },
		{ { ICON_SPELL, 91 }, "En la tienda también mejoras tu equipo" },
		{ { ICON_SPELL, 199 }, "Hay un reto cada día: supera siete seguidos" },
		{ { ICON_ITEM, MEDAL_ICON }, "Modo difícil: más fragmentos y medallas" },
		{ { ICON_SPELL, 90 }, "El reto y el modo difícil, desde el piso 10" },
		{ { ICON_SPELL, 142 }, "La colección dice dónde sale cada cosa" },
		{ { ICON_ITEM, 1 }, "Repite un tramo si te falta nivel o dinero" },
	};
	int i;
	_drawHead(font, &view->tower, CMD_GUIDE, "Cómo funciona la torre");
	gsUiWindow(0, HEAD_H, 320, STRIP_Y - HEAD_H);
	for (i = 0; i < HELP_ROWS; ++i) {
		int y = HEAD_H + 6 + i * 20;
		int row = view->page * HELP_ROWS + i;
		_icon(rows[row].icon, 10, y, true);
		gsUiText(font, 34, y + 12, GUI_ALIGN_LEFT, COL_TEXT, "%s", gsT(rows[row].text));
	}
	_drawStrip(font, view, COL_LABEL, "Está siempre en el diario");
}

void gsTowerPageDraw(struct GUIFont* font, const struct GsTowerPageView* view) {
	switch (view->which) {
	case TOWER_PAGE_MAIN:
		_drawTower(font, view);
		break;
	case TOWER_PAGE_GEAR:
		_drawGear(font, view);
		break;
	case TOWER_PAGE_CHOICE:
		_drawChoice(font, view);
		break;
	case TOWER_PAGE_DIARY:
		_drawDiary(font, view);
		break;
	case TOWER_PAGE_BOSSES:
		_drawBosses(font, view);
		break;
	case TOWER_PAGE_DEEDS:
		_drawDeeds(font, view);
		break;
	case TOWER_PAGE_ALBUM:
		_drawAlbum(font, view);
		break;
	case TOWER_PAGE_SHELF:
		_drawShelf(font, view);
		break;
	case TOWER_PAGE_FORGE:
		_drawForge(font, view);
		break;
	case TOWER_PAGE_DAILY:
		_drawDaily(font, view);
		break;
	case TOWER_PAGE_LAP:
		_drawLap(font, view);
		break;
	case TOWER_PAGE_HELP:
		_drawHelp(font, view);
		break;
	}
}
