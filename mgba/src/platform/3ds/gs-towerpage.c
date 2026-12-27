/* Pagina de la Torre de Weyard en la pantalla tactil: como va la subida y lo que hace cada pieza que se
 * vende, la recompensa de cada jefe y el diario. Aqui se sube, se compra y se cura; tambien en el recibidor.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include "gs-towerpage.h"

#include "gs-bestiary.h"
#include "gs-faces.h"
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
#define TAB_W 100 /* comprar y mejorar; la ruleta y el reto */
/* Pagina de la ruleta: los premios en corro y, a la derecha, la lista */
#define RING_W 142
#define RING_X (RING_W / 2)
#define RING_Y (HEAD_H + (STRIP_Y - HEAD_H) / 2)
#define RING_CELL 28
#define SLOT_Y (HEAD_H + 5)
#define SLOT_H 17
#define SPIN_W 48
#define SPIN_H 32
#define SPIN_LAPS 4
#define SPIN_FRAMES 150
/* Pagina del evento */
#define PRIZE_Y 106
#define FACES_H 34
#define FORGE_Y (HEAD_H + FACES_H)
#define FORGE_W (320 / GS_TOWER_FORGES)
#define FORGE_H 42
#define FORGE_CARD (FORGE_Y + FORGE_H)
#define LAP_W 196
#define LAP_Y 135
#define LAP_ROWS 5
#define NEXT_X (320 - BACK_W - ARROW_W)
#define PREVIOUS_X (NEXT_X - ARROW_W)
/* Pagina principal: el piso que toca, el camino del tramo, lo que hay en el piso tocado, y los botones */
#define PATH_Y 72
#define PATH_H 34
#define INFO_Y (PATH_Y + PATH_H)
#define INFO_H 20
#define OTHER_W 98
#define ACT_Y (INFO_Y + INFO_H)
#define FIGHT_W 116
#define FIGHT_SMALL 46 /* con un evento debajo */
#define DOOR_W 68
#define DOOR_H 40
#define MODE_H 24
#define MODE_W 150
#define PARTS_Y (HEAD_H + MODE_H)
#define PART_COLUMNS 4
#define PART_ROWS 2
#define PART_PAGE (PART_COLUMNS * PART_ROWS)
#define PART_W (320 / PART_COLUMNS)
#define PART_H ((STRIP_Y - PARTS_Y) / PART_ROWS)
#define FOES_X 128
#define WHO_W 34 /* la cara de quien camina, arriba a la izquierda */
#define WALK_W (320 / 4)
#define WALK_H ((STRIP_Y - HEAD_H) / 2)
#define MEDAL_ICON CHOSEN_ICON
#define HELP_ROWS 5
#define HELP_PAGES 4
#define FOES_Y 14
#define GOODS_COLUMNS 5
#define GOODS_W (320 / GOODS_COLUMNS)
#define GOODS_H 46
#define GOODS_CARD (HEAD_H + GS_TOWER_ROWS / GOODS_COLUMNS * GOODS_H)
#define BUY_W 92
#define BUY_H 25
#define BUY_X (315 - BUY_W)
#define BUY_Y (STRIP_Y - BUY_H - 5)
#define ROW_STATS 190 /* ancho de lo que hace; a su derecha, quien lo lleva */
#define FACES 8
#define FACE_W 20
#define FACES_X 226
#define FACES_W (4 * (FACE_W + 1))
#define STEP_W 31
#define STEP_X 5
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
#define EVENT_W 92 /* boton del evento, entre luchar y curar */
#define BOSS_COLUMNS 3
#define BOSS_PAGE (BOSS_COLUMNS * 2)
#define BOSS_W 107
#define BOSS_H ((STRIP_Y - HEAD_H + 1) / 2)
#define DEED_ROWS 5
#define DEED_PAGE (DEED_ROWS * 2)
#define DEED_H ((STRIP_Y - HEAD_H) / DEED_ROWS)
#define CHOICES 3
#define CHOICE_Y (HEAD_H + 21)
#define CHOICE_H ((STRIP_Y - CHOICE_Y) / CHOICES)

/* Iconos del juego, por su numero: de objeto, de Psinergia o el orbe de un elemento */
struct Icon {
	enum { ICON_ITEM, ICON_SPELL, ICON_ORB, ICON_GEM } kind;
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
	case ICON_GEM:
		gsUiGem(x + 8, y + 8);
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
	[TOWER_NOTE_BOUGHT] = "Comprado: ya está en Objetos",
	[TOWER_NOTE_FULL] = "Nadie tiene hueco",
	[TOWER_NOTE_HEALED] = "¡Todos curados!",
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
static int look = 0; /* piso tocado en el camino; 0: el que toca */
static bool told = false; /* el resumen del tramo ya ha salido */
static bool helped = false; /* la explicacion ya ha salido */
static int seen = -1; /* ultimo evento que ya se ha enseñado */
static int spins = -1; /* ultima tirada que ya ha salido en pantalla */
static int rolling = 0; /* fotogramas que faltan para que pare */
static bool fallen = false;
static struct GsTowerWheel before; /* como estaba antes de tirar: hasta que para, no se cuenta nada */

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
	look = 0;
	fallen = false;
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
	gsTowerEvent(&view->event);
	if (seen >= 0 && view->event.serial != seen && view->event.kind && !offered && !view->over) {
		shown = true;
		which = TOWER_PAGE_EVENT;
	} else if (!view->event.kind && which == TOWER_PAGE_EVENT) {
		which = TOWER_PAGE_MAIN;
	}
	if (gsTowerInside()) {
		seen = view->event.serial;
	}
	gsTowerWheel(&view->wheel);
	view->spot = -1;
	if (which != TOWER_PAGE_WHEEL || spins < 0 || !view->wheel.open) {
		spins = view->wheel.spins;
		rolling = 0;
	} else if (spins != view->wheel.spins) {
		spins = view->wheel.spins;
		rolling = SPIN_FRAMES;
	}
	if (rolling) {
		/* Va parando poco a poco hasta donde ha caido */
		float left = --rolling / (float) SPIN_FRAMES;
		view->spot = (int) ((SPIN_LAPS * GS_TOWER_WHEEL + view->wheel.hit) * (1 - left * left * left) + 0.5f) % GS_TOWER_WHEEL;
		view->wheel = before;
		view->wheel.ready = false;
		fallen = !rolling;
	} else {
		before = view->wheel;
	}
	view->fallen = fallen;
	view->open = shown && gsTowerInside();
	view->which = which;
	view->sure = sure;
	view->doubt = doubt;
	if (!view->open) {
		return;
	}
	view->look = look && (look - 1) / GS_TOWER_PART == _part(&view->tower) ? look : view->tower.floor;
	if (which == TOWER_PAGE_PARTS) {
		view->pages = (view->tower.parts + PART_PAGE - 1) / PART_PAGE;
		page %= view->pages;
		view->pick = pick;
	} else if (which == TOWER_PAGE_GEAR) {
		view->pick = pick;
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
		view->pick = pick < GS_TOWER_ROWS && view->rows[pick].item ? pick : 0;
	} else if (which == TOWER_PAGE_FORGE) {
		struct GsTowerForge all[GS_TOWER_FORGES];
		int count = gsTowerForges(smith, all);
		view->smith = smith;
		for (i = 0; i < count; ++i) {
			view->forges[i] = all[i];
		}
		view->pick = pick < count ? pick : 0;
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
	} else if (which == TOWER_PAGE_WHEEL) {
		view->pick = pick;
	} else if (which == TOWER_PAGE_HELP) {
		view->pages = HELP_PAGES;
		page %= HELP_PAGES;
	} else if (which != TOWER_PAGE_MAIN && which != TOWER_PAGE_HELP && which != TOWER_PAGE_WALK && which != TOWER_PAGE_LAP && which != TOWER_PAGE_DAILY && which != TOWER_PAGE_EVENT) {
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
	fallen = false;
	page = 0;
	pick = 0;
	look = 0;
}

static void _touchStrip(const struct GsTowerPageView* view, int x) {
	if (x >= 320 - BACK_W) {
		_go(view->which == TOWER_PAGE_HELP && view->tower.best ? TOWER_PAGE_DIARY : view->which == TOWER_PAGE_SHELF ? TOWER_PAGE_ALBUM : view->which == TOWER_PAGE_ALBUM || view->which == TOWER_PAGE_BOSSES || view->which == TOWER_PAGE_DEEDS ? TOWER_PAGE_DIARY : TOWER_PAGE_MAIN);
	} else if (x < HELP_W && view->which == TOWER_PAGE_DIARY) {
		_go(TOWER_PAGE_HELP);
	} else if (x >= PREVIOUS_X && view->pages > 1) {
		page = (view->page + (x >= NEXT_X ? 1 : -1) + view->pages) % view->pages;
		cell = 0;
		pick = 0;
	}
}

enum { DOOR_HEAL, DOOR_SHOP, DOOR_WHEEL, DOOR_DAILY, DOOR_DIARY, DOOR_LEAVE };

static void _touchMain(const struct GsTowerPageView* view, int x, int y, bool wasSure) {
	const struct GsTowerView* t = &view->tower;
	bool can = t->state == TOWER_LOBBY && !t->busy;
	if (y >= ACT_Y && x < FIGHT_W) {
		if (t->offer.floor) {
			_go(TOWER_PAGE_CHOICE);
		} else if (view->event.kind && y >= ACT_Y + FIGHT_SMALL) {
			_go(TOWER_PAGE_EVENT);
		} else {
			gsTowerClimb();
		}
	} else if (y >= ACT_Y) {
		int door = (y - ACT_Y) / DOOR_H * 3 + (x - FIGHT_W) / DOOR_W;
		if (door == DOOR_HEAL) {
			gsTowerHeal();
		} else if (door == DOOR_SHOP) {
			_go(TOWER_PAGE_GEAR);
		} else if (door == DOOR_WHEEL) {
			_go(TOWER_PAGE_WHEEL);
		} else if (door == DOOR_DAILY) {
			_go(TOWER_PAGE_DAILY);
		} else if (door == DOOR_DIARY) {
			_go(TOWER_PAGE_DIARY);
		} else if (can && wasSure) {
			gsTowerLeave();
		} else {
			sure = can;
		}
	} else if (y >= INFO_Y) {
		if (t->parts > 1 && x >= 320 - OTHER_W) {
			_go(TOWER_PAGE_PARTS);
			page = _part(t) / PART_PAGE;
		}
	} else if (y >= PATH_Y && x >= STEP_X && x < STEP_X + STEP_W * GS_TOWER_PART) {
		int floor = _part(t) * GS_TOWER_PART + 1 + (x - STEP_X) / STEP_W;
		look = floor > GS_TOWER_LAST ? 0 : floor;
	} else if (y < WHO_W + 8 && x < WHO_W + 8) {
		_go(TOWER_PAGE_WALK);
	}
}

static void _touchParts(const struct GsTowerPageView* view, int x, int y, int wasDoubt) {
	const struct GsTowerView* t = &view->tower;
	bool can = t->state == TOWER_LOBBY && !t->busy;
	bool inside = (t->floor - 1) % GS_TOWER_PART;
	int before = pick;
	pick = 0;
	if (y >= HEAD_H && y < PARTS_Y) {
		if (x >= MODE_W) {
			if (view->over) {
				_go(TOWER_PAGE_LAP);
			}
		} else if (can && t->canHard) {
			if (inside && wasDoubt != DOUBT_HARD) {
				doubt = DOUBT_HARD;
			} else {
				gsTowerHard(!t->hard);
			}
		}
	} else if (y >= PARTS_Y && can) {
		int row = (y - PARTS_Y) / PART_H;
		int part = view->page * PART_PAGE + (row < PART_ROWS ? row : PART_ROWS - 1) * PART_COLUMNS + x / PART_W;
		if (part >= t->parts) {
			return;
		}
		/* A medio tramo se pierden los pisos que se llevan, y con la ayuda de un jefe, la ayuda */
		if ((inside || t->blessing) && (wasDoubt != DOUBT_PART || before != part + 1)) {
			doubt = DOUBT_PART;
			pick = part + 1;
		} else if (part == _part(t) && !inside) {
			_go(TOWER_PAGE_MAIN);
		} else {
			gsTowerStart(part);
			_go(TOWER_PAGE_MAIN);
		}
	}
}

void gsTowerPageTouch(const struct GsTowerPageView* view, int x, int y) {
	bool wasSure = sure;
	int wasDoubt = doubt;
	int row;
	sure = false;
	doubt = false;
	gsTowerQuiet();
	if (y >= STRIP_Y && view->which != TOWER_PAGE_MAIN) {
		_touchStrip(view, x);
		return;
	}
	switch (view->which) {
	case TOWER_PAGE_MAIN:
		_touchMain(view, x, y, wasSure);
		break;
	case TOWER_PAGE_PARTS:
		_touchParts(view, x, y, wasDoubt);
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
		if (y < FORGE_CARD) {
			row = x / FORGE_W;
			if (view->forges[row].item) {
				pick = row;
			}
		} else if (x >= BUY_X && y >= BUY_Y - 4 && view->forges[view->pick].price && view->tower.shards >= view->forges[view->pick].price) {
			gsTowerForge(view->forges[view->pick].item);
		}
		break;
	case TOWER_PAGE_WALK:
		row = (y - HEAD_H) / WALK_H * 4 + x / WALK_W;
		if (y >= HEAD_H && row < FACES && view->tower.state == TOWER_LOBBY && !view->tower.busy && !view->tower.moving) {
			gsTowerWalk(row);
			_go(TOWER_PAGE_MAIN);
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
		if (y < HEAD_H && x < TAB_W) {
			_go(TOWER_PAGE_WHEEL);
		} else if (y >= FIGHT_Y) {
			gsTowerDare();
		}
		break;
	case TOWER_PAGE_WHEEL:
		if (view->spot >= 0) {
			break; /* girando */
		}
		fallen = false;
		pick = 0;
		if (y < HEAD_H) {
			if (x >= TAB_W && x < TAB_W * 2) {
				_go(TOWER_PAGE_DAILY);
			}
		} else if (x >= RING_W) {
			row = (y - SLOT_Y) / SLOT_H;
			pick = y >= SLOT_Y && row < GS_TOWER_WHEEL && view->wheel.open ? row + 1 : 0;
		} else if (view->wheel.ready) {
			gsTowerSpin();
		}
		break;
	case TOWER_PAGE_EVENT:
		if (y >= FIGHT_Y) {
			gsTowerFight();
		}
		break;
	case TOWER_PAGE_GEAR:
		if (y < HEAD_H && x >= TAB_W && x < TAB_W * 2) {
			_go(TOWER_PAGE_FORGE);
		} else if (y >= HEAD_H && y < GOODS_CARD) {
			row = (y - HEAD_H) / GOODS_H * GOODS_COLUMNS + x / GOODS_W;
			if (view->rows[row].item) {
				pick = row;
			}
		} else if (y >= BUY_Y - 4 && x >= BUY_X && view->rows[view->pick].item && view->tower.shards >= view->rows[view->pick].stats.price) {
			gsTowerBuy(view->rows[view->pick].item);
		}
		break;
	case TOWER_PAGE_DEEDS:
	case TOWER_PAGE_HELP:
	case TOWER_PAGE_LAP:
		break;
	}
}

static const struct {
	const char* door;
	const char* name;
	const char* text;
} events[EVENT_MAX] = {
	[EVENT_DJINNI] = { "¡Un Djinni!", "Un Djinni salvaje", "Véncelo y se unirá a ti" },
	[EVENT_BOSS] = { "¡Un jefe!", "Un jefe errante", "Más fuerte que en su piso, y guarda un Djinni" },
	[EVENT_THIEVES] = { "¡Ladrones!", "Ladrones de fragmentos", "Véncelos y quédate con su botín" },
};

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
		if (!note) {
			gsUiText(font, right - 10, STRIP_Y + 18, GUI_ALIGN_RIGHT, COL_LABEL, "%i/%i", view->page + 1, view->pages);
		}
		gsUiText(font, 10, STRIP_Y + 18, GUI_ALIGN_LEFT, note ? COL_GOLD : color, "%s", gsT(note ? notes[note] : help));
		for (i = 0; i < 2; ++i) {
			int x = i ? NEXT_X : PREVIOUS_X;
			gsUiPanel(x, STRIP_Y, ARROW_W, STRIP_H, BTN_ON);
			gsUiArrow(x + ARROW_W / 2 - 3, STRIP_Y + STRIP_H / 2 - 4, i);
		}
	} else {
		gsUiText(font, (left + right) / 2, STRIP_Y + 18, GUI_ALIGN_HCENTER, note ? COL_GOLD : color, "%s", gsT(note ? notes[note] : help));
	}
	if (view->which == TOWER_PAGE_HELP && !view->tower.best) {
		gsUiButton(font, 320 - BACK_W, STRIP_Y, BACK_W, STRIP_H, BTN_GREEN, "Empezar");
	} else {
		gsUiBack(font, 320 - BACK_W, STRIP_Y, BACK_W, STRIP_H);
	}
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
static void _drawPath(struct GUIFont* font, const struct GsTowerView* t, int look) {
	int first = _part(t) * GS_TOWER_PART + 1;
	int road = PATH_Y + 21;
	int i;
	gsUiWindow(0, PATH_Y, 320, PATH_H);
	/* La senda: dorada hasta donde se ha llegado */
	int steps = GS_TOWER_LAST - first < GS_TOWER_PART - 1 ? GS_TOWER_LAST - first : GS_TOWER_PART - 1;
	gsRect(STEP_X + STEP_W / 2, road - 1, steps * STEP_W, 4, 0xFF392800);
	gsRect(STEP_X + STEP_W / 2, road, steps * STEP_W, 2, 0xFFC69A4A);
	gsRect(STEP_X + STEP_W / 2, road, (t->floor - first) * STEP_W, 2, COL_GOLD);
	for (i = 0; i <= steps; ++i) {
		int x = STEP_X + i * STEP_W;
		int floor = first + i;
		int step = floor % GS_TOWER_PART;
		int middle = x + STEP_W / 2;
		bool boss = step % 5 == 0 || floor == GS_TOWER_LAST;
		bool now = floor == t->floor;
		bool done = floor < t->floor;
		u32 edge = floor == look ? COL_GOLD : boss && !done ? 0xFF3939C6 : 0xFF9C7118;
		gsUiText(font, middle, PATH_Y + 11, GUI_ALIGN_HCENTER, now ? COL_GOLD : done ? COL_OFF : boss ? COL_BAD : COL_TEXT, "%i", floor);
		/* Una casilla por piso, con las esquinas quitadas */
		gsRect(middle - 9, PATH_Y + 12, 18, 20, edge);
		gsRect(middle - 10, PATH_Y + 13, 20, 18, edge);
		gsRect(middle - 9, PATH_Y + 13, 18, 18, done ? 0xFF4A3400 : boss ? 0xFF181852 : 0xFF524200);
		if (now) {
			gsUiFaceSmall(font, t->walker, middle - 9, PATH_Y + 13, 18);
			continue;
		}
		if (t->teach[i]) {
			gsUiSpell(gsSpellsIcon(t->teach[i]), middle - 8, PATH_Y + 14, !done);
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
		if (done) {
			gsUiCheck(middle + 1, PATH_Y + 22);
		}
	}
}

/* Que hay en un piso del camino, con palabras */
static const char* _tellFloor(const struct GsTowerView* t, int floor, u32* color) {
	static char text[64];
	int at = (floor - 1) % GS_TOWER_PART;
	/* Lo que guarda el jefe y aun no se tiene */
	if (t->teach[at]) {
		*color = COL_GOLD;
		snprintf(text, sizeof(text), gsT("jefe, enseña %s"), gsSpellsName(t->teach[at]));
		return text;
	}
	if (t->guards[at] >= 0 && floor % 5 == 0) {
		*color = COL_GOLD;
		return "jefe, guarda un Djinni";
	}
	int step = floor % GS_TOWER_PART;
	enum GsTowerRule rule = t->way[(floor - 1) % GS_TOWER_PART];
	*color = COL_TEXT;
	if (step % 5 == 0 || floor == GS_TOWER_LAST) {
		*color = COL_BAD;
		return step ? "jefe con recompensa" : "jefe, y se guarda";
	}
	if (rule) {
		*color = rule == RULE_GOLD ? COL_GOLD : COL_BAD;
		return rules[rule].text;
	}
	if (step == 2 && floor > t->best) {
		return "al ganar, un cofre";
	}
	return step == 4 ? "luego, un mercader" : step == 7 ? "luego, una fuente" : "combate normal";
}

/* La linea de debajo del camino: el aviso, o que hay en el piso tocado */
static void _drawInfo(struct GUIFont* font, const struct GsTowerPageView* view) {
	const struct GsTowerView* t = &view->tower;
	int w = t->parts > 1 ? 320 - OTHER_W : 320;
	u32 color = COL_GOLD;
	char text[96];
	gsUiWindow(0, INFO_Y, w, INFO_H);
	if (t->note) {
		snprintf(text, sizeof(text), "%s", gsT(notes[t->note]));
	} else if (view->sure) {
		snprintf(text, sizeof(text), "%s", gsT(t->floor % GS_TOWER_PART == 1 ? "Tu avance está guardado" : "Perderás los pisos sin guardar"));
		color = t->floor % GS_TOWER_PART == 1 ? COL_GOOD : COL_BAD;
	} else if (t->state != TOWER_LOBBY) {
		snprintf(text, sizeof(text), "%s", gsT("Combate en curso"));
	} else if (t->moving) {
		snprintf(text, sizeof(text), "%s", gsT("Un momento..."));
		color = COL_LABEL;
	} else if (t->busy) {
		snprintf(text, sizeof(text), "%s", gsT("Cierra el menú o el diálogo"));
	} else {
		char floor[24];
		const char* tell = gsT(_tellFloor(t, view->look, &color));
		snprintf(floor, sizeof(floor), gsT("Piso %i"), view->look);
		snprintf(text, sizeof(text), "%s: %s", floor, tell);
	}
	text[gsUiFit(font, text, w - 16)] = 0;
	gsUiText(font, w / 2, INFO_Y + 14, GUI_ALIGN_HCENTER, color, "%s", text);
	if (t->parts > 1) {
		gsUiButton(font, w, INFO_Y, OTHER_W, INFO_H, BTN_ON, "Otros pisos");
	}
}

/* Lo que se hace casi siempre, a lo grande: luchar y curarse */
static void _drawFight(struct GUIFont* font, int x, int y, int w, int h, bool can) {
	const char* text = gsT("Luchar");
	gsUiPanel(x, y, w, h, can ? BTN_RED : BTN_OFF);
	if (h >= GS_COMMAND_SIDE * 2 + 20) {
		gsUiCommandBig(CMD_FIGHT, x + w / 2 - GS_COMMAND_SIDE, y + 5, can);
		gsUiTitle(font, x + w / 2, y + h - 8, GUI_ALIGN_HCENTER, can ? COL_TEXT : COL_OFF, text);
	} else {
		gsUiCommand(CMD_FIGHT, x + w / 2 - 42, y + (h - GS_COMMAND_SIDE) / 2, can);
		gsUiTitle(font, x + w / 2 - 12, y + h / 2 + 5, GUI_ALIGN_LEFT, can ? COL_TEXT : COL_OFF, text);
	}
}

/* Lo que se hace casi siempre, a lo grande, y las seis puertas, cada una con su dibujo */
static void _drawActs(struct GUIFont* font, const struct GsTowerPageView* view) {
	const struct GsTowerView* t = &view->tower;
	bool can = t->state == TOWER_LOBBY && !t->busy;
	bool heals = can && t->hurt && t->shards >= t->heal;
	int h = 206 - ACT_Y;
	int i;
	if (t->offer.floor) {
		gsUiPanel(0, ACT_Y, FIGHT_W, h, BTN_GOLD);
		gsUiCommandBig(CMD_ITEM, FIGHT_W / 2 - GS_COMMAND_SIDE, ACT_Y + 5, true);
		gsUiText(font, FIGHT_W / 2, ACT_Y + h - 8, GUI_ALIGN_HCENTER, COL_TEXT, "Tu recompensa");
	} else if (view->event.kind) {
		_drawFight(font, 0, ACT_Y, FIGHT_W, FIGHT_SMALL, can);
		gsUiButton(font, 0, ACT_Y + FIGHT_SMALL, FIGHT_W, h - FIGHT_SMALL, BTN_GOLD, events[view->event.kind].door);
		gsUiBadge(FIGHT_W - 11, ACT_Y + FIGHT_SMALL + 9);
	} else {
		_drawFight(font, 0, ACT_Y, FIGHT_W, h, can);
	}
	const struct {
		enum GsCommand icon;
		const char* name;
		enum GsButton state;
		bool calls;
	} doors[] = {
		[DOOR_HEAL] = { CMD_PSYNERGY, t->hurt ? "Curar" : "Sanos", heals ? BTN_GREEN : BTN_OFF, false },
		[DOOR_SHOP] = { CMD_COINS, "Tienda", BTN_ON, false },
		[DOOR_WHEEL] = { CMD_SUMMON, "Ruleta", BTN_ON, view->wheel.ready },
		[DOOR_DAILY] = { CMD_MONSTER, "Reto", BTN_ON, view->daily.height && !view->daily.won },
		[DOOR_DIARY] = { CMD_GUIDE, "Diario", BTN_ON, false },
		[DOOR_LEAVE] = { CMD_LEAVE, view->sure ? "¿Salir?" : "Salir", !can ? BTN_OFF : view->sure ? BTN_RED : BTN_ON, false },
	};
	for (i = 0; i <= DOOR_LEAVE; ++i) {
		int x = FIGHT_W + i % 3 * DOOR_W;
		int y = ACT_Y + i / 3 * DOOR_H;
		bool on = doors[i].state != BTN_OFF;
		gsUiPanel(x, y, DOOR_W, DOOR_H, doors[i].state);
		if (i == DOOR_HEAL) {
			gsUiSpell(72, x + (t->hurt ? 9 : DOOR_W / 2 - 8), y + 6, on);
			if (t->hurt) {
				gsUiText(font, x + DOOR_W - 9, y + 18, GUI_ALIGN_RIGHT, t->shards >= t->heal ? COL_GOLD : COL_BAD, "%i", t->heal);
			}
		} else {
			gsUiCommand(doors[i].icon, x + (DOOR_W - GS_COMMAND_SIDE) / 2, y + 3, on);
		}
		gsUiText(font, x + DOOR_W / 2, y + DOOR_H - 4, GUI_ALIGN_HCENTER, on ? COL_TEXT : COL_OFF, "%s", gsT(doors[i].name));
		if (doors[i].calls) {
			gsUiBadge(x + DOOR_W - 11, y + 10);
		}
	}
}

static void _drawTower(struct GUIFont* font, const struct GsTowerPageView* view) {
	const struct GsTowerView* t = &view->tower;
	bool can = t->state == TOWER_LOBBY && !t->busy;
	char text[48];
	int y = 38;
	gsUiScene(0, 0, 320, PATH_Y);
	_drawFoes(t->foes, FOES_Y, PATH_Y, t->boss && !t->met);
	snprintf(text, sizeof(text), gsT(t->hard ? "Piso %i, difícil" : "Piso %i"), t->floor);
	gsUiPanel(4, 4, WHO_W, WHO_W, can ? BTN_ON : BTN_OFF);
	gsUiFace(font, t->walker, 8, 8, WHO_W - 8);
	gsUiTitle(font, 45, 20, GUI_ALIGN_LEFT, t->hard ? COL_GOLD : COL_TEXT, text);
	gsUiText(font, 45, 34, GUI_ALIGN_LEFT, t->boss ? COL_BAD : COL_LABEL, t->boss ? "Jefe de nivel %i" : "Enemigos: nv. %i", t->level);
	_drawShards(font, t);
	if (t->rule) {
		_icon(rules[t->rule].icon, 10, y, true);
		gsUiText(font, 30, y + 12, GUI_ALIGN_LEFT, COL_BAD, "%s", gsT(rules[t->rule].name));
		y += 16;
	}
	if (t->blessing) {
		gsUiSpell(blessings[t->blessing].icon, 10, y, true);
		gsUiText(font, 30, y + 12, GUI_ALIGN_LEFT, COL_GOOD, "%s", gsT(blessings[t->blessing].name));
		y += 16;
	}
	if (t->best && y < 60) {
		gsUiText(font, 12, 64, GUI_ALIGN_LEFT, COL_LABEL, "Récord: piso %i", t->best);
	}
	_drawPath(font, t, view->look);
	_drawInfo(font, view);
	_drawActs(font, view);
}

/* Todos los tramos abiertos: se toca uno y se sube desde ahi */
static void _drawParts(struct GUIFont* font, const struct GsTowerPageView* view) {
	const struct GsTowerView* t = &view->tower;
	bool can = t->state == TOWER_LOBBY && !t->busy;
	char text[48];
	int i;
	_drawHead(font, t, CMD_CONTINUE, view->doubt ? "¿Perder los pisos sin guardar?" : "¿Desde qué piso?");
	gsUiButton(font, 0, HEAD_H, MODE_W, MODE_H, !can || !t->canHard ? BTN_OFF : t->hard || view->doubt == DOUBT_HARD ? BTN_LIT : BTN_ON, t->hard ? "Modo difícil: sí" : "Modo difícil: no");
	if (view->over) {
		gsUiButton(font, MODE_W, HEAD_H, 320 - MODE_W, MODE_H, BTN_ON, "Resumen del tramo");
	} else {
		gsUiWindow(MODE_W, HEAD_H, 320 - MODE_W, MODE_H);
		gsUiText(font, (MODE_W + 320) / 2, HEAD_H + 16, GUI_ALIGN_HCENTER, t->hard ? COL_GOLD : COL_LABEL, t->hard ? "Doble de fragmentos" : "Más difícil, más premio");
	}
	gsUiWindow(0, PARTS_Y, 320, STRIP_Y - PARTS_Y);
	for (i = 0; i < PART_PAGE && view->page * PART_PAGE + i < t->parts; ++i) {
		int part = view->page * PART_PAGE + i;
		int first = part * GS_TOWER_PART + 1;
		int last = first + GS_TOWER_PART - 1;
		bool lit = view->doubt ? view->pick == part + 1 : part == _part(t);
		snprintf(text, sizeof(text), "%i-%i", first, last > GS_TOWER_LAST ? GS_TOWER_LAST : last);
		int x = i % PART_COLUMNS * PART_W;
		int y = PARTS_Y + i / PART_COLUMNS * PART_H;
		last = last > GS_TOWER_LAST ? GS_TOWER_LAST : last;
		gsUiPanel(x, y, PART_W, PART_H, !can ? BTN_OFF : lit ? view->doubt ? BTN_RED : BTN_LIT : BTN_ON);
		/* El jefe del final del tramo; en sombra hasta vencerlo */
		gsBestiaryPicture(gsTowerGuard(last), x + 5, y + 5, PART_W - 10, PART_H - 23, t->best < last);
		gsUiText(font, x + PART_W / 2, y + PART_H - 8, GUI_ALIGN_HCENTER, can ? COL_TEXT : COL_OFF, "%s", text);
		if (t->best >= last) {
			gsUiCheck(x + PART_W - 15, y + 7);
		}
	}
	_drawStrip(font, view, view->doubt ? COL_BAD : COL_LABEL, view->doubt ? "Toca otra vez" : view->pages > 1 ? "Elige pisos" : "Repítelos si te falta nivel");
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
static void _drawUsers(struct GUIFont* font, int who, int right, int y, int h) {
	int users = __builtin_popcount(who & 0xFF);
	int j;
	if (users == FACES) {
		gsUiText(font, right, y + h / 2 + 4, GUI_ALIGN_RIGHT, COL_LABEL, "Todos");
		return;
	}
	/* Si no caben, unos un poco por encima de otros */
	int step = users > 4 ? (FACES_W - FACE_W) / (users - 1) : FACE_W + 1;
	int x = right - FACE_W - (users - 1) * step;
	for (j = 0; j < FACES; ++j) {
		if (who >> j & 1) {
			gsUiFace(font, j, x, y + (h - FACE_W) / 2, FACE_W);
			x += step;
		}
	}
}

/* Las dos partes de la tienda */
static void _drawTabs(struct GUIFont* font, const struct GsTowerView* t, bool forge) {
	gsUiIconButton(font, 0, 0, TAB_W, HEAD_H, forge ? BTN_ON : BTN_LIT, CMD_COINS, "Comprar");
	gsUiPanel(TAB_W, 0, TAB_W, HEAD_H, forge ? BTN_LIT : BTN_ON);
	gsUiItem(1, TAB_W + 10, 7);
	gsUiText(font, TAB_W + 63, HEAD_H / 2 + 5, GUI_ALIGN_HCENTER, COL_TEXT, "Mejorar");
	gsUiWindow(TAB_W * 2, 0, 320 - TAB_W * 2, HEAD_H);
	_drawShards(font, t);
}

/* Lo que cuesta algo y el boton de pagarlo, abajo a la derecha */
static void _drawPay(struct GUIFont* font, const struct GsTowerView* t, const char* action, int price) {
	bool on = t->shards >= price && t->state == TOWER_LOBBY && !t->busy;
	char text[16];
	snprintf(text, sizeof(text), "%i", price);
	int x = BUY_X + BUY_W / 2 - (gsUiWidth(font, text, strlen(text)) + 18) / 2;
	gsUiPanel(BUY_X, BUY_Y, BUY_W, BUY_H, on ? BTN_GREEN : BTN_OFF);
	gsUiText(font, BUY_X + BUY_W / 2, BUY_Y + BUY_H / 2 + 5, GUI_ALIGN_HCENTER, on ? COL_TEXT : COL_OFF, "%s", gsT(action));
	gsUiItem(SHARD_ICON, x, BUY_Y - 18);
	gsUiText(font, x + 18, BUY_Y - 6, GUI_ALIGN_LEFT, t->shards >= price ? COL_GOLD : COL_BAD, "%s", text);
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
	const struct GsTowerForge* f = &view->forges[view->pick];
	char name[64];
	int i;
	_drawTabs(font, t, true);
	for (i = 0; i < FACES; ++i) {
		int x = i * 320 / FACES;
		gsUiPanel(x, HEAD_H, 320 / FACES, FACES_H, i == view->smith ? BTN_LIT : BTN_ON);
		gsUiFace(font, i, x + (320 / FACES - 26) / 2, HEAD_H + (FACES_H - 26) / 2, 26);
	}
	for (i = 0; i < GS_TOWER_FORGES; ++i) {
		const struct GsTowerForge* piece = &view->forges[i];
		int x = i * FORGE_W;
		if (!piece->item) {
			gsUiWindow(x, FORGE_Y, FORGE_W, FORGE_H);
			continue;
		}
		gsUiPanel(x, FORGE_Y, FORGE_W, FORGE_H, i == view->pick ? BTN_LIT : BTN_ON);
		gsUiItemBig(gsItemsIcon(piece->item), x + (FORGE_W - GS_ICON_SIDE * 2) / 2, FORGE_Y + 5);
		if (piece->level) {
			gsUiText(font, x + FORGE_W - 4, FORGE_Y + FORGE_H - 5, GUI_ALIGN_RIGHT, COL_GOLD, "+%i", piece->level);
		}
	}
	gsUiWindow(0, FORGE_CARD, 320, STRIP_Y - FORGE_CARD);
	if (!f->item) {
		gsUiText(font, 160, FORGE_CARD + 40, GUI_ALIGN_HCENTER, COL_LABEL, "No lleva nada que se pueda mejorar");
	} else {
		_nameOf(f->item, name, sizeof(name));
		gsUiItemBig(gsItemsIcon(f->item), 12, FORGE_CARD + 20);
		gsUiTitle(font, 54, FORGE_CARD + 22, GUI_ALIGN_LEFT, f->level ? COL_GOLD : COL_TEXT, name);
		if (f->price) {
			gsUiArrow(56, FORGE_CARD + 35, true);
			gsUiText(font, 68, FORGE_CARD + 44, GUI_ALIGN_LEFT, COL_GOOD, f->attack ? "Ataque +%i" : "Defensa +%i", f->more);
			_drawPay(font, t, "Mejorar", f->price);
		} else {
			gsUiText(font, 54, FORGE_CARD + 44, GUI_ALIGN_LEFT, COL_GOLD, "Al máximo");
		}
	}
	_drawStrip(font, view, COL_LABEL, f->price && t->shards < f->price ? "Te faltan fragmentos" : "Las piezas iguales mejoran a la vez");
}

/* Lo que vende el tendero, que alli solo dice el nombre */
static void _drawGear(struct GUIFont* font, const struct GsTowerPageView* view) {
	const struct GsTowerView* t = &view->tower;
	int item = view->rows[view->pick].item;
	const struct GsGearStats* s = &view->rows[view->pick].stats;
	char text[96];
	int i;
	_drawTabs(font, t, false);
	for (i = 0; i < GS_TOWER_ROWS; ++i) {
		int id = view->rows[i].item;
		int price = view->rows[i].stats.price;
		int x = i % GOODS_COLUMNS * GOODS_W;
		int y = HEAD_H + i / GOODS_COLUMNS * GOODS_H;
		if (!id) {
			gsUiWindow(x, y, GOODS_W, GOODS_H);
			continue;
		}
		gsUiPanel(x, y, GOODS_W, GOODS_H, i == view->pick ? BTN_LIT : BTN_ON);
		gsUiItemBig(gsItemsIcon(id), x + (GOODS_W - GS_ICON_SIDE * 2) / 2, y + 2);
		gsUiText(font, x + GOODS_W / 2, y + GOODS_H - 4, GUI_ALIGN_HCENTER, t->shards >= price ? COL_GOLD : COL_BAD, "%i", price);
	}
	gsUiWindow(0, GOODS_CARD, 320, STRIP_Y - GOODS_CARD);
	const char* help = "Toca uno para verlo";
	if (item) {
		_nameOf(item, text, sizeof(text));
		gsUiTitle(font, 10, GOODS_CARD + 18, GUI_ALIGN_LEFT, COL_TEXT, text);
		_describe(font, item, s, text, sizeof(text));
		text[gsUiFit(font, text, BUY_X - 14)] = 0;
		gsUiText(font, 10, GOODS_CARD + 31, GUI_ALIGN_LEFT, COL_LABEL, "%s", text);
		if (s->kind && s->kind != 6) {
			int users = __builtin_popcount(s->users & 0xFF);
			_drawUsers(font, s->users, users == FACES ? 10 + gsUiWidth(font, gsT("Todos"), strlen(gsT("Todos"))) : 10 + (users > 4 ? FACES_W : users * (FACE_W + 1)), GOODS_CARD + 34, FACE_W);
		}
		_drawPay(font, t, "Comprar", s->price);
		if (t->shards < s->price) {
			help = "Te faltan fragmentos";
		}
	}
	if (t->busy && !t->moving) {
		help = "Cierra antes el menú";
	}
	_drawStrip(font, view, COL_LABEL, help);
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

/* Los ocho: el que se toque sera quien camine por la sala */
static void _drawWalk(struct GUIFont* font, const struct GsTowerPageView* view) {
	const struct GsTowerView* t = &view->tower;
	bool can = t->state == TOWER_LOBBY && !t->busy && !t->moving;
	char name[24];
	int i;
	_drawHead(font, t, CMD_STATUS, "¿Quién camina?");
	for (i = 0; i < FACES; ++i) {
		int x = i % 4 * WALK_W;
		int y = HEAD_H + i / 4 * WALK_H;
		int h = i < 4 ? WALK_H : STRIP_Y - y;
		gsUiPanel(x, y, WALK_W, h, i == t->walker ? BTN_LIT : can ? BTN_ON : BTN_OFF);
		gsUiFace(font, i, x + (WALK_W - GS_FACE_SIDE) / 2, y + 12, GS_FACE_SIDE);
		gsTowerName(i, name, sizeof(name));
		gsUiText(font, x + WALK_W / 2, y + 60, GUI_ALIGN_HCENTER, i == t->walker ? COL_GOLD : COL_TEXT, "%s", name);
	}
	_drawStrip(font, view, COL_LABEL, can ? "No cambia quién lucha" : t->state != TOWER_LOBBY ? "Combate en curso" : t->moving ? "Un momento..." : "Cierra el menú o el diálogo");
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
	case SOURCE_WILD:
		snprintf(out, size, "%s", gsT("Suelto por la torre, o en la ruleta"));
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
		_drawUsers(font, 1 << piece->who, 311, CARD_Y, STRIP_Y - CARD_Y);
	} else if (view->album < ALBUM_THINGS) {
		_drawUsers(font, view->prize.users, 311, CARD_Y, STRIP_Y - CARD_Y);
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

/* Las dos cosas de cada dia */
static void _drawToday(struct GUIFont* font, const struct GsTowerView* t, bool wheel) {
	gsUiIconButton(font, 0, 0, TAB_W, HEAD_H, wheel ? BTN_LIT : BTN_ON, CMD_SUMMON, "Ruleta");
	gsUiIconButton(font, TAB_W, 0, TAB_W, HEAD_H, wheel ? BTN_ON : BTN_LIT, CMD_MONSTER, "Reto");
	gsUiWindow(TAB_W * 2, 0, 320 - TAB_W * 2, HEAD_H);
	_drawShards(font, t);
}

static void _slotIcon(const struct GsTowerWheel* w, int slot, int x, int y, bool bright) {
	int id = w->slots[slot].id;
	switch (w->slots[slot].kind) {
	case SLOT_SHARDS:
		gsUiItemDim(SHARD_ICON, x, y, bright);
		break;
	case SLOT_ITEM:
		gsUiItemDim(gsItemsIcon(id), x, y, bright);
		break;
	case SLOT_DJINNI:
		gsUiOrb(id / DJINN_EACH, bright ? ORB_FULL : ORB_RING, x + 3, y + 3);
		break;
	case SLOT_SUMMON:
		gsUiSpell(gsSpellsIcon(id), x, y, bright);
		break;
	}
}

static void _slotName(const struct GsTowerWheel* w, int slot, char* out, size_t size) {
	int id = w->slots[slot].id;
	out[0] = 0;
	if (w->slots[slot].kind == SLOT_SHARDS) {
		snprintf(out, size, gsT("%i fragmentos"), w->slots[slot].shards);
	} else if (w->slots[slot].kind == SLOT_ITEM) {
		_nameOf(id, out, size);
	} else {
		snprintf(out, size, "%s", gsSpellsName(w->slots[slot].kind == SLOT_DJINNI ? DJINN_SPELLS + id : id));
	}
}

/* Los premios de la semana, y donde cae la tirada de hoy */
static void _drawWheel(struct GUIFont* font, const struct GsTowerPageView* view) {
	/* Un circulo de radio 52, desde arriba y a la derecha */
	static const int8_t places[GS_TOWER_WHEEL][2] = { { 0, -56 }, { 42, -40 }, { 54, 0 }, { 42, 40 }, { 0, 56 }, { -42, 40 }, { -54, 0 }, { -42, -40 } };
	static const char* const kinds[] = { "", "Un objeto", "Un Djinni", "Una invocación" };
	const struct GsTowerWheel* w = &view->wheel;
	const struct GsTowerView* t = &view->tower;
	bool can = t->state == TOWER_LOBBY && !t->busy;
	bool turning = view->spot >= 0;
	int lit = turning ? view->spot : view->fallen ? w->hit : view->pick - 1;
	char name[48], text[96];
	u32 color = COL_LABEL;
	int i;
	_drawToday(font, t, true);
	gsUiWindow(0, HEAD_H, RING_W, STRIP_Y - HEAD_H);
	gsUiWindow(RING_W, HEAD_H, 320 - RING_W, STRIP_Y - HEAD_H);
	for (i = 0; w->open && i < GS_TOWER_WHEEL; ++i) {
		int x = RING_X + places[i][0];
		int y = RING_Y + places[i][1];
		int line = SLOT_Y + i * SLOT_H;
		gsUiPanel(x - RING_CELL / 2, y - RING_CELL / 2, RING_CELL, RING_CELL, i == lit ? BTN_LIT : BTN_ON);
		_slotIcon(w, i, x - GS_ICON_SIDE / 2, y - GS_ICON_SIDE / 2, i == lit || !w->slots[i].have);
		if (i == lit) {
			gsRect(RING_W + 5, line, 320 - RING_W - 10, SLOT_H, 0xFFE7A629);
		}
		_slotIcon(w, i, RING_W + 8, line, true);
		_slotName(w, i, name, sizeof(name));
		name[gsUiFit(font, name, 108)] = 0;
		gsUiText(font, RING_W + 28, line + 13, GUI_ALIGN_LEFT, i == lit ? COL_TEXT : w->slots[i].have ? COL_OFF : w->slots[i].kind == SLOT_SHARDS ? COL_TEXT : COL_GOLD, "%s", name);
		gsUiText(font, 311, line + 13, GUI_ALIGN_RIGHT, i == lit ? COL_TEXT : COL_LABEL, "%i%%", w->slots[i].chance);
	}
	gsUiButton(font, RING_X - SPIN_W / 2, RING_Y - SPIN_H / 2, SPIN_W, SPIN_H, w->ready && can ? BTN_GREEN : BTN_OFF, turning ? "..." : w->ready ? "Girar" : "Mañana");
	if (turning || !w->open) {
		snprintf(text, sizeof(text), "%s", gsT(turning ? "¡Suerte!" : "Un momento..."));
	} else if (view->fallen && w->hit >= 0) {
		color = w->again ? COL_TEXT : COL_GOLD;
		_slotName(w, w->hit, name, sizeof(name));
		if (w->again) {
			snprintf(text, sizeof(text), gsT("Repetido: ganas %i fragmentos"), w->won);
		} else {
			snprintf(text, sizeof(text), gsT("¡Has ganado %s!"), name);
		}
	} else if (view->pick) {
		i = view->pick - 1;
		color = COL_TEXT;
		if (w->slots[i].have) {
			snprintf(text, sizeof(text), gsT("Ya lo tienes: daría %i fragmentos"), w->slots[i].shards);
		} else if (w->slots[i].kind == SLOT_ITEM) {
			struct GsGearStats stats;
			gsGearStats(w->slots[i].id, &stats);
			_describe(font, w->slots[i].id, &stats, text, sizeof(text));
		} else {
			_slotName(w, i, text, sizeof(text));
			if (w->slots[i].kind != SLOT_SHARDS) {
				snprintf(text, sizeof(text), "%s", gsT(kinds[w->slots[i].kind]));
			}
		}
	} else if (w->ready) {
		snprintf(text, sizeof(text), "%s", gsT(can ? "Una tirada gratis cada día" : "Cierra antes el menú"));
	} else {
		snprintf(text, sizeof(text), gsT(w->days > 1 ? "Premios nuevos en %i días" : "Mañana, premios nuevos"), w->days);
	}
	text[gsUiFit(font, text, 320 - BACK_W - 16)] = 0;
	_drawStrip(font, view, color, text);
}

/* Lo que ha aparecido: quien es, que da y el boton */
static void _drawEvent(struct GUIFont* font, const struct GsTowerPageView* view) {
	const struct GsTowerEvent* e = &view->event;
	const struct GsTowerView* t = &view->tower;
	bool can = t->state == TOWER_LOBBY && !t->busy;
	char text[64];
	_drawHead(font, t, CMD_FIGHT, events[e->kind].name);
	gsUiScene(0, HEAD_H, 320, PRIZE_Y - HEAD_H);
	_drawFoes(e->foes, HEAD_H + 5, PRIZE_Y, false);
	gsUiText(font, 12, HEAD_H + 17, GUI_ALIGN_LEFT, COL_BAD, "Nivel %i", e->level);
	gsUiWindow(0, PRIZE_Y, 320, FIGHT_Y - PRIZE_Y);
	if (e->djinni >= 0) {
		gsUiOrb(e->djinni / DJINN_EACH, ORB_FULL, 14, PRIZE_Y + 9);
		snprintf(text, sizeof(text), "%s", gsSpellsName(DJINN_SPELLS + e->djinni));
	} else {
		gsUiItem(gsItemsIcon(e->item), 11, PRIZE_Y + 6);
		_nameOf(e->item, text, sizeof(text));
	}
	gsUiText(font, 32, PRIZE_Y + 18, GUI_ALIGN_LEFT, e->have ? COL_OFF : COL_GOLD, "%s", text);
	if (e->have) {
		gsUiText(font, 124, PRIZE_Y + 18, GUI_ALIGN_LEFT, COL_LABEL, "Ya lo tienes: da más");
	}
	gsUiItem(SHARD_ICON, 246, PRIZE_Y + 6);
	gsUiText(font, 308, PRIZE_Y + 18, GUI_ALIGN_RIGHT, COL_GOLD, "%i", e->shards);
	gsUiText(font, 12, PRIZE_Y + 36, GUI_ALIGN_LEFT, COL_TEXT, "%s", gsT(events[e->kind].text));
	_drawFight(font, 0, FIGHT_Y, 320, STRIP_Y - FIGHT_Y, can);
	_drawStrip(font, view, COL_LABEL, can ? "Se irá al subir otro piso" : "Cierra antes el menú");
}

/* El combate de hoy, lo que da y los dias seguidos que se llevan */
static void _drawDaily(struct GUIFont* font, const struct GsTowerPageView* view) {
	const struct GsTowerDaily* d = &view->daily;
	const struct GsTowerView* t = &view->tower;
	bool can = t->state == TOWER_LOBBY && !t->busy;
	char text[48];
	int i;
	_drawToday(font, t, false);
	if (!d->height) {
		gsUiWindow(0, HEAD_H, 320, STRIP_Y - HEAD_H);
		gsUiText(font, 160, 92, GUI_ALIGN_HCENTER, COL_TEXT, "Cada día, un combate distinto con premio");
		gsUiText(font, 160, 116, GUI_ALIGN_HCENTER, COL_GOLD, "Supera el piso %i para abrirlo", GS_TOWER_DAILY);
		_drawStrip(font, view, COL_LABEL, "Sigue subiendo para abrirlo");
		return;
	}
	gsUiScene(0, HEAD_H, 320, DAYS_Y - HEAD_H);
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
		_drawFight(font, 0, FIGHT_Y, 320, STRIP_Y - FIGHT_Y, can);
	}
	if (d->won || !can) {
		_drawStrip(font, view, COL_LABEL, d->won ? "Vuelve cada día para no cortar la racha" : "Cierra antes el menú");
	} else {
		snprintf(text, sizeof(text), "%s", gsT(rules[d->rule].text));
		_drawStrip(font, view, COL_BAD, text);
	}
}

/* Lo que hay que saber: lo basico, los iconos del camino y lo demas */
static void _drawHelp(struct GUIFont* font, const struct GsTowerPageView* view) {
	static const char* const titles[HELP_PAGES] = { "Cómo se juega", "Qué hay en el camino", "Djinn, invocaciones y premios", "Para llegar más alto" };
	static const struct {
		struct Icon icon;
		const char* title;
		const char* text;
	} rows[HELP_PAGES][HELP_ROWS] = {
		{
			{ { ICON_ITEM, 1 }, "Toca Luchar para subir", "Cada combate ganado es un piso más" },
			{ { ICON_ITEM, SHARD_ICON }, "Ganas fragmentos", "Son el dinero de la torre: gástalos en la tienda" },
			{ { ICON_SPELL, 72 }, "Cúrate antes de luchar", "Entre pisos solo recuperas un poco" },
			{ { ICON_ITEM, CHOSEN_ICON }, "Se guarda cada diez pisos", "Si pierdes, vuelves al último guardado" },
			{ { ICON_SPELL, 90 }, "Toca un piso del camino", "Te dirá qué te espera en él" },
		}, {
			{ { ICON_SPELL, 89 }, "Jefe", "Cada cinco pisos. Al ganar eliges un premio" },
			{ { ICON_GEM, 0 }, "Cofre", "Fragmentos y un objeto, solo la primera vez" },
			{ { ICON_SPELL, 142 }, "Mercader", "Trae objetos raros a la tienda durante un piso" },
			{ { ICON_SPELL, 29 }, "Fuente", "Os cura a todos gratis" },
			{ { ICON_SPELL, 135 }, "Otros iconos: regla especial", "Tócalos para saber cuál es" },
		}, {
			{ { ICON_SPELL, 150 }, "Invocaciones", "Las guardan jefes: mira su icono en el camino" },
			{ { ICON_ORB, 0 }, "Djinni salvaje", "A veces sale uno al ganar un piso" },
			{ { ICON_SPELL, 90 }, "Jefe errante", "Difícil, pero guarda un Djinni que te falta" },
			{ { ICON_SPELL, 118 }, "Ruleta", "Una tirada al día; cambia cada lunes" },
			{ { ICON_ITEM, SHARD_ICON }, "¿Repetido?", "Se convierte en fragmentos" },
		}, {
			{ { ICON_SPELL, 91 }, "Mejora tu equipo", "En la tienda, con la pestaña Mejorar" },
			{ { ICON_SPELL, 164 }, "¿Te falta nivel?", "Toca Otros pisos y repite los anteriores" },
			{ { ICON_SPELL, 199 }, "Reto diario, desde el piso 10", "Un combate con premio cada día" },
			{ { ICON_ITEM, MEDAL_ICON }, "Modo difícil, desde el piso 10", "Medallas, y un Djinni por cada jefe nuevo" },
			{ { ICON_ITEM, 191 }, "Colección, en el diario", "Dice dónde se consigue cada cosa" },
		},
	};
	int i;
	_drawHead(font, &view->tower, CMD_GUIDE, titles[view->page]);
	gsUiWindow(0, HEAD_H, 320, STRIP_Y - HEAD_H);
	for (i = 0; i < HELP_ROWS; ++i) {
		int y = HEAD_H + 4 + i * 28;
		_icon(rows[view->page][i].icon, 11, y + 6, true);
		gsUiText(font, 36, y + 12, GUI_ALIGN_LEFT, COL_GOLD, "%s", gsT(rows[view->page][i].title));
		gsUiText(font, 36, y + 24, GUI_ALIGN_LEFT, COL_TEXT, "%s", gsT(rows[view->page][i].text));
	}
	_drawStrip(font, view, COL_LABEL, "Está en el diario");
}

void gsTowerPageDraw(struct GUIFont* font, const struct GsTowerPageView* view) {
	switch (view->which) {
	case TOWER_PAGE_MAIN:
		_drawTower(font, view);
		break;
	case TOWER_PAGE_PARTS:
		_drawParts(font, view);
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
	case TOWER_PAGE_WHEEL:
		_drawWheel(font, view);
		break;
	case TOWER_PAGE_EVENT:
		_drawEvent(font, view);
		break;
	case TOWER_PAGE_LAP:
		_drawLap(font, view);
		break;
	case TOWER_PAGE_WALK:
		_drawWalk(font, view);
		break;
	case TOWER_PAGE_HELP:
		_drawHelp(font, view);
		break;
	}
}
