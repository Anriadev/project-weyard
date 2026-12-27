/* Panel tactil para la pantalla inferior (proyecto GoldenSun3DS).
 * Aqui solo se lee la memoria del juego; la cambian gs-shortcuts.c, gs-djinn.c, gs-items.c,
 * gs-heal.c y gs-transfer.c.
 * Direcciones: ver docs/RAM_MAP.md.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include "gs-panel.h"

#include <mgba/core/core.h>
#include <mgba/internal/gba/memory.h>
#include <mgba-util/gui/font.h>

#include "ctr-gpu.h"
#include "gs-backups.h"
#include "gs-call.h"
#include "gs-bestiary.h"
#include "gs-chests.h"
#include "gs-classes.h"
#include "gs-djinn.h"
#include "gs-faces.h"
#include "gs-heal.h"
#include "gs-hints.h"
#include "gs-items.h"
#include "gs-lang.h"
#include "gs-map.h"
#include "gs-selector.h"
#include "gs-shortcuts.h"
#include "gs-stats.h"
#include "gs-summons.h"
#include "gs-region.h"
#include "gs-text.h"
#include "gs-tower.h"
#include "gs-towerpage.h"
#include "gs-transfer.h"
#include "gs-ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MEMBERS 8
#define MEMBER_STRIDE 0x14C
#define JOINED_FLAGS 0x40

#define TAB_Y 206
/* La pestaña elegida es ancha y lleva su nombre; las demas, solo el icono */
/* Franja de abajo de las pantallas con detalle, con el boton de volver */
#define STRIP_Y 179
#define STRIP_H 27
#define SHORT_W 67
#define BACKUPS_Y 194 /* boton de la pantalla de titulo */
#define SHORT_X (320 - SHORT_W)
#define DJINN_MAX 20 /* en la torre; en el juego, DJINN_GAME */
#define DJINN_GAME 18
#define DJINN_FLAGS 0x30 /* 20 por elemento */
#define FLAGS 0x60
#define FLAG_BATTLE 0x08
#define FOES 6
#define READY_MAX 16
#define ITEM_SLOTS 15
#define ITEM_IDS 512
#define COINS 0x250

/* Pantallas de un Djinn: fichas en dos columnas, franja con texto y botones */
#define CHIP_W 160
#define CHIP_H 29
#define CHIP_X(I) (((I) & 1) * CHIP_W)
#define CHIP_Y(I) (((I) >> 1) * CHIP_H)
#define CHIPS 10
#define NOTE_Y 148
#define BUTTON_W 106
#define BUTTON_X(I) ((I) * 107)
#define BUTTON_Y 177
#define BUTTON_H 28
#define MORE_X 214

enum {
	OFF_NAME = 0x00,
	NAME_LEN = 14,
	OFF_LEVEL = 0x0F,
	OFF_HP_MAX = 0x34,
	OFF_PP_MAX = 0x36,
	OFF_HP = 0x38,
	OFF_PP = 0x3A,
	OFF_ATTACK = 0x3C,
	OFF_DEFENSE = 0x3E,
	OFF_AGILITY = 0x40,
	OFF_LUCK = 0x42,
	OFF_ELEMENTS = 0x48, /* poder y resistencia (u16) de cada elemento */
	OFF_ITEMS = 0xD8,
	OFF_DJINN_HELD = 0xF8,
	OFF_DJINN_SET = 0x108,
	OFF_EXP = 0x124,
	OFF_CLASS = 0x129,
	OFF_ENEMY_1 = 0x128, /* numero del enemigo: u8 en el primer juego */
	OFF_ENEMY_2 = 0x14A, /* y u16 en el segundo */
	OFF_CURSE = 304,
	OFF_POISON = 305,
	OFF_STUN = 315,
	OFF_SLEEP = 316,
	OFF_DELUSION = 312,
	OFF_SEAL = 317,
	OFF_HAUNT = 320,
};

static const char* const elementNames[4] = { "Venus", "Mercurio", "Marte", "Júpiter" };

static const char* const djinnNames[4][DJINN_MAX] = {
	{ "Flint", "Granite", "Quartz", "Vine", "Sap", "Ground", "Bane", "Echo", "Iron",
	  "Steel", "Mud", "Flower", "Meld", "Petra", "Salt", "Geode", "Mold", "Crystal" },
	{ "Fizz", "Sleet", "Mist", "Spritz", "Hail", "Tonic", "Dew", "Fog", "Sour",
	  "Spring", "Shade", "Chill", "Steam", "Rime", "Gel", "Eddy", "Balm", "Serac" },
	{ "Forge", "Fever", "Corona", "Scorch", "Ember", "Flash", "Torch", "Cannon", "Spark",
	  "Kindle", "Char", "Coal", "Reflux", "Core", "Tinder", "Shine", "Fury", "Fugue" },
	{ "Gust", "Breeze", "Zephyr", "Smog", "Kite", "Squall", "Luff", "Breath", "Blitz",
	  "Ether", "Waft", "Haze", "Wheeze", "Aroma", "Whorl", "Gasp", "Lull", "Gale" },
};

/* Bits de cada objeto: 0-8 numero, 9 equipado, 10 roto, 11-15 cantidad menos uno */

enum Tab { TAB_PARTY, TAB_DJINN, TAB_ITEMS, TAB_MAP, TAB_GUIDE, TAB_GAME, TAB_MAX };

struct Member {
	int id;
	char name[NAME_LEN * 2 + 1];
	unsigned level;
	int hp, hpMax, pp, ppMax;
	unsigned attack, defense, agility, luck;
	u32 exp;
	u16 items[ITEM_SLOTS];
	u32 held[4], set[4]; /* un bit por Djinn */
	unsigned class;
	unsigned status; /* un bit por estado, en el orden de statusNames */
};

/* El Djinn elegido en la pestaña Djinn */
struct DjinnView {
	int index; /* -1: ninguno */
	int owner; /* puesto en el grupo */
	int state;
	int partner; /* puesto de aquel con quien se cambia; -1 si aun no se ha elegido */
	int page;
	int note;
	u8 give; /* un bit por puesto: se le puede dar sin recibir otro */
	bool busy;
	/* El cambio que se esta mirando antes de hacerlo */
	bool planned;
	bool known;
	int target; /* puesto; -1: activarlo o ponerlo en espera */
	int otherElement, otherIndex; /* lo que se recibe; -1: nada */
	struct GsStats before[2], after[2];
};

/* Un Djinn que aun no se tiene, o la lista de invocaciones */
struct ExtraView {
	int lost; /* -1: ninguno */
	bool hint;
	bool summoning;
	int page;
	int count;
	u8 standby[4];
	struct GsSummon summons[GS_SUMMONS_MAX];
};

/* Los Djinn que quedan por encontrar en este juego */
struct LostView {
	bool open;
	u8 page;
	u8 count, total;
	u8 here; /* los primeros, que son los del lugar en el que se esta */
	u8 list[GS_WHERE_MAX]; /* puesto en gsHintOrder */
};

/* Los enemigos usan la misma ficha que los personajes */
struct Foe {
	char name[NAME_LEN * 2 + 1];
	int hp, hpMax;
	unsigned status;
	u8 weak; /* un bit por elemento: el que menos resiste */
	bool known; /* con ficha en el bestiario */
	u16 enemy; /* su numero en el juego */
};

/* Lo que sale en la pestaña Grupo durante un combate */
struct BattleView {
	bool open;
	int count;
	struct Foe foes[FOES];
	u8 set[4], standby[4], recovering[4]; /* Djinn del grupo */
	int ready;
	struct GsSummon summons[READY_MAX]; /* las mas fuertes, primero */
};

/* Guia de clases de un personaje */
struct ClassView {
	bool open;
	int page;
	int picked; /* puesto en la lista; -1: la lista */
	int count;
	unsigned item; /* el que le cambia la clase, si lleva alguno */
	struct GsClassOption options[GS_CLASS_OPTIONS];
	bool near[GS_CLASS_OPTIONS]; /* hay Djinn de sobra para tenerla */
	int nearCount;
};

/* A quien se cura, y con que */
struct HealView {
	bool open;
	struct GsHealing with;
	int owner; /* puesto en el grupo */
	int kind; /* enum GsHealKind */
	int cost;
	int note;
	u8 needs; /* un bit por puesto */
	bool all;
	bool cast; /* tambien se puede lanzar en el campo... */
	bool castable; /* ...y ahora mismo */
	bool busy;
};

/* El objeto elegido en la pestaña Objetos */
struct ItemView {
	int slot; /* -1: ninguno */
	int owner; /* puesto en el grupo */
	int partner; /* puesto de aquel con quien se cambia; -1 si aun no se ha elegido */
	int page;
	int amount;
	int note;
	u8 give[MEMBERS]; /* enum GsItemsGive por puesto */
	u8 most[MEMBERS]; /* cuantos se le pueden dar */
	u8 wearers; /* un bit por puesto: lo puede equipar */
	u16 item;
	bool sure;
	bool busy;
	int heal; /* enum GsHealKind */
	bool comparing;
	bool drops; /* algun enemigo derrotado lo suelta */
	u8 compare[MEMBERS]; /* enum GsItemsCompare por puesto, si lo puede equipar */
	struct GsStats before[MEMBERS], after[MEMBERS];
};

/* Lo conseguido de cada cosa, para la pestaña Guía */
struct GuideView {
	bool open;
	s16 foes;
	s16 chests, chestsTotal;
	s16 summons, summonsTotal;
};

/* Lo que ensena la pestaña abierta; lo demas queda a cero */
struct Views {
	struct GsSpellsView spells;
	struct GsQuickView quick;
	struct DjinnView djinn;
	struct ExtraView extra;
	struct ItemView item;
	struct HealView heal;
	struct GsBackupsView backups;
	struct BattleView battle;
	struct ClassView classes;
	struct GsFavoritesView favorites;
	struct GsChestsView chests;
	struct GsBestiaryView bestiary;
	struct LostView lost;
	struct GuideView guide;
	struct GsTowerPageView tower;
};

struct DjinnRef {
	u8 element;
	u8 index;
};

static bool ready = false;
static const char* gameTitle = NULL;
static u32 membersBase;
static u32 sceneOffset;
static int djinnPerElement;
static enum Tab tab = TAB_PARTY;
static u32 foesBase;
static int beaten = 0; /* veces seguidas que se ha visto a todos los enemigos derrotados */
static bool fighting = false;
static bool partyShown = false; /* en combate, el grupo en vez de los enemigos */
static enum Tab tabBefore; /* la que habia al empezar el combate */
static int selected = -1;
static int element = -1;
static int djinn = -1; /* numero del elegido dentro de su elemento */
static int partner = -1; /* personaje con quien se cambia */
static int partnerPage = 0;
static struct {
	bool open;
	int target; /* personaje; -1: activarlo o ponerlo en espera */
	int otherElement, otherIndex;
} plan;
static int lost = -1; /* Djinn sin encontrar que se ha tocado */
static bool hinted;
static bool listing; /* la lista de los que faltan */
static int listPage;
static bool summoning;
static int backTab = -1; /* pestaña a la que se vuelve desde una lista abierta en otra */
static int summonPage;
static bool healing;
static bool classing; /* se ve la guia de clases del personaje elegido */
static int classPage; /* -1: la de la clase actual */
static int classPicked = -1;
static int classMember = -1; /* de quien es la lista ya calculada */
static struct GsHealing healWith;
static bool comparing;
static unsigned classNames; /* mensaje con el nombre de la clase 0; 0 si no se conoce */
static int bag = -1; /* personaje cuyos objetos se ven */
static int picked = -1; /* hueco del objeto elegido */
static unsigned pickedId;
static int amount = 1;
static bool sure; /* ya se aviso de que luego no se puede quitar */
static int taker = -1; /* personaje con quien se cambia el objeto */
static int takerPage = 0;
static unsigned itemNames; /* mensaje con el nombre del objeto 0; 0 si no se conoce */
static const struct GsRegionTexts* texts; /* NULL si no se conoce esta version */
static unsigned itemTexts; /* lo mismo de las descripciones */
static unsigned spellTexts;
static char itemCache[ITEM_IDS][24];
static bool wasTouching = false;
static int place = -1; /* en la pestaña Mapa, donde esta el grupo */
static bool chestsLeft = false; /* el boton de los cofres, al otro lado para no tapar al grupo */
static int turn; /* que estado toca enseñar, de los que tienen varios */

bool gsPanelInit(void) {
	ready = gsUiInit();
	return ready;
}

void gsPanelDeinit(void) {
	gsTextDeinit();
	gsMapDeinit();
	gsSlotsDeinit();
	gsUiDeinit();
	ready = false;
}


/* Cierra las paginas abiertas dentro de una pestaña */
static void _closePages(void) {
	selected = -1;
	element = -1;
	djinn = -1;
	partner = -1;
	picked = -1;
	taker = -1;
	lost = -1;
	plan.open = false;
	summoning = false;
	listing = false;
	backTab = -1;
	healing = false;
	classing = false;
	classPicked = -1;
	comparing = false;
	partyShown = false;
	gsBackupsShow(false);
	gsSlotsShow(SLOTS_CLOSED);
	gsChestsShow(false);
	gsBestiaryShow(false);
	/* Dentro de la torre, la Guia es la torre */
	gsTowerPageShow(true);
}

/* De vuelta a donde se abrio la lista */
static void _leaveList(void) {
	summoning = false;
	listing = false;
	if (backTab >= 0) {
		tab = backTab;
		backTab = -1;
	}
}

/* El guardado del primer juego, que esta al lado de su ROM con otra terminacion */
static void _readFirstSave(bool spanish) {
	const char* rom = gsSelectorPath(1, spanish);
	size_t length = strlen(rom);
	if (length < 4) {
		return;
	}
	char* path = strdup(rom);
	u8* save = malloc(0x10000);
	if (path && save) {
		strcpy(&path[length - 4], ".sav");
		FILE* f = fopen(path, "rb");
		if (f) {
			gsTransferRead(save, fread(save, 1, 0x10000, f));
			fclose(f);
		}
	}
	free(path);
	free(save);
}

bool gsPanelLoadGame(struct mCore* core) {
	const char* previous = gameTitle;
	unsigned placeNames = 0;
	gameTitle = NULL;
	itemNames = 0;
	classNames = 0;
	gsTextDeinit();
	/* No reaccionar al toque que ya hubiera al abrir el juego */
	wasTouching = true;
	if (core->platform(core) != mPLATFORM_GBA) {
		return false;
	}
	/* Codigo de juego de la cabecera; la cuarta letra es el idioma */
	char code[4] = { 0 };
	int i;
	for (i = 0; i < 3; ++i) {
		code[i] = core->rawRead8(core, 0x080000AC + i, -1);
	}
	if (!strcmp(code, "AGS")) {
		gameTitle = "Golden Sun";
		membersBase = 0x500;
		foesBase = 0x30878;
		sceneOffset = 0x408;
		djinnPerElement = 7;
	} else if (!strcmp(code, "AGF")) {
		gameTitle = "Golden Sun 2";
		membersBase = 0x520;
		foesBase = 0x308C8;
		sceneOffset = 0x428;
		djinnPerElement = DJINN_GAME;
	}
	size_t romSize = 0;
	const u8* rom = core->getMemoryBlock(core, GBA_REGION_ROM0, &romSize);
	if (gameTitle && rom) {
		/* El mismo juego en otro idioma cuenta como otro: los nombres guardados ya no valen */
		static char letter = 0;
		if (rom[0xAF] != letter) {
			letter = rom[0xAF];
			previous = NULL;
		}
		/* Y la torre, otro mas */
		static bool tower = false;
		if (gsTowerOpened() != tower) {
			tower = !tower;
			previous = NULL;
		}
		gsLangSet(letter);
	}
	/* La posicion de los textos solo se conoce en las versiones inglesa y española */
	texts = gameTitle && gsTextInit(rom, romSize) ? gsRegionTexts(rom, membersBase == 0x520 ? 2 : 1) : NULL;
	if (texts) {
		itemNames = texts->items;
		itemTexts = texts->itemTexts;
		spellTexts = texts->spellTexts;
		classNames = texts->classes;
		placeNames = texts->places;
	}
	gsShortcutsLoadGame(core, !gameTitle ? 0 : membersBase == 0x520 ? 2 : 1, texts ? texts->spells : 0, rom, romSize, gameTitle == previous);
	gsDjinnLoadGame(!gameTitle ? 0 : membersBase == 0x520 ? 2 : 1, rom, romSize);
	gsItemsLoadGame(!gameTitle ? 0 : membersBase == 0x520 ? 2 : 1, rom, romSize);
	gsHealLoadGame(!gameTitle ? 0 : membersBase == 0x520 ? 2 : 1, rom, romSize);
	gsClassesLoadGame(!gameTitle ? 0 : membersBase == 0x520 ? 2 : 1, rom, romSize);
	classMember = -1;
	gsChestsLoadGame(!gameTitle ? 0 : membersBase == 0x520 ? 2 : 1, placeNames, itemNames);
	gsBestiaryLoadGame(!gameTitle ? 0 : membersBase == 0x520 ? 2 : 1, rom, romSize, texts);
	gsSummonsLoadGame(!gameTitle ? 0 : membersBase == 0x520 ? 2 : 1, rom, romSize);
	gsTransferLoadGame(!gameTitle ? 0 : membersBase == 0x520 ? 2 : 1, (u8*) rom, romSize);
	gsTowerLoadGame(!gameTitle ? 0 : membersBase == 0x520 ? 2 : 1, (u8*) rom, romSize);
	gsSpellsReload(!gameTitle ? 0 : membersBase == 0x520 ? 2 : 1, rom, romSize);
	gsTowerPageLoadGame(itemNames, itemTexts, spellTexts);
	if (gameTitle && membersBase == 0x520 && !gsTowerOpened()) {
		/* Las partidas valen de un idioma a otro: primero la del mismo */
		bool spanish = gsRegion(rom) == 1;
		_readFirstSave(spanish);
		_readFirstSave(!spanish);
	}
	if (gameTitle) {
		int game = membersBase == 0x520 ? 2 : 1;
		gsMapLoadGame(core, game, placeNames, gameTitle == previous);
		if (gameTitle != previous) {
			gsUiLoadGame(game, rom, romSize, false);
		}
	}
	/* Al volver de la pausa se conserva lo que se estaba viendo */
	if (gameTitle != previous) {
		tab = TAB_PARTY;
		fighting = false;
		beaten = 0;
		bag = -1;
		_closePages();
		memset(itemCache, 0, sizeof(itemCache));
	}
	return gameTitle != NULL;
}

static unsigned _u16(const u8* p) {
	return p[0] | (p[1] << 8);
}

static u32 _u32(const u8* p) {
	return _u16(p) | ((u32) _u16(p + 2) << 16);
}

/* De lo mas grave a lo menos */
static const char* const statusNames[] = {
	"Caído", "Veneno mortal", "Envenenado", "Maldito", "Embrujado", "Aturdido", "Dormido", "Cegado", "Sellado",
};
#define STATUS_COUNT 9

static unsigned _status(const u8* p, int hp) {
	return (hp <= 0) | (p[OFF_POISON] == 2) << 1 | (p[OFF_POISON] == 1) << 2 | !!p[OFF_CURSE] << 3 | !!p[OFF_HAUNT] << 4 |
		!!p[OFF_STUN] << 5 | !!p[OFF_SLEEP] << 6 | !!p[OFF_DELUSION] << 7 | !!p[OFF_SEAL] << 8;
}

/* Si tiene varios, se van turnando. NULL si esta bien. */
static const char* _statusName(unsigned status, int turn) {
	int i;
	if (!status) {
		return NULL;
	}
	turn %= __builtin_popcount(status);
	for (i = 0; i < STATUS_COUNT; ++i) {
		if ((status >> i & 1) && !turn--) {
			return statusNames[i];
		}
	}
	return NULL;
}

static void _readMember(const u8* p, struct Member* m) {
	int i;
	gsTextName(&p[OFF_NAME], NAME_LEN, m->name, sizeof(m->name));
	m->level = p[OFF_LEVEL];
	m->hpMax = (s16) _u16(p + OFF_HP_MAX);
	m->ppMax = (s16) _u16(p + OFF_PP_MAX);
	m->hp = (s16) _u16(p + OFF_HP);
	m->pp = (s16) _u16(p + OFF_PP);
	m->attack = _u16(p + OFF_ATTACK);
	m->defense = _u16(p + OFF_DEFENSE);
	m->agility = _u16(p + OFF_AGILITY);
	m->luck = p[OFF_LUCK];
	m->exp = _u32(p + OFF_EXP);
	m->class = p[OFF_CLASS];
	m->status = _status(p, m->hp);
	for (i = 0; i < ITEM_SLOTS; ++i) {
		m->items[i] = _u16(p + OFF_ITEMS + i * 2);
	}
	/* Los bits que sobran son Djinn de reserva que no aparecen en la partida */
	const u32 mask = (1 << djinnPerElement) - 1;
	for (i = 0; i < 4; ++i) {
		m->held[i] = _u32(p + OFF_DJINN_HELD + i * 4) & mask;
		m->set[i] = _u32(p + OFF_DJINN_SET + i * 4) & m->held[i];
	}
}


static void _face(struct GUIFont* font, const struct Member* m, int x, int y, int side) {
	gsRect(x - 1, y - 1, side + 2, side + 2, COL_BLACK);
	gsUiFace(font, m->id, x, y, side);
}

#define DJINN_SPELLS 300 /* numero del primer Djinn entre las Psinergias */

/* El que le da la ROM; si no se conoce la version, el de la inglesa */
static const char* _djinnName(int element, int index) {
	return itemNames ? gsSpellsName(DJINN_SPELLS + element * 20 + index) : djinnNames[element][index];
}

/* Descripcion del propio juego; vacia si no tiene o no se conoce esta version */
static bool _describe(unsigned message, char* out, size_t size) {
	if (!itemNames || !gsTextRead(message, out, size) || out[0] == '?') {
		out[0] = '\0';
	}
	return out[0];
}

/* Hasta cuatro personajes, fichas a lo ancho; si son mas, dos columnas */
#define CARD_H 51
static void _cardPos(int slot, int count, int* x, int* y, int* w) {
	if (count > 4) {
		*w = 160;
		*x = (slot & 1) * 160;
		slot >>= 1;
	} else {
		*w = 320;
		*x = 0;
	}
	*y = slot * CARD_H;
}

static void _gauge(struct GUIFont* font, const char* label, int value, int max, int left, int right, int y) {
	gsUiText(font, left, y, GUI_ALIGN_LEFT, COL_LABEL, "%s", label);
	gsUiText(font, right, y, GUI_ALIGN_RIGHT, max && value * 4 <= max ? COL_BAD : COL_TEXT, "%i/%i", value, max);
	gsUiBar(left, y, right - left, value, max);
}

/* link: con la flecha de lo que se puede abrir */
static void _drawCardBody(struct GUIFont* font, const struct Member* m, int x, int y, int w, bool link) {
	int left = x + 50;
	int right = x + (w == 320 ? 208 : w > 160 ? 170 : 150);
	int top = link && w == 160 ? right - 12 : right;
	_face(font, m, x + 10, y + 10, GS_FACE_SIDE);
	gsUiText(font, left, y + 15, GUI_ALIGN_LEFT, COL_TEXT, "%s", m->name);
	const char* status = _statusName(m->status, turn);
	bool both = !status;
	if (status && w > 160) {
		const char* name = gsT(status);
		both = left + gsUiWidth(font, m->name, strlen(m->name)) + 6 + gsUiWidth(font, name, strlen(name)) <= right - 44;
	}
	if (both) {
		gsUiText(font, top, y + 15, GUI_ALIGN_RIGHT, COL_TEXT, "Nv %u", m->level);
	}
	if (status) {
		gsUiText(font, both ? right - 44 : top, y + 15, GUI_ALIGN_RIGHT, COL_BAD, "%s", status);
	}
	if (link) {
		gsUiArrow(x + (w == 160 ? 143 : 304), w == 160 ? y + 7 : y + CARD_H / 2 - 4, true);
	}
	_gauge(font, "PV", m->hp, m->hpMax, left, right, y + 28);
	_gauge(font, "PP", m->pp, m->ppMax, left, right, y + 42);
}

static void _drawCard(struct GUIFont* font, const struct Member* m, int x, int y, int w, bool link) {
	int i;
	gsUiWindow(x, y, w, CARD_H);
	_drawCardBody(font, m, x, y, w, link);
	if (w == 160) {
		return;
	}
	int side = w == 320 ? 0 : 38;
	gsUiGroove(x + 219 - side, y + 6, CARD_H - 12);
	for (i = 0; i < 4; ++i) {
		int cx = x + (side ? 191 : 230) + (i & 1) * 36;
		int cy = y + 11 + (i >> 1) * 19;
		gsUiOrb(i, ORB_FULL, cx, cy);
		gsUiText(font, cx + 15, cy + 9, GUI_ALIGN_LEFT, COL_TEXT, "%i", __builtin_popcount(m->held[i]));
	}
}

static void _drawParty(struct GUIFont* font, const struct Member* m, int count) {
	int i, x, y, w;
	for (i = 0; i < count; ++i) {
		_cardPos(i, count, &x, &y, &w);
		_drawCard(font, &m[i], x, y, w, true);
	}
}

static void _drawBack(struct GUIFont* font) {
	gsUiBack(font, SHORT_X, STRIP_Y, SHORT_W, STRIP_H);
}

/* Vacio si no se conoce o, como en el prologo del primero, no tiene nombre */
static void _className(unsigned class, char* out, size_t size) {
	if (!classNames || !class || !gsTextRead(classNames + class, out, size) || out[0] == '?') {
		out[0] = '\0';
	}
}

#define SIDE_W 28 /* flechas a los lados del personaje */
#define CLASS_X 211 /* boton con el nombre de la clase */

/* Tarjeta, datos y, debajo, sus Psinergias */
static void _drawDetail(struct GUIFont* font, const struct Member* m, bool many, const struct GsSpellsView* spells) {
	static const char* const labels[5] = { "Ataque", "Defensa", "Agilidad", "Suerte", "Exp" };
	const unsigned values[5] = { m->attack, m->defense, m->agility, m->luck, m->exp };
	char class[20] = "";
	int i;
	if (many) {
		/* A los lados, los demas del grupo */
		for (i = 0; i < 2; ++i) {
			gsUiPanel(i * (320 - SIDE_W), 0, SIDE_W, CARD_H, BTN_ON);
			gsUiArrow(i * (320 - SIDE_W) + SIDE_W / 2 - 3, CARD_H / 2 - 4, i);
		}
		_drawCard(font, m, SIDE_W, 0, 320 - SIDE_W * 2, false);
	} else {
		_drawCard(font, m, 0, 0, 320, false);
	}
	gsUiWindow(0, CARD_H, 320, 38);
	for (i = 0; i < 5; ++i) {
		int x = 10 + i % 3 * 104;
		int y = CARD_H + 16 + i / 3 * 14;
		gsUiText(font, x, y, GUI_ALIGN_LEFT, COL_LABEL, "%s", labels[i]);
		gsUiText(font, x + 90, y, GUI_ALIGN_RIGHT, COL_TEXT, "%u", values[i]);
	}
	_className(m->class, class, sizeof(class));
	if (class[0]) {
		/* Abre la guia de clases */
		gsUiPanel(CLASS_X, CARD_H + 18, 320 - CLASS_X - 6, 17, BTN_ON);
		gsUiArrow(302, CARD_H + 22, true);
		gsUiText(font, (CLASS_X + 302) / 2, CARD_H + 30, GUI_ALIGN_HCENTER, COL_TEXT, "%s", class);
	}
	gsSpellsDraw(font, spells);
	_drawBack(font);
}

/* Una fila por elemento */
#define ELEMENT_H 44
#define SUMMON_X 186 /* boton de las invocaciones */
#define ELEMENT_ROWS (djinnPerElement > DJINN_GAME ? 10 : 9)
#define ELEMENT_ROW_H (djinnPerElement > DJINN_GAME ? 14 : 16)
#define LIST_HEAD 31 /* alto de la ventana con el titulo de una lista */
#define ELEMENT_ROW_Y (LIST_HEAD + 2)
static int _elementY(int i) {
	return i * ELEMENT_H;
}

#define CLASS_ROWS 7
#define CLASS_ROW_H 20
#define CLASS_HEAD 60

/* Titulo de una lista y la ventana donde va */
static void _drawHead(struct GUIFont* font, const char* title) {
	gsUiWindow(0, 0, 320, LIST_HEAD);
	gsUiTitle(font, 12, 20, GUI_ALIGN_LEFT, COL_TEXT, title);
	gsUiWindow(0, LIST_HEAD, 320, STRIP_Y - LIST_HEAD);
}

#define DJINN_X 56
static void _drawElements(struct GUIFont* font, const struct Member* m, int count) {
	u32 held[4] = { 0 };
	u32 set[4] = { 0 };
	int i, j;
	int step = djinnPerElement > DJINN_GAME ? 13 : djinnPerElement > 9 ? 14 : 24;
	for (i = 0; i < 4; ++i) {
		for (j = 0; j < count; ++j) {
			held[i] |= m[j].held[i];
			set[i] |= m[j].set[i];
		}
		int y = _elementY(i);
		gsUiPanel(0, y, 320, ELEMENT_H, BTN_ON);
		/* Su Djinni, en sombra hasta tener alguno */
		gsBestiaryDjinni(i, 6, y + 3, 44, ELEMENT_H - 6, !held[i]);
		gsUiTitle(font, DJINN_X, y + 19, GUI_ALIGN_LEFT, COL_TEXT, elementNames[i]);
		gsUiArrow(303, y + 9, true);
		gsUiText(font, 212, y + 17, GUI_ALIGN_RIGHT, COL_TEXT, "%i activos", __builtin_popcount(set[i]));
		gsUiText(font, 296, y + 17, GUI_ALIGN_RIGHT, COL_TEXT, "%i / %i", __builtin_popcount(held[i]), djinnPerElement);
		for (j = 0; j < djinnPerElement; ++j) {
			u32 bit = 1 << j;
			gsUiOrb(i, set[i] & bit ? ORB_FULL : held[i] & bit ? ORB_RING : ORB_NONE, DJINN_X + j * step, y + 26);
		}
	}
	int left = gsTowerOpened() ? 0 : 160;
	if (left) {
		gsUiIconButton(font, 0, 4 * ELEMENT_H, left, STRIP_Y + STRIP_H - 4 * ELEMENT_H, BTN_ON, CMD_DJINN, "Djinn que faltan");
	}
	gsUiIconButton(font, left, 4 * ELEMENT_H, 320 - left, STRIP_Y + STRIP_H - 4 * ELEMENT_H, BTN_ON, CMD_SUMMON, "Invocaciones");
}

static void _drawCost(struct GUIFont* font, const u8 cost[4], int right, int y, u32 color) {
	int i;
	for (i = 3; i >= 0; --i) {
		if (cost[i]) {
			gsUiText(font, right, y, GUI_ALIGN_RIGHT, color, "%i", cost[i]);
			gsUiOrb(i, ORB_FULL, right - 20, y - 9);
			right -= 25;
		}
	}
}

static void _readClasses(const struct Member* m, int count, int shown, struct ClassView* view) {
	static struct GsClassOption options[GS_CLASS_OPTIONS];
	static int optionCount;
	static unsigned optionItem;
	int owned[4] = { 0 };
	int all = 0;
	int i, j;
	view->item = gsClassesItem(m[shown].items, ITEM_SLOTS);
	if (classMember != m[shown].id || optionItem != view->item) {
		classMember = m[shown].id;
		optionItem = view->item;
		optionCount = gsClassesList(classMember, optionItem, options);
	}
	view->open = true;
	view->count = optionCount;
	view->picked = classPicked < optionCount ? classPicked : -1;
	memcpy(view->options, options, sizeof(options));
	for (i = 0; i < count; ++i) {
		for (j = 0; j < 4; ++j) {
			owned[j] += __builtin_popcount(m[i].held[j]);
		}
	}
	for (j = 0; j < 4; ++j) {
		all += owned[j];
	}
	for (i = 0; i < optionCount; ++i) {
		/* Los Djinn se reparten por igual: a cada uno le toca su parte */
		int room = (all + count - 1) / count;
		view->near[i] = true;
		for (j = 0; j < 4; ++j) {
			room -= options[i].djinn[j];
			view->near[i] = view->near[i] && owned[j] >= options[i].djinn[j];
		}
		view->near[i] = view->near[i] && room >= 0;
		view->nearCount += view->near[i];
		if (classPage < 0 && options[i].id == m[shown].class) {
			classPage = i / CLASS_ROWS;
		}
	}
	if (classPage < 0 || classPage * CLASS_ROWS >= optionCount) {
		classPage = 0;
	}
	view->page = classPage;
}

static void _drawNeeds(struct GUIFont* font, const u8 djinn[4], int y, u32 color) {
	if (djinn[0] | djinn[1] | djinn[2] | djinn[3]) {
		_drawCost(font, djinn, 308, y, color);
	} else {
		gsUiText(font, 308, y, GUI_ALIGN_RIGHT, color, "Sin Djinn");
	}
}

/* Una clase: que hace falta, como deja las estadisticas y que Psinergias da */
static void _drawClass(struct GUIFont* font, const struct Member* m, const struct ClassView* view) {
	const struct GsClassOption* option = &view->options[view->picked];
	static const char* const names[RATE_MAX] = { "PV", "PP", "Ataque", "Defensa", "Agilidad", "Suerte" };
	struct GsClass class, now;
	char name[24];
	int i;
	gsClassesRead(option->id, &class);
	gsClassesRead(m->class, &now);
	_className(option->id, name, sizeof(name));
	gsUiWindow(0, 0, 320, CLASS_HEAD);
	gsUiTitle(font, 10, 20, GUI_ALIGN_LEFT, COL_TEXT, name);
	_drawNeeds(font, option->djinn, 18, COL_TEXT);
	for (i = 0; i < RATE_MAX; ++i) {
		int x = 10 + i % 3 * 104;
		int y = 38 + i / 3 * 14;
		int change = class.rates[i] - now.rates[i];
		gsUiText(font, x, y, GUI_ALIGN_LEFT, COL_LABEL, "%s", names[i]);
		gsUiText(font, x + 90, y, GUI_ALIGN_RIGHT, change > 0 ? COL_GOOD : change < 0 ? COL_BAD : COL_TEXT, "%i%%", class.rates[i] * 10);
	}
	gsUiWindow(0, CLASS_HEAD, 320, STRIP_Y - CLASS_HEAD);
	gsUiGroove(159, CLASS_HEAD + 7, STRIP_Y - CLASS_HEAD - 14);
	for (i = 0; i < class.spellCount; ++i) {
		int x = 10 + i / 8 * 156;
		int y = CLASS_HEAD + 17 + i % 8 * 13;
		u32 color = class.spells[i].level <= m->level ? COL_TEXT : COL_OFF;
		gsUiOrb(gsSpellsElement(class.spells[i].id), ORB_FULL, x, y - 9);
		gsUiText(font, x + 14, y, GUI_ALIGN_LEFT, color, "%s", gsSpellsName(class.spells[i].id));
		gsUiText(font, x + 142, y, GUI_ALIGN_RIGHT, color, "Nv %u", class.spells[i].level);
	}
	bool current = option->id == m->class;
	gsUiNote(font, STRIP_Y, SHORT_X, current ? COL_GOLD : COL_TEXT, current ? "Es la que tiene ahora" : view->near[view->picked] ? "Pon activos esos Djinn" : "Aún te faltan Djinn");
	_drawBack(font);
}

/* Todas las que puede tener: dorada, la actual; apagadas, las que piden Djinn que aun no hay */
static void _drawClasses(struct GUIFont* font, const struct Member* m, const struct ClassView* view) {
	int pages = (view->count + CLASS_ROWS - 1) / CLASS_ROWS;
	char text[48];
	int i;
	snprintf(text, sizeof(text), gsT("Clases de %s"), m->name);
	_drawHead(font, text);
	for (i = 0; i < CLASS_ROWS && view->page * CLASS_ROWS + i < view->count; ++i) {
		int at = view->page * CLASS_ROWS + i;
		const struct GsClassOption* option = &view->options[at];
		int y = LIST_HEAD + 16 + i * CLASS_ROW_H;
		bool current = option->id == m->class;
		u32 color = current ? COL_GOLD : view->near[at] ? COL_TEXT : COL_OFF;
		_className(option->id, text, sizeof(text));
		gsUiText(font, 10, y, GUI_ALIGN_LEFT, color, "%s", text);
		if (current) {
			gsUiText(font, 150, y, GUI_ALIGN_LEFT, COL_LABEL, "Ahora");
		}
		_drawNeeds(font, option->djinn, y, color);
		if (i) {
			gsUiLine(8, y - 14, 304);
		}
	}
	if (view->item) {
		snprintf(text, sizeof(text), "%s", gsT("La da el objeto que lleva"));
	} else {
		snprintf(text, sizeof(text), gsT("%i de %i a tu alcance"), view->nearCount, view->count);
	}
	gsUiText(font, 308, 20, GUI_ALIGN_RIGHT, COL_GOLD, "%s", text);
	gsUiNote(font, STRIP_Y, pages > 1 ? SUMMON_X : SHORT_X, COL_TEXT, "Toca una para ver sus datos");
	if (pages > 1) {
		snprintf(text, sizeof(text), gsT("Más %i/%i"), view->page + 1, pages);
		gsUiButton(font, SUMMON_X, STRIP_Y, SHORT_X - SUMMON_X, STRIP_H, BTN_ON, text);
	}
	_drawBack(font);
}

static void _touchClasses(int x, int y, const struct ClassView* view) {
	if (y >= STRIP_Y) {
		if (x >= SHORT_X && view->picked >= 0) {
			classPicked = -1;
		} else if (x >= SHORT_X) {
			classing = false;
		} else if (x >= SUMMON_X && view->picked < 0 && view->count > CLASS_ROWS) {
			classPage = (view->page + 1) % ((view->count + CLASS_ROWS - 1) / CLASS_ROWS);
		}
	} else if (view->picked < 0 && y >= LIST_HEAD + 2) {
		int row = (y - LIST_HEAD - 2) / CLASS_ROW_H;
		if (row < CLASS_ROWS && view->page * CLASS_ROWS + row < view->count) {
			classPicked = view->page * CLASS_ROWS + row;
		}
	}
}

/* Las invocaciones que hay, y las que se pueden usar con los Djinn que ahora estan en espera */
#define SUMMON_ROWS 8
static void _drawSummons(struct GUIFont* font, const struct ExtraView* view) {
	int pages = (view->count + SUMMON_ROWS * 2 - 1) / (SUMMON_ROWS * 2);
	int first = view->page * SUMMON_ROWS * 2;
	int i;
	int owned = 0;
	_drawHead(font, "Invocaciones");
	for (i = 0; i < view->count; ++i) {
		owned += view->summons[i].owned;
	}
	if (membersBase == 0x520) {
		gsUiText(font, 308, 20, GUI_ALIGN_RIGHT, COL_GOLD, "%i / %i", owned, view->count);
	}
	gsUiGroove(159, LIST_HEAD + 7, STRIP_Y - LIST_HEAD - 14);
	for (i = 0; i < SUMMON_ROWS * 2 && first + i < view->count; ++i) {
		const struct GsSummon* summon = &view->summons[first + i];
		int x = 10 + i / SUMMON_ROWS * 156;
		int y = LIST_HEAD + 15 + i % SUMMON_ROWS * 18;
		u32 color = summon->ready ? COL_GOLD : summon->owned ? COL_TEXT : COL_OFF;
		if (!summon->owned) {
			int floor = gsTowerOpened() ? gsTowerTeacher(summon->id) : 0;
			if (floor) {
				/* El jefe que la guarda */
				gsUiSpell(gsSpellsIcon(summon->spell), x - 2, y - 12, false);
				gsUiText(font, x + 18, y, GUI_ALIGN_LEFT, color, "Jefe del piso %i", floor);
			} else {
				gsUiText(font, x + 18, y, GUI_ALIGN_LEFT, color, "- - -");
			}
			continue;
		}
		gsUiSpell(gsSpellsIcon(summon->spell), x - 2, y - 12, true);
		gsUiText(font, x + 18, y, GUI_ALIGN_LEFT, color, "%s", gsSpellsName(summon->spell));
		_drawCost(font, summon->cost, x + 142, y, color);
	}
	if (!view->count) {
		gsUiText(font, 160, 90, GUI_ALIGN_HCENTER, COL_TEXT, "En esta versión del juego no se conocen");
	}
	gsUiWindow(0, STRIP_Y, pages > 1 ? SUMMON_X : SHORT_X, STRIP_H);
	gsUiText(font, 10, STRIP_Y + 17, GUI_ALIGN_LEFT, COL_LABEL, "En espera");
	for (i = 0; i < 4; ++i) {
		gsUiOrb(i, ORB_RING, 70 + i * 28, STRIP_Y + 8);
		gsUiText(font, 84 + i * 28, STRIP_Y + 17, GUI_ALIGN_LEFT, COL_TEXT, "%i", view->standby[i]);
	}
	if (pages > 1) {
		char more[16];
		snprintf(more, sizeof(more), gsT("Más %i/%i"), view->page + 1, pages);
		gsUiButton(font, SUMMON_X, STRIP_Y, SHORT_X - SUMMON_X, STRIP_H, BTN_ON, more);
	}
	_drawBack(font);
}

static void _readExtra(const u8* ram, const struct Member* m, int count, struct ExtraView* view) {
	int i;
	view->lost = lost;
	view->hint = hinted;
	view->summoning = summoning;
	if (summoning) {
		view->count = gsSummonsRead(ram, view->summons, view->standby);
		if (summonPage * SUMMON_ROWS * 2 >= view->count) {
			summonPage = 0;
		}
		view->page = summonPage;
	}
	for (i = 0; lost >= 0 && i < count; ++i) {
		if (m[i].held[element] & (1 << lost)) {
			/* Ya aparecio */
			lost = view->lost = -1;
			if (listing) {
				element = -1;
			}
		}
	}
}

#define LOST_ROWS 8
#define LOST_H 18
#define PLACE_WORLD_MAP 2

static void _readLost(const u8* ram, const struct Member* m, int count, struct LostView* view) {
	int total, round, i, j;
	const struct GsWhere* where = gsHintOrder(membersBase == 0x520 ? 2 : 1, &total);
	u8 spot = place == -2 ? PLACE_WORLD_MAP : place > 0 ? place : 0;
	view->open = listing && (tab == TAB_DJINN || tab == TAB_GUIDE);
	view->total = total;
	for (round = 0; round < 2; ++round) {
		for (i = 0; i < total; ++i) {
			int flag = DJINN_FLAGS + where[i].element * 20 + where[i].index;
			bool found = ram[JOINED_FLAGS + (flag >> 3)] >> (flag & 7) & 1;
			for (j = 0; j < count; ++j) {
				found = found || m[j].held[where[i].element] >> where[i].index & 1;
			}
			bool here = spot && memchr(where[i].places, spot, sizeof(where[i].places));
			if (!found && here == !round) {
				view->list[view->count++] = i;
				view->here += here;
			}
		}
	}
	if (listPage * LOST_ROWS >= view->count) {
		listPage = 0;
	}
	view->page = listPage;
}

static void _drawLostList(struct GUIFont* font, const struct LostView* view) {
	int game = membersBase == 0x520 ? 2 : 1;
	int pages = (view->count + LOST_ROWS - 1) / LOST_ROWS;
	int total, i;
	const struct GsWhere* where = gsHintOrder(game, &total);
	char text[48];
	_drawHead(font, "Djinn que faltan");
	if (view->count) {
		snprintf(text, sizeof(text), gsT(view->count == 1 ? "Falta %i de %i" : "Faltan %i de %i"), view->count, view->total);
	} else {
		snprintf(text, sizeof(text), "%i/%i", view->total, view->total);
	}
	gsUiText(font, 308, 20, GUI_ALIGN_RIGHT, view->count ? COL_GOLD : COL_GOOD, "%s", text);
	if (!view->count) {
		for (i = 0; i < 4; ++i) {
			gsBestiaryDjinni(i, 72 + i * 44, 44, 44, 42, false);
		}
		gsUiTitle(font, 160, 112, GUI_ALIGN_HCENTER, COL_TEXT, "¡Los tienes todos!");
		if (game == 2) {
			gsUiText(font, 160, 134, GUI_ALIGN_HCENTER, COL_LABEL, "Los otros 28 son del primer Golden Sun");
		}
	}
	for (i = 0; i < LOST_ROWS && view->page * LOST_ROWS + i < view->count; ++i) {
		int at = view->page * LOST_ROWS + i;
		const struct GsWhere* w = &where[view->list[at]];
		int y = LIST_HEAD + 2 + i * LOST_H;
		bool here = at < view->here;
		struct GsHint hint;
		gsHint(texts, game, w->element, w->index, &hint);
		gsUiOrb(w->element, ORB_FULL, 12, y + 4);
		gsUiText(font, 30, y + 13, GUI_ALIGN_LEFT, here ? COL_GOLD : COL_TEXT, "%.*s", gsUiFit(font, hint.place, here ? 230 : 278), hint.place);
		if (here) {
			gsUiText(font, 308, y + 13, GUI_ALIGN_RIGHT, COL_GOLD, "%s", gsT(w->places[0] == PLACE_WORLD_MAP ? "Mundo" : "aquí"));
		}
	}
	gsUiNote(font, STRIP_Y, pages > 1 ? SUMMON_X : SHORT_X, COL_TEXT, view->count ? "Toca uno para ver la pista" : "");
	if (pages > 1) {
		snprintf(text, sizeof(text), gsT("Más %i/%i"), view->page + 1, pages);
		gsUiButton(font, SUMMON_X, STRIP_Y, SHORT_X - SUMMON_X, STRIP_H, BTN_ON, text);
	}
	_drawBack(font);
}

static void _touchLostList(int x, int y, const struct LostView* view) {
	int row = (y - LIST_HEAD - 2) / LOST_H;
	int at = view->page * LOST_ROWS + row;
	int total;
	if (y >= STRIP_Y) {
		if (x >= SHORT_X) {
			_leaveList();
		} else if (x >= SUMMON_X && view->count > LOST_ROWS) {
			listPage = view->page + 1;
		}
	} else if (y >= LIST_HEAD + 2 && row < LOST_ROWS && at < view->count) {
		const struct GsWhere* w = &gsHintOrder(membersBase == 0x520 ? 2 : 1, &total)[view->list[at]];
		element = w->element;
		lost = w->index;
		djinn = -1;
		/* Al tocarlo en la lista ya se esta pidiendo */
		hinted = true;
	}
}

/* Con todos derrotados, el juego vuelve a llenar la vida del primero mientras salen los mensajes de victoria:
 * desde que caen todos, se quedan caidos. Si alguno vive de verdad (se ha cargado otro momento), se olvida. */
#define BEATEN_AFTER 3

void gsPanelJumped(void) {
	beaten = 0;
}

static void _watchFoes(const struct Foe* foes, int count) {
	int alive = 0;
	int i;
	for (i = 0; i < count; ++i) {
		alive += foes[i].hp > 0;
	}
	if (!count) {
		beaten = 0;
	} else if (!alive) {
		if (beaten < BEATEN_AFTER) {
			++beaten;
		}
	} else if (beaten < BEATEN_AFTER || alive > 1 || foes[0].hp != foes[0].hpMax) {
		beaten = 0;
	}
}

static void _keepBeaten(struct Foe* foes, int count) {
	int i;
	for (i = 0; beaten >= BEATEN_AFTER && i < count; ++i) {
		foes[i].hp = 0;
		foes[i].status = 1; /* derrotado, y nada mas */
	}
}

static int _readFoes(const u8* ram, struct Foe* foes) {
	int count = 0;
	int i, j;
	if (!(ram[FLAGS] & FLAG_BATTLE)) {
		return 0;
	}
	for (i = 0; i < FOES; ++i) {
		const u8* p = &ram[foesBase + i * MEMBER_STRIDE];
		int max = (s16) _u16(p + OFF_HP_MAX);
		if (!p[OFF_NAME] || p[OFF_LEVEL] < 1 || p[OFF_LEVEL] > 99 || max <= 0) {
			continue;
		}
		struct Foe* foe = &foes[count++];
		gsTextName(&p[OFF_NAME], NAME_LEN, foe->name, sizeof(foe->name));
		foe->enemy = membersBase == 0x520 ? _u16(p + OFF_ENEMY_2) : p[OFF_ENEMY_1];
		foe->known = gsBestiaryHas(ram, foe->enemy);
		foe->hpMax = max;
		foe->hp = (s16) _u16(p + OFF_HP);
		if (foe->hp < 0) {
			foe->hp = 0;
		}
		foe->status = _status(p, foe->hp);
		int low = 0xFFFF, high = 0;
		for (j = 0; j < 4; ++j) {
			int resist = (s16) _u16(p + OFF_ELEMENTS + j * 4 + 2);
			if (resist < low) {
				low = resist;
				foe->weak = 0;
			}
			if (resist > high) {
				high = resist;
			}
			foe->weak |= (resist == low) << j;
		}
		if (high <= low) {
			foe->weak = 0;
		}
	}
	return count;
}

static int _costOf(const struct GsSummon* summon) {
	return summon->cost[0] + summon->cost[1] + summon->cost[2] + summon->cost[3];
}

static void _readBattle(const u8* ram, const struct Member* m, int count, struct BattleView* view) {
	static struct GsSummon all[GS_SUMMONS_MAX];
	int i, j;
	view->open = true;
	view->count = _readFoes(ram, view->foes);
	_keepBeaten(view->foes, view->count);
	int known = gsSummonsRead(ram, all, view->standby);
	for (i = 0; i < 4; ++i) {
		int resting = 0;
		for (j = 0; j < count; ++j) {
			int set = __builtin_popcount(m[j].set[i]);
			view->set[i] += set;
			resting += __builtin_popcount(m[j].held[i]) - set;
		}
		/* Los que no estan ni activos ni en espera se estan recuperando */
		view->recovering[i] = known && resting > view->standby[i] ? resting - view->standby[i] : 0;
		if (!known) {
			view->standby[i] = resting;
		}
	}
	for (i = 0; i < known; ++i) {
		if (!all[i].ready) {
			continue;
		}
		j = view->ready < READY_MAX ? view->ready++ : READY_MAX;
		while (j > 0 && _costOf(&view->summons[j - 1]) < _costOf(&all[i])) {
			if (j < READY_MAX) {
				view->summons[j] = view->summons[j - 1];
			}
			--j;
		}
		if (j < READY_MAX) {
			view->summons[j] = all[i];
		}
	}
}

#define TEAM_X 240 /* boton del grupo, en la franja de abajo */
/* Cuantos menos son, mas grandes salen */
static int _foeH(int count) {
	return count <= 2 ? 62 : count <= 4 ? 50 : 37;
}

static int _foesH(int count) {
	return (count + 1) / 2 * _foeH(count);
}

static void _drawFoe(struct GUIFont* font, const struct Foe* foe, int x, int y, int w, int h) {
	bool alive = foe->hp > 0;
	bool roomy = h > 40;
	int picture = w > 160 ? 116 : roomy ? 52 : 40;
	int left = x + picture + 8;
	int right = x + w - 9;
	int line = y + (h > 50 ? 18 : 15);
	int end = right;
	int i;
	if (foe->known) {
		gsUiPanel(x, y, w, h, BTN_ON);
	} else {
		gsUiWindow(x, y, w, h);
	}
	/* Derribado, solo su sombra */
	gsBestiaryPicture(foe->enemy - GS_FIRST_ENEMY, x + 5, y + 4, picture, h - 9, !alive);
	if (alive && foe->weak && !roomy) {
		/* Sin sitio para otra linea: los orbes van junto al nombre */
		for (i = 3; i >= 0; --i) {
			if (foe->weak >> i & 1) {
				end -= 11;
				gsUiOrb(i, ORB_FULL, end, line - 9);
			}
		}
		end -= 3;
	}
	gsUiText(font, left, line, GUI_ALIGN_LEFT, alive ? COL_TEXT : COL_OFF, "%.*s", gsUiFit(font, foe->name, end - left), foe->name);
	if (alive && foe->weak && roomy) {
		line += h > 50 ? 15 : 13;
		gsUiText(font, left, line, GUI_ALIGN_LEFT, COL_LABEL, "Débil");
		end = left + gsUiWidth(font, gsT("Débil"), 8) + 5;
		for (i = 0; i < 4; ++i) {
			if (foe->weak >> i & 1) {
				gsUiOrb(i, ORB_FULL, end, line - 9);
				end += 11;
			}
		}
	}
	line = y + h - (h > 50 ? 13 : 9);
	const char* status = _statusName(foe->status, turn);
	_gauge(font, status ? "" : "PV", foe->hp, foe->hpMax, left, right, line);
	if (status) {
		gsUiText(font, left, line, GUI_ALIGN_LEFT, alive ? COL_BAD : COL_OFF, "%s", status);
	}
}

static void _drawBattle(struct GUIFont* font, const struct BattleView* view) {
	int top = _foesH(view->count);
	int h = _foeH(view->count);
	int i;
	for (i = 0; i < view->count; ++i) {
		bool wide = i == view->count - 1 && !(i & 1);
		_drawFoe(font, &view->foes[i], wide ? 0 : (i & 1) * 160, i / 2 * h, wide ? 320 : 160, h);
	}

	/* Djinn de cada elemento */
	gsUiWindow(0, top, 320, STRIP_H);
	for (i = 0; i < 4; ++i) {
		char number[4];
		int x = 10 + i * 77;
		gsUiOrb(i, ORB_FULL, x, top + 8);
		snprintf(number, sizeof(number), "%i", view->set[i]);
		gsUiText(font, x + 12, top + 17, GUI_ALIGN_LEFT, COL_TEXT, "%s", number);
		x += 15 + gsUiWidth(font, number, sizeof(number));
		gsUiOrb(i, ORB_RING, x, top + 8);
		snprintf(number, sizeof(number), "%i", view->standby[i]);
		gsUiText(font, x + 12, top + 17, GUI_ALIGN_LEFT, COL_TEXT, "%s", number);
		x += 15 + gsUiWidth(font, number, sizeof(number));
		if (view->recovering[i]) {
			gsUiText(font, x, top + 17, GUI_ALIGN_LEFT, COL_BAD, "+%i", view->recovering[i]);
		}
	}
	top += STRIP_H;

	gsUiWindow(0, top, 320, STRIP_Y - top);
	int y = top + 16;
	if (!view->ready) {
		gsUiText(font, 160, (top + STRIP_Y) / 2 + 4, GUI_ALIGN_HCENTER, COL_LABEL, "Ninguna invocación lista");
	} else if (STRIP_Y - top > 60) {
		gsUiText(font, 10, y, GUI_ALIGN_LEFT, COL_LABEL, "Invocaciones listas");
		y += 18;
	}
	for (i = 0; i < view->ready && y + 6 <= STRIP_Y; ++i) {
		int x = 10 + (i & 1) * 156;
		gsUiSpell(gsSpellsIcon(view->summons[i].spell), x - 2, y - 12, true);
		gsUiText(font, x + 18, y, GUI_ALIGN_LEFT, COL_GOLD, "%s", gsSpellsName(view->summons[i].spell));
		_drawCost(font, view->summons[i].cost, x + 142, y, COL_TEXT);
		y += (i & 1) * 17;
	}

	/* Que es cada numero */
	gsUiWindow(0, STRIP_Y, TEAM_X, STRIP_H);
	gsUiOrb(0, ORB_FULL, 10, STRIP_Y + 8);
	gsUiText(font, 24, STRIP_Y + 17, GUI_ALIGN_LEFT, COL_LABEL, "Activo");
	gsUiOrb(0, ORB_RING, 76, STRIP_Y + 8);
	gsUiText(font, 90, STRIP_Y + 17, GUI_ALIGN_LEFT, COL_LABEL, "Espera");
	gsUiText(font, 148, STRIP_Y + 17, GUI_ALIGN_LEFT, COL_BAD, "+");
	gsUiText(font, 158, STRIP_Y + 17, GUI_ALIGN_LEFT, COL_LABEL, "Recupera");
	gsUiButton(font, TEAM_X, STRIP_Y, 320 - TEAM_X, STRIP_H, BTN_ON, "Grupo");
}

static void _drawElement(struct GUIFont* font, const struct Member* m, int count) {
	int i, j;
	const int rows = ELEMENT_ROWS;
	int have = 0;
	_drawHead(font, elementNames[element]);
	gsUiGroove(159, LIST_HEAD + 7, STRIP_Y - LIST_HEAD - 14);
	for (i = 0; i < djinnPerElement; ++i) {
		int x = 10 + (i / rows) * 156;
		int y = ELEMENT_ROW_Y + (i % rows) * ELEMENT_ROW_H;
		int owner = -1;
		for (j = 0; j < count; ++j) {
			if (m[j].held[element] & (1 << i)) {
				owner = j;
			}
		}
		if (owner < 0) {
			gsUiOrb(element, ORB_NONE, x, y + 3);
			gsUiText(font, x + 17, y + 12, GUI_ALIGN_LEFT, COL_OFF, "- - -");
			continue;
		}
		++have;
		gsUiOrb(element, m[owner].set[element] & (1 << i) ? ORB_FULL : ORB_RING, x, y + 3);
		gsUiText(font, x + 17, y + 12, GUI_ALIGN_LEFT, COL_TEXT, "%s", _djinnName(element, i));
		gsUiFaceSmall(font, m[owner].id, x + 142 - (ELEMENT_ROW_H - 1), y, ELEMENT_ROW_H - 1);
		gsUiText(font, x + 138 - (ELEMENT_ROW_H - 1), y + 12, GUI_ALIGN_RIGHT, COL_LABEL, "%s", m[owner].name);
	}
	gsUiWindow(0, STRIP_Y, SHORT_X, STRIP_H);
	gsUiText(font, 308, 20, GUI_ALIGN_RIGHT, COL_GOLD, "%i / %i", have, djinnPerElement);
	gsUiOrb(element, ORB_FULL, 12, STRIP_Y + 8);
	gsUiText(font, 27, STRIP_Y + 17, GUI_ALIGN_LEFT, COL_TEXT, "Activo");
	gsUiOrb(element, ORB_RING, 100, STRIP_Y + 8);
	gsUiText(font, 115, STRIP_Y + 17, GUI_ALIGN_LEFT, COL_TEXT, "Espera");
	_drawBack(font);
}

/* Todos los Djinn de un personaje, en el orden del juego */
static int _djinnOf(const struct Member* m, struct DjinnRef* refs) {
	int count = 0;
	int i, j;
	for (i = 0; i < 4; ++i) {
		for (j = 0; j < djinnPerElement; ++j) {
			if (m->held[i] & (1 << j)) {
				refs[count].element = i;
				refs[count].index = j;
				++count;
			}
		}
	}
	return count;
}

static void _readDjinn(const u8* ram, const struct Member* m, int count, struct DjinnView* view) {
	int i;
	view->index = -1;
	view->owner = -1;
	view->partner = -1;
	if (element < 0 || djinn < 0) {
		return;
	}
	for (i = 0; i < count; ++i) {
		if (m[i].held[element] & (1 << djinn)) {
			view->owner = i;
		}
	}
	if (view->owner < 0) {
		/* Ya no lo tiene nadie: se cargo otra partida */
		djinn = -1;
		partner = -1;
		plan.open = false;
		return;
	}
	view->index = djinn;
	view->state = gsDjinnState(ram, m[view->owner].id, element, djinn);
	for (i = 0; i < count; ++i) {
		if (m[i].id == partner && i != view->owner) {
			view->partner = i;
		}
		if (i != view->owner && gsDjinnCanGive(ram, m[view->owner].id, m[i].id)) {
			view->give |= 1 << i;
		}
	}
	if (view->partner >= 0) {
		struct DjinnRef refs[4 * DJINN_MAX];
		int total = _djinnOf(&m[view->partner], refs);
		if (partnerPage * CHIPS >= total) {
			partnerPage = 0;
		}
		view->page = partnerPage;
	} else {
		partner = -1;
	}
	view->note = gsDjinnNote();
	view->busy = ram[GS_FLAGS] & GS_FLAGS_BUSY;
	if (!plan.open) {
		return;
	}
	view->target = -1;
	for (i = 0; i < count; ++i) {
		if (m[i].id == plan.target) {
			view->target = i;
		}
	}
	/* Cada uno tiene que seguir teniendo lo suyo */
	if (plan.target >= 0 && (view->target < 0 || view->target == view->owner ||
		(plan.otherIndex >= 0 ? !(m[view->target].held[plan.otherElement] & (1 << plan.otherIndex)) : !(view->give & (1 << view->target))))) {
		plan.open = false;
		return;
	}
	view->planned = true;
	view->otherElement = plan.otherElement;
	view->otherIndex = plan.otherIndex;
	gsStatsRead(&ram[membersBase + m[view->owner].id * MEMBER_STRIDE], &view->before[0]);
	if (view->target >= 0) {
		gsStatsRead(&ram[membersBase + m[view->target].id * MEMBER_STRIDE], &view->before[1]);
	}
	if (!view->busy) {
		view->known = gsDjinnPreview(ram, m[view->owner].id, element, djinn, plan.target, plan.otherElement, plan.otherIndex, view->after);
	}
}

/* Lo que impide tocar los Djinn, o lo que acaba de pasar; NULL si nada */
static const char* _djinnNotice(const struct DjinnView* view) {
	static const char* const notes[] = {
		[DJINN_NOTE_SET] = "Activado",
		[DJINN_NOTE_STANDBY] = "Puesto en espera",
		[DJINN_NOTE_GIVEN] = "Entregado",
		[DJINN_NOTE_TRADED] = "Cambiado",
		[DJINN_NOTE_FULL] = "No caben más de ese elemento",
		[DJINN_NOTE_RECOVERING] = "Se está recuperando",
		[DJINN_NOTE_BUSY] = "Ahora no se puede",
	};
	if (view->note) {
		return notes[view->note];
	}
	if (!gsDjinnCanEdit()) {
		return "En esta versión solo se pueden ver";
	}
	return view->busy ? "Ahora no se puede" : NULL;
}

/* Un personaje a quien darle algo. Con relieve si se puede tocar. */
static void _drawChip(struct GUIFont* font, const struct Member* m, int i, bool mine, bool on, const char* action) {
	int x = CHIP_X(i);
	int y = CHIP_Y(i);
	if (mine) {
		gsUiWindow(x, y, CHIP_W, CHIP_H);
	} else {
		gsUiPanel(x, y, CHIP_W, CHIP_H, on ? BTN_ON : BTN_OFF);
	}
	_face(font, m, x + 6, y + 5, 19);
	gsUiText(font, x + 31, y + 19, GUI_ALIGN_LEFT, mine || on ? COL_TEXT : COL_OFF, "%s", m->name);
	gsUiText(font, x + 151, y + 19, GUI_ALIGN_RIGHT, mine ? COL_LABEL : on ? COL_TEXT : COL_OFF, "%s", action);
}

static void _button(struct GUIFont* font, int i, bool on, const char* text) {
	gsUiButton(font, BUTTON_X(i), BUTTON_Y, BUTTON_W, BUTTON_H, on ? BTN_ON : BTN_OFF, text);
}

/* Explicacion en el hueco de los botones que no hay */
static void _hint(struct GUIFont* font, int from, int slots, const char* text) {
	gsUiWindow(BUTTON_X(from), BUTTON_Y, BUTTON_X(slots) - 1, BUTTON_H);
	gsUiText(font, BUTTON_X(from) + BUTTON_X(slots) / 2, BUTTON_Y + 19, GUI_ALIGN_HCENTER, COL_LABEL, "%s", text);
}

/* Ventana entre las fichas y los botones: nombre, descripcion y estado. Devuelve su y. */
/* Boton a los enemigos que sueltan el objeto, a la derecha de su nombre */
#define DROPS_W 86
#define DROPS_H 23
#define DROPS_X (316 - DROPS_W)

static int _drawAbout(struct GUIFont* font, int top, const char* name, const char* text, const char* state, bool notice) {
	int y = top + 1;
	gsUiWindow(0, top, 320, BUTTON_Y - top);
	gsUiTitle(font, 32, y + 20, GUI_ALIGN_LEFT, COL_TEXT, name);
	gsUiText(font, 10, y + 36, GUI_ALIGN_LEFT, COL_TEXT, "%s", text);
	gsUiText(font, 10, y + 50, GUI_ALIGN_LEFT, notice ? COL_GOLD : COL_LABEL, "%s", state);
	return y;
}

/* Un Djinn y a quien se le puede pasar */
static void _drawDjinn(struct GUIFont* font, const struct Member* m, int count, const struct DjinnView* view) {
	static const char* const states[] = { "", "Activo", "En espera", "Recuperándose" };
	const struct Member* owner = &m[view->owner];
	const char* notice = _djinnNotice(view);
	bool can = gsDjinnCanEdit() && !view->busy && view->state != DJINN_RECOVERING;
	char class[20] = "";
	char about[64];
	char text[64];
	int i;
	for (i = 0; i < count; ++i) {
		bool mine = i == view->owner;
		_drawChip(font, &m[i], i, mine, can, mine ? "Lo tiene" : !gsDjinnCanEdit() ? "" : view->give & (1 << i) ? "Dar" : "Cambiar");
	}
	_className(owner->class, class, sizeof(class));
	_describe(spellTexts + DJINN_SPELLS + element * 20 + view->index, about, sizeof(about));
	snprintf(text, sizeof(text), "%s. %s%s%s", gsT(states[view->state]), owner->name, class[0] ? ": " : "", class);
	int y = _drawAbout(font, CHIP_Y(count + 1), _djinnName(element, view->index), about, notice ? notice : text, view->note);
	gsUiOrb(element, view->state == DJINN_SET ? ORB_FULL : ORB_RING, 13, y + 10);
	gsBestiaryDjinni(element, 262, y + 5, 50, 42, false);
	_button(font, 0, can, view->state == DJINN_SET ? "Desactivar" : "Activar");
	_hint(font, 1, 1, elementNames[element]);
	gsUiBack(font, BUTTON_X(2), BUTTON_Y, BUTTON_W, BUTTON_H);
}

/* Franja de las pantallas de cambio, con el boton de pagina */
static void _drawPages(struct GUIFont* font, const char* text, bool notice, int page, int pages) {
	gsUiNote(font, NOTE_Y, pages > 1 ? MORE_X : 320, notice ? COL_GOLD : COL_TEXT, text);
	if (pages > 1) {
		char more[16];
		snprintf(more, sizeof(more), gsT("Más %i/%i"), page + 1, pages);
		gsUiButton(font, MORE_X, NOTE_Y, BUTTON_W, BUTTON_Y - NOTE_Y - 1, BTN_ON, more);
	}
}

/* Los Djinn de otro personaje, para elegir cual se recibe a cambio */
static void _drawTrade(struct GUIFont* font, const struct Member* m, const struct DjinnView* view) {
	struct DjinnRef refs[4 * DJINN_MAX];
	const struct Member* other = &m[view->partner];
	const char* notice = _djinnNotice(view);
	int total = _djinnOf(other, refs);
	int first = view->page * CHIPS;
	bool can = gsDjinnCanEdit() && !view->busy;
	char text[64];
	int i;
	for (i = 0; i < CHIPS && first + i < total; ++i) {
		const struct DjinnRef* ref = &refs[first + i];
		bool active = other->set[ref->element] & (1 << ref->index);
		int x = CHIP_X(i);
		int y = CHIP_Y(i);
		gsUiPanel(x, y, CHIP_W, CHIP_H, can ? BTN_ON : BTN_OFF);
		gsUiOrb(ref->element, active ? ORB_FULL : ORB_RING, x + 11, y + 9);
		gsUiText(font, x + 31, y + 19, GUI_ALIGN_LEFT, can ? COL_TEXT : COL_OFF, "%s", _djinnName(ref->element, ref->index));
		gsUiText(font, x + 151, y + 19, GUI_ALIGN_RIGHT, can ? COL_TEXT : COL_OFF, "%s", active ? "Activo" : "Espera");
	}
	snprintf(text, sizeof(text), gsT("%s por uno de %s"), _djinnName(element, view->index), other->name);
	_drawPages(font, notice ? notice : text, view->note, view->page, (total + CHIPS - 1) / CHIPS);
	_hint(font, 0, 2, "Toca el que quieras recibir");
	gsUiBack(font, BUTTON_X(2), BUTTON_Y, BUTTON_W, BUTTON_H);
}

static const char* const statNames[STAT_MAX] = { "Ataque", "Defensa", "Agilidad", "Suerte", "PV", "PP" };

/* Los que estan en a y no en b, separados por comas y hasta donde quepan. false si ninguno. */
static bool _newSpells(struct GUIFont* font, const u16* a, const u16* b, int room, char* out, size_t size) {
	int i, j;
	int more = 0;
	size_t length = 0;
	out[0] = '\0';
	for (i = 0; i < GS_UNIT_SPELLS; ++i) {
		for (j = 0; j < GS_UNIT_SPELLS && a[i] != b[j]; ++j) {}
		if (!a[i] || j < GS_UNIT_SPELLS) {
			continue;
		}
		const char* name = gsSpellsName(a[i]);
		if (more || length + strlen(name) + 3 > size || gsUiWidth(font, out, length) + gsUiWidth(font, name, strlen(name)) > room - 30) {
			++more;
			continue;
		}
		length += snprintf(&out[length], size - length, "%s%s", length ? ", " : "", name);
	}
	if (more) {
		snprintf(&out[length], size - length, " +%i", more);
	}
	return length;
}

/* Un personaje antes y despues: clase, Psinergias y estadisticas */
#define CHANGE_H 88
static void _drawChange(struct GUIFont* font, int y, const struct Member* m, const struct GsStats* before, const struct GsStats* after, bool known) {
	char was[24];
	char now[24];
	char spells[80];
	int i;
	gsUiWindow(0, y, 320, CHANGE_H);
	_face(font, m, 11, y + 10, GS_FACE_SIDE);
	gsUiText(font, 52, y + 17, GUI_ALIGN_LEFT, COL_TEXT, "%s", m->name);
	_className(before->class, was, sizeof(was));
	_className(known ? after->class : before->class, now, sizeof(now));
	if (!strcmp(was, now)) {
		gsUiText(font, 308, y + 17, GUI_ALIGN_RIGHT, COL_LABEL, "%s", now);
	} else {
		int x = 308 - gsUiWidth(font, now, strlen(now));
		gsUiText(font, 308, y + 17, GUI_ALIGN_RIGHT, COL_GOLD, "%s", now);
		gsUiArrow(x - 13, y + 8, true);
		gsUiText(font, x - 19, y + 17, GUI_ALIGN_RIGHT, COL_LABEL, "%s", was);
	}
	if (!known) {
		gsUiText(font, 52, y + 32, GUI_ALIGN_LEFT, COL_LABEL, "Calculando...");
	} else {
		bool learns = _newSpells(font, after->spells, before->spells, 205, spells, sizeof(spells));
		if (learns) {
			gsUiText(font, 52, y + 32, GUI_ALIGN_LEFT, COL_LABEL, "Aprende");
			gsUiText(font, 103, y + 32, GUI_ALIGN_LEFT, COL_GOOD, "%s", spells);
		}
		if (_newSpells(font, before->spells, after->spells, 205, spells, sizeof(spells))) {
			gsUiText(font, 52, y + (learns ? 45 : 32), GUI_ALIGN_LEFT, COL_LABEL, "Olvida");
			gsUiText(font, 103, y + (learns ? 45 : 32), GUI_ALIGN_LEFT, COL_BAD, "%s", spells);
		} else if (!learns) {
			gsUiText(font, 52, y + 32, GUI_ALIGN_LEFT, COL_LABEL, "Con las mismas Psinergias");
		}
	}
	for (i = 0; i < STAT_MAX; ++i) {
		int x = 12 + i % 3 * 101;
		int line = y + 62 + i / 3 * 14;
		int value = known ? after->values[i] : before->values[i];
		int change = value - before->values[i];
		gsUiText(font, x, line, GUI_ALIGN_LEFT, COL_LABEL, "%s", statNames[i]);
		gsUiText(font, x + 67, line, GUI_ALIGN_RIGHT, COL_TEXT, "%i", value);
		if (change) {
			gsUiText(font, x + 69, line, GUI_ALIGN_LEFT, change > 0 ? COL_GOOD : COL_BAD, "%+i", change);
		}
	}
}

/* Como quedan los personajes, antes de tocar nada */
static void _drawPlan(struct GUIFont* font, const struct Member* m, const struct DjinnView* view) {
	const char* notice = _djinnNotice(view);
	bool can = gsDjinnCanEdit() && !view->busy;
	const char* name = _djinnName(element, view->index);
	const char* action = view->target < 0 ? view->state == DJINN_SET ? "Desactivar" : "Activar" : view->otherIndex < 0 ? "Dar" : "Cambiar";
	char text[64];
	_drawChange(font, 0, &m[view->owner], &view->before[0], &view->after[0], view->known);
	if (view->target >= 0) {
		_drawChange(font, CHANGE_H, &m[view->target], &view->before[1], &view->after[1], view->known);
	} else {
		gsUiWindow(0, CHANGE_H, 320, BUTTON_Y - CHANGE_H);
		gsUiOrb(element, view->state == DJINN_SET ? ORB_FULL : ORB_RING, 13, CHANGE_H + 13);
		gsUiTitle(font, 32, CHANGE_H + 23, GUI_ALIGN_LEFT, COL_TEXT, name);
		_describe(spellTexts + DJINN_SPELLS + element * 20 + view->index, text, sizeof(text));
		gsUiText(font, 10, CHANGE_H + 42, GUI_ALIGN_LEFT, COL_TEXT, "%s", text);
		gsUiText(font, 10, CHANGE_H + 62, GUI_ALIGN_LEFT, COL_LABEL, "%s", view->state == DJINN_SET ? "En espera sirve para invocar," : "Activo sube las estadísticas,");
		gsUiText(font, 10, CHANGE_H + 75, GUI_ALIGN_LEFT, COL_LABEL, "%s", view->state == DJINN_SET ? "pero deja de dar sus estadísticas." : "pero no sirve para invocar.");
	}
	if (notice) {
		snprintf(text, sizeof(text), "%s", notice);
	} else if (view->otherIndex >= 0) {
		snprintf(text, sizeof(text), gsT("%s por %s"), name, _djinnName(view->otherElement, view->otherIndex));
	} else {
		snprintf(text, sizeof(text), "%s", name);
	}
	_button(font, 0, can, action);
	_hint(font, 1, 1, notice ? "Espera..." : text);
	gsUiBack(font, BUTTON_X(2), BUTTON_Y, BUTTON_W, BUTTON_H);
}

/* Uno que falta: la pista solo sale si se pide */
static void _drawLost(struct GUIFont* font, const struct ExtraView* view) {
	gsUiWindow(0, 0, 320, BUTTON_Y);
	if (view->hint) {
		struct GsHint hint;
		gsHint(texts, membersBase == 0x520 ? 2 : 1, element, view->lost, &hint);
		gsUiOrb(element, ORB_RING, 13, 14);
		gsUiTitle(font, 32, 24, GUI_ALIGN_LEFT, COL_TEXT, _djinnName(element, view->lost));
		gsUiLine(10, 38, 300);
		gsBestiaryDjinni(element, 120, 46, 80, 44, false);
		gsUiText(font, 160, 110, GUI_ALIGN_HCENTER, COL_GOLD, "%s", hint.place);
		gsUiText(font, 160, 128, GUI_ALIGN_HCENTER, COL_TEXT, "%s", hint.how);
	} else {
		gsBestiaryDjinni(element, 120, 24, 80, 44, true);
		gsUiTitle(font, 160, 92, GUI_ALIGN_HCENTER, COL_TEXT, "Aún no lo tienes");
		gsUiText(font, 160, 114, GUI_ALIGN_HCENTER, COL_LABEL, "La pista dice su nombre y dónde está");
	}
	if (view->hint) {
		_hint(font, 0, 2, elementNames[element]);
	} else {
		_button(font, 0, true, "Ver pista");
		_hint(font, 1, 1, elementNames[element]);
	}
	gsUiBack(font, BUTTON_X(2), BUTTON_Y, BUTTON_W, BUTTON_H);
}

static int _chipAt(int x, int y) {
	int i;
	for (i = 0; i < CHIPS; ++i) {
		if (x >= CHIP_X(i) && x < CHIP_X(i) + CHIP_W && y >= CHIP_Y(i) && y < CHIP_Y(i) + CHIP_H) {
			return i;
		}
	}
	return -1;
}

static void _plan(int target, int otherElement, int otherIndex) {
	plan.open = true;
	plan.target = target;
	plan.otherElement = otherElement;
	plan.otherIndex = otherIndex;
}

static void _touchPlan(int x, int y, const struct Member* m, const struct DjinnView* view) {
	int owner = m[view->owner].id;
	if (y < BUTTON_Y - 2) {
		return;
	}
	int button = x * 3 / 320;
	if (button == 2) {
		plan.open = false;
	} else if (button == 0 && gsDjinnCanEdit() && !view->busy) {
		if (view->target < 0) {
			gsDjinnToggle(owner, element, view->index);
		} else if (view->otherIndex < 0) {
			gsDjinnGive(owner, element, view->index, m[view->target].id);
		} else {
			gsDjinnTrade(owner, element, view->index, m[view->target].id, view->otherElement, view->otherIndex);
		}
		plan.open = false;
		partner = -1;
	}
}

static void _touchLost(int x, int y) {
	if (y < BUTTON_Y - 2) {
		return;
	}
	if (x * 3 / 320 == 2) {
		lost = -1;
		if (listing) {
			element = -1;
		}
	} else if (x * 3 / 320 == 0) {
		hinted = true;
	}
}

static void _touchSummons(int x, int y, const struct ExtraView* view) {
	if (y < STRIP_Y) {
		return;
	}
	if (x >= SHORT_X) {
		_leaveList();
	} else if (x >= SUMMON_X && view->count > SUMMON_ROWS * 2) {
		summonPage = view->page + 1;
	}
}

static void _touchDjinn(int x, int y, const struct Member* m, int count, const struct DjinnView* view) {
	bool can = gsDjinnCanEdit() && !view->busy;
	int chip = _chipAt(x, y);
	if (y >= BUTTON_Y - 2) {
		int button = x * 3 / 320;
		if (button == 2 && view->partner >= 0) {
			partner = -1;
		} else if (button == 2) {
			djinn = -1;
		} else if (button == 0 && view->partner < 0 && can && view->state != DJINN_RECOVERING) {
			_plan(-1, -1, -1);
		}
	} else if (view->partner >= 0) {
		struct DjinnRef refs[4 * DJINN_MAX];
		int total = _djinnOf(&m[view->partner], refs);
		int i = view->page * CHIPS + chip;
		if (y >= NOTE_Y) {
			if (x >= MORE_X && total > CHIPS) {
				partnerPage = (view->page + 1) % ((total + CHIPS - 1) / CHIPS);
			}
		} else if (chip >= 0 && i < total && can) {
			_plan(m[view->partner].id, refs[i].element, refs[i].index);
		}
	} else if (chip >= 0 && chip < count && chip != view->owner && can && view->state != DJINN_RECOVERING) {
		if (view->give & (1 << chip)) {
			_plan(m[chip].id, -1, -1);
		} else {
			partner = m[chip].id;
			partnerPage = 0;
		}
	}
}

/* Los nombres se leen de la ROM una sola vez y se guardan */
static const char* _itemName(unsigned id) {
	char* name = itemCache[id];
	if (!name[0] && (!itemNames || !gsTextRead(itemNames + id, name, sizeof(itemCache[id])) || !name[0])) {
		snprintf(name, sizeof(itemCache[id]), gsT("Objeto %u"), id);
	}
	/* En la torre, con sus mejoras detras; dos, por si se comparan */
	int forged = gsGearForged(id);
	if (forged) {
		static char better[2][32];
		static int turn = 0;
		turn = !turn;
		snprintf(better[turn], sizeof(better[turn]), "%s +%i", name, forged);
		return better[turn];
	}
	return name;
}

#define ITEM_COLUMNS 5
#define ITEM_W 64
#define ITEM_H ((STRIP_Y - HEAD_H) / (ITEM_SLOTS / ITEM_COLUMNS))
#define ITEM_X(I) ((I) % ITEM_COLUMNS * ITEM_W)
#define ITEM_Y(I) (HEAD_H + (I) / ITEM_COLUMNS * ITEM_H)
#define HEAD_H 32
#define ARROW_W 45

/* Icono con la E de equipado en la esquina */
static void _itemIcon(u16 item, int x, int y) {
	gsUiItem(gsItemsIcon(item), x, y);
	if (item & ITEM_EQUIPPED) {
		gsUiEquipped(x + 10, y + 9);
	}
}

static const char* _itemsNote(int note) {
	static const char* const notes[] = {
		[ITEMS_NOTE_EQUIPPED] = "Equipado",
		[ITEMS_NOTE_REMOVED] = "Quitado",
		[ITEMS_NOTE_GIVEN] = "Entregado",
		[ITEMS_NOTE_TRADED] = "Cambiado",
		[ITEMS_NOTE_FULL] = "No le caben más",
		[ITEMS_NOTE_STUCK] = "Lo equipado no se puede quitar",
		[ITEMS_NOTE_FAILED] = "No se puede hacer ese cambio",
		[ITEMS_NOTE_BUSY] = "Ahora no se puede",
	};
	return notes[note];
}

static const char* const healNotes[] = {
	[HEAL_NOTE_DONE] = "Curado",
	[HEAL_NOTE_NO_EFFECT] = "No le hace falta",
	[HEAL_NOTE_NO_PP] = "No le quedan PP",
	[HEAL_NOTE_BUSY] = "Ahora no se puede",
};

static void _drawItems(struct GUIFont* font, const struct Member* m, bool many, u32 coins, int note, int healNote) {
	int i;
	int used = 0;
	gsUiWindow(ARROW_W, 0, 320 - ARROW_W * 2, HEAD_H);
	for (i = 0; i < 2; ++i) {
		int x = i * (320 - ARROW_W);
		gsUiPanel(x, 0, ARROW_W, HEAD_H, many ? BTN_ON : BTN_OFF);
		gsUiArrow(x + ARROW_W / 2 - 3, HEAD_H / 2 - 4, i);
	}
	gsUiWindow(0, HEAD_H, 320, STRIP_Y - HEAD_H);
	for (i = 0; i < ITEM_SLOTS; ++i) {
		u16 item = m->items[i];
		if (!ITEM_ID(item)) {
			continue;
		}
		++used;
		int x = ITEM_X(i);
		int y = ITEM_Y(i);
		gsUiPanel(x, y, ITEM_W, ITEM_H, BTN_ON);
		gsUiItemBig(gsItemsIcon(item), x + (ITEM_W - GS_ICON_SIDE * 2) / 2, y + 3);
		if (item & ITEM_EQUIPPED) {
			gsUiEquipped(x + 6, y + 6);
		}
		if (ITEM_COUNT(item) > 1) {
			gsUiText(font, x + ITEM_W - 5, y + 13, GUI_ALIGN_RIGHT, COL_GOLD, "%u", ITEM_COUNT(item));
		}
		/* Si no cabe entero, las palabras que quepan */
		const char* name = _itemName(ITEM_ID(item));
		int fit = gsUiFit(font, name, ITEM_W - 7);
		if (name[fit]) {
			int cut = fit;
			while (cut > 0 && name[cut] != ' ') {
				--cut;
			}
			fit = cut ? cut : fit;
		}
		gsUiText(font, x + ITEM_W / 2, y + ITEM_H - 5, GUI_ALIGN_HCENTER, item & ITEM_BROKEN ? COL_BAD : COL_TEXT, "%.*s", fit, name);
	}
	if (!used) {
		gsUiText(font, 160, 108, GUI_ALIGN_HCENTER, COL_OFF, "Sin objetos");
	}
	_face(font, m, ARROW_W + 7, 6, 20);
	gsUiTitle(font, ARROW_W + 36, 21, GUI_ALIGN_LEFT, COL_TEXT, m->name);
	gsUiText(font, 320 - ARROW_W - 10, 20, GUI_ALIGN_RIGHT, COL_LABEL, "%i / %i", used, ITEM_SLOTS);
	if (note || healNote) {
		gsUiNote(font, STRIP_Y, 320, COL_GOLD, note ? _itemsNote(note) : healNotes[healNote]);
	} else {
		gsUiWindow(0, STRIP_Y, 320, STRIP_H);
		gsUiEquipped(10, STRIP_Y + 9);
		gsUiText(font, 22, STRIP_Y + 17, GUI_ALIGN_LEFT, COL_TEXT, "Equipado");
		gsUiText(font, 308, STRIP_Y + 17, GUI_ALIGN_RIGHT, COL_TEXT, gsTowerInside() ? "%lu fragmentos" : "%lu monedas", (unsigned long) coins);
	}
}

#define FEW 4
static void _readItem(const u8* ram, const struct Member* m, int count, int owner, struct ItemView* view) {
	int i;
	view->slot = -1;
	view->partner = -1;
	view->note = gsItemsNote();
	if (picked < 0 || owner >= count) {
		return;
	}
	view->item = m[owner].items[picked];
	if (ITEM_ID(view->item) != pickedId) {
		/* Ya se entrego, o se cargo otra partida */
		picked = -1;
		taker = -1;
		healing = false;
		comparing = false;
		return;
	}
	int total = ITEM_COUNT(view->item);
	if (amount > total) {
		amount = total;
	}
	view->slot = picked;
	view->owner = owner;
	view->amount = amount;
	view->sure = sure;
	view->comparing = comparing;
	view->heal = gsHealItem(view->item);
	view->drops = gsBestiaryDrops(ram, ITEM_ID(view->item));
	view->busy = ram[GS_FLAGS] & GS_FLAGS_BUSY;
	for (i = 0; i < count; ++i) {
		if (gsItemsCanEquip(m[i].id, view->item)) {
			view->wearers |= 1 << i;
			/* Con cinco o mas no cabe junto a lo demas: solo si se pide */
			if (count <= FEW || comparing) {
				view->compare[i] = gsItemsCompare(ram, m[i].id, view->item, &view->after[i]);
				gsStatsRead(&ram[membersBase + m[i].id * MEMBER_STRIDE], &view->before[i]);
			}
		}
		if (i == owner) {
			continue;
		}
		view->give[i] = gsItemsCheckGive(ram, view->item, m[i].id);
		view->most[i] = gsItemsMaxGive(ram, view->item, m[i].id);
		if (m[i].id == taker) {
			view->partner = i;
		}
	}
	if (view->partner < 0) {
		taker = -1;
	} else {
		view->page = takerPage;
	}
}

static const char* _itemNotice(const struct ItemView* view) {
	if (view->note) {
		return _itemsNote(view->note);
	}
	if (!gsItemsCanEdit()) {
		return "En esta versión solo se pueden ver";
	}
	return view->busy ? "Ahora no se puede" : NULL;
}

static int _give(const struct ItemView* view, int i) {
	return view->amount < view->most[i] ? view->amount : view->most[i];
}

/* Una linea por cada uno que lo puede equipar: lo que gana y lo que pierde */
static void _drawCompare(struct GUIFont* font, const struct Member* m, int count, const struct ItemView* view, int y, int step) {
	int i, j;
	for (i = 0; i < count; ++i) {
		if (!(view->wearers & (1 << i))) {
			continue;
		}
		const struct GsStats* before = &view->before[i];
		const struct GsStats* after = &view->after[i];
		char text[24];
		int x = 74;
		gsUiText(font, 10, y, GUI_ALIGN_LEFT, COL_TEXT, "%s", m[i].name);
		if (view->compare[i] != ITEMS_COMPARE_READY) {
			static const char* const why[] = {
				[ITEMS_COMPARE_WAIT] = "...",
				[ITEMS_COMPARE_STUCK] = "Lo que lleva está maldito",
				[ITEMS_COMPARE_WORN] = "Lo lleva puesto",
			};
			gsUiText(font, x, y, GUI_ALIGN_LEFT, COL_LABEL, "%s", view->busy && view->compare[i] == ITEMS_COMPARE_WAIT ? "Ahora no se puede comparar" : why[view->compare[i]]);
			y += step;
			continue;
		}
		for (j = 0; j < STAT_MAX; ++j) {
			int change = after->values[j] - before->values[j];
			if (!change) {
				continue;
			}
			snprintf(text, sizeof(text), "%s %+i", gsT(statNames[j]), change);
			int w = gsUiWidth(font, text, strlen(text));
			if (x + w > 310) {
				break;
			}
			gsUiText(font, x, y, GUI_ALIGN_LEFT, change > 0 ? COL_GOOD : COL_BAD, "%s", text);
			x += w + 9;
		}
		if (before->class != after->class) {
			char class[24];
			_className(after->class, class, sizeof(class));
			if (x + gsUiWidth(font, class, strlen(class)) <= 310) {
				gsUiText(font, x, y, GUI_ALIGN_LEFT, COL_GOLD, "%s", class);
			}
		} else if (x == 74) {
			gsUiText(font, x, y, GUI_ALIGN_LEFT, COL_LABEL, "Igual que ahora");
		}
		y += step;
	}
}

static void _drawComparing(struct GUIFont* font, const struct Member* m, int count, const struct ItemView* view) {
	gsUiWindow(0, 0, 320, BUTTON_Y);
	_itemIcon(view->item & ~ITEM_EQUIPPED, 10, 7);
	gsUiTitle(font, 32, 21, GUI_ALIGN_LEFT, COL_TEXT, _itemName(ITEM_ID(view->item)));
	gsUiLine(10, 30, 300);
	_drawCompare(font, m, count, view, 46, 17);
	_hint(font, 0, 2, "Si se lo equipa cada uno");
	gsUiBack(font, BUTTON_X(2), BUTTON_Y, BUTTON_W, BUTTON_H);
}

/* Los botones de un objeto. Devuelve cuantos son: tres, o cuatro mas estrechos. */
enum { ACT_NOTE, ACT_USE, ACT_LESS, ACT_MORE, ACT_WEAR, ACT_COMPARE, ACT_LEGEND, ACT_BACK };
static int _itemActions(const struct ItemView* view, int count, u8 actions[4]) {
	int used = 0;
	if (view->heal) {
		actions[used++] = ACT_USE;
	}
	if (ITEM_COUNT(view->item) > 1) {
		actions[used++] = ACT_LESS;
		actions[used++] = ACT_MORE;
	} else if (view->wearers && !view->heal) {
		actions[used++] = ACT_WEAR;
		actions[used++] = count > FEW ? ACT_COMPARE : ACT_LEGEND;
	}
	while (used < 2) {
		actions[used++] = ACT_NOTE;
	}
	actions[used++] = ACT_BACK;
	return used;
}

/* Un objeto y a quien se le puede pasar */
static void _drawItem(struct GUIFont* font, const struct Member* m, int count, const struct ItemView* view) {
	const char* notice = _itemNotice(view);
	bool can = gsItemsCanEdit() && !view->busy;
	bool worn = view->item & ITEM_EQUIPPED;
	bool stuck = worn && gsItemsSticky(view->item);
	int total = ITEM_COUNT(view->item);
	char about[64];
	char text[64] = "";
	int i;
	for (i = 0; i < count; ++i) {
		bool mine = i == view->owner;
		bool on = can && !stuck && view->give[i] != ITEMS_GIVE_FULL;
		char action[16] = "Lo tiene";
		if (!mine) {
			if (!gsItemsCanEdit()) {
				action[0] = '\0';
			} else if (view->give[i] == ITEMS_GIVE_TRADE) {
				strcpy(action, "Cambiar");
			} else if (view->give[i] == ITEMS_GIVE_FULL) {
				strcpy(action, "Lleno");
			} else if (total > 1 && !stuck) {
				snprintf(action, sizeof(action), gsT("Dar %i"), _give(view, i));
			} else {
				strcpy(action, "Dar");
			}
		}
		_drawChip(font, &m[i], i, mine, on, action);
		if (view->wearers & (1 << i)) {
			gsUiEquipped(CHIP_X(i) + 85, CHIP_Y(i) + 11);
		}
	}
	_describe(itemTexts + ITEM_ID(view->item), about, sizeof(about));
	if (stuck) {
		strcpy(text, "Está maldito: no se puede quitar");
	} else if (view->sure) {
		strcpy(text, "Luego no se podrá quitar");
	} else if (total > 1) {
		snprintf(text, sizeof(text), gsT("%s tiene %i"), m[view->owner].name, total);
	} else {
		snprintf(text, sizeof(text), "%s%s", worn ? gsT("Equipado") : "", view->item & ITEM_BROKEN ? worn ? gsT(", roto") : gsT("Roto") : "");
	}
	int y = _drawAbout(font, CHIP_Y(count + 1), _itemName(ITEM_ID(view->item)), about, notice ? notice : text, view->note || view->sure);
	_itemIcon(view->item, 10, y + 7);
	if (view->drops) {
		gsUiButton(font, DROPS_X, y + 3, DROPS_W, DROPS_H, BTN_ON, "Lo sueltan");
	}
	if (count <= FEW) {
		_drawCompare(font, m, count, view, y + 67, 14);
	}
	u8 actions[4];
	int buttons = _itemActions(view, count, actions);
	bool wearer = view->wearers & (1 << view->owner);
	for (i = 0; i < buttons; ++i) {
		int x = i * 320 / buttons;
		int w = (i + 1) * 320 / buttons - x;
		enum GsButton state = BTN_ON;
		const char* label = "Volver";
		switch (actions[i]) {
		case ACT_NOTE:
			if (!i || actions[i - 1] != ACT_NOTE) {
				_hint(font, i, 2 - i, "No se equipa");
			}
			continue;
		case ACT_LEGEND:
			gsUiWindow(BUTTON_X(1), BUTTON_Y, BUTTON_W, BUTTON_H);
			gsUiEquipped(BUTTON_X(1) + 14, BUTTON_Y + 11);
			gsUiText(font, BUTTON_X(1) + 28, BUTTON_Y + 19, GUI_ALIGN_LEFT, COL_TEXT, "Lo equipa");
			continue;
		case ACT_USE:
			label = "Usar";
			state = can ? BTN_GREEN : BTN_OFF;
			break;
		case ACT_LESS:
			label = "Menos";
			state = can && view->amount > 1 ? BTN_ON : BTN_OFF;
			break;
		case ACT_MORE:
			label = "Más";
			state = can && view->amount < total ? BTN_ON : BTN_OFF;
			break;
		case ACT_WEAR:
			label = worn ? "Quitar" : view->sure ? "Seguro" : "Equipar";
			state = can && !stuck && (worn || wearer) ? worn ? BTN_ON : view->sure ? BTN_RED : BTN_GREEN : BTN_OFF;
			break;
		case ACT_COMPARE:
			label = "Comparar";
			break;
		}
		if (!strcmp(label, "Volver")) {
			gsUiBack(font, x, BUTTON_Y, w, BUTTON_H);
		} else {
			gsUiButton(font, x, BUTTON_Y, w, BUTTON_H, state, label);
		}
	}
}

/* Los objetos de otro personaje, para elegir cual se recibe a cambio */
static void _drawSwap(struct GUIFont* font, const struct Member* m, const struct ItemView* view) {
	const struct Member* other = &m[view->partner];
	const char* notice = _itemNotice(view);
	const char* name = _itemName(ITEM_ID(view->item));
	bool can = gsItemsCanEdit() && !view->busy;
	int first = view->page * CHIPS;
	char text[64];
	char count[8] = "";
	int i;
	for (i = 0; i < CHIPS && first + i < ITEM_SLOTS; ++i) {
		u16 item = other->items[first + i];
		if (!ITEM_ID(item)) {
			continue;
		}
		const char* theirs = _itemName(ITEM_ID(item));
		bool on = can && !((item & ITEM_EQUIPPED) && gsItemsSticky(item));
		int x = CHIP_X(i);
		int y = CHIP_Y(i);
		int room = 120;
		gsUiPanel(x, y, CHIP_W, CHIP_H, on ? BTN_ON : BTN_OFF);
		_itemIcon(item, x + 7, y + 6);
		if (ITEM_COUNT(item) > 1) {
			gsUiText(font, x + 151, y + 19, GUI_ALIGN_RIGHT, on ? COL_TEXT : COL_OFF, "x%u", ITEM_COUNT(item));
			room -= 26;
		}
		gsUiText(font, x + 31, y + 19, GUI_ALIGN_LEFT, on ? COL_TEXT : COL_OFF, "%.*s", gsUiFit(font, theirs, room), theirs);
	}
	if (ITEM_COUNT(view->item) > 1) {
		snprintf(count, sizeof(count), " x%u", ITEM_COUNT(view->item));
	}
	snprintf(text, sizeof(text), gsT("%.*s%s por..."), gsUiFit(font, name, 130), name, count);
	_drawPages(font, notice ? notice : text, view->note, view->page, (ITEM_SLOTS + CHIPS - 1) / CHIPS);
	_hint(font, 0, 2, "Toca el que quieras recibir");
	gsUiBack(font, BUTTON_X(2), BUTTON_Y, BUTTON_W, BUTTON_H);
}

static void _touchItem(int x, int y, const struct Member* m, int count, const struct ItemView* view) {
	int owner = m[view->owner].id;
	bool can = gsItemsCanEdit() && !view->busy;
	bool worn = view->item & ITEM_EQUIPPED;
	int total = ITEM_COUNT(view->item);
	int chip = _chipAt(x, y);
	bool wasSure = sure;
	sure = false;
	if (view->comparing) {
		if (y >= BUTTON_Y - 2 && x * 3 / 320 == 2) {
			comparing = false;
		}
		return;
	}
	if (view->partner < 0 && view->drops && x >= DROPS_X && y >= CHIP_Y(count + 1) && y < CHIP_Y(count + 1) + DROPS_H + 5) {
		gsBestiaryShowItem(ITEM_ID(view->item));
		return;
	}
	if (y >= BUTTON_Y - 2) {
		u8 actions[4];
		int action = actions[x * _itemActions(view, count, actions) / 320];
		if (view->partner >= 0) {
			if (x * 3 / 320 == 2) {
				taker = -1;
			}
		} else if (action == ACT_BACK) {
			picked = -1;
		} else if (action == ACT_COMPARE) {
			comparing = true;
		} else if (!can) {
			return;
		} else if (action == ACT_USE) {
			healing = true;
			healWith = (struct GsHealing) { owner, view->slot, view->item };
		} else if (action == ACT_LESS && amount > 1) {
			--amount;
		} else if (action == ACT_MORE && amount < total) {
			++amount;
		} else if (action == ACT_WEAR && worn) {
			gsItemsRemove(owner, view->slot, view->item);
		} else if (action == ACT_WEAR && (view->wearers & (1 << view->owner))) {
			if (gsItemsSticky(view->item) && !wasSure) {
				sure = true;
			} else {
				gsItemsEquip(owner, view->slot, view->item);
			}
		}
	} else if (view->partner >= 0) {
		int slot = view->page * CHIPS + chip;
		if (y >= NOTE_Y) {
			if (x >= MORE_X) {
				takerPage = (view->page + 1) % ((ITEM_SLOTS + CHIPS - 1) / CHIPS);
			}
		} else if (chip >= 0 && slot < ITEM_SLOTS && can) {
			u16 item = m[view->partner].items[slot];
			if (ITEM_ID(item)) {
				gsItemsTrade(owner, view->slot, view->item, m[view->partner].id, slot, item);
				taker = -1;
			}
		}
	} else if (chip >= 0 && chip < count && chip != view->owner && can) {
		if (view->give[chip] == ITEMS_GIVE_OK) {
			gsItemsGive(owner, view->slot, view->item, m[chip].id, _give(view, chip));
		} else if (view->give[chip] == ITEMS_GIVE_TRADE) {
			taker = m[chip].id;
			takerPage = 0;
		}
	}
}

/* _readItem va antes: si el objeto se acabo, ya ha cerrado esta pagina */
static void _readHeal(const u8* ram, const struct Member* m, int count, struct HealView* view) {
	int i;
	view->note = gsHealNote();
	if (!healing) {
		return;
	}
	view->owner = -1;
	for (i = 0; i < count; ++i) {
		if (m[i].id == healWith.member) {
			view->owner = i;
		}
	}
	if (view->owner < 0) {
		healing = false;
		return;
	}
	if (healWith.slot >= 0) {
		/* La cantidad va cambiando */
		healWith.id = m[view->owner].items[healWith.slot];
		view->kind = gsHealItem(healWith.id);
	} else {
		view->kind = gsHealSpell(healWith.id);
		view->cast = gsSpellsCanCast(ram, healWith.id);
	}
	if (!view->kind) {
		healing = false;
		return;
	}
	view->open = true;
	view->with.member = healWith.member;
	view->with.slot = healWith.slot;
	view->with.id = healWith.id;
	view->all = gsHealAll(&healWith);
	view->cost = gsHealCost(&healWith);
	view->busy = ram[GS_FLAGS] & GS_FLAGS_BUSY;
	view->castable = view->cast && m[view->owner].pp >= view->cost && m[view->owner].hp > 0;
	for (i = 0; i < count; ++i) {
		if (gsHealNeeds(ram, view->kind, m[i].id)) {
			view->needs |= 1 << i;
		}
	}
}

static bool _canHeal(const struct Member* m, const struct HealView* view) {
	return !view->busy && (view->with.slot >= 0 || (m[view->owner].pp >= view->cost && m[view->owner].hp > 0));
}

/* Donde acaban las fichas: grandes si son pocos */
static int _healTop(int count) {
	return count <= FEW ? (count + 1) / 2 * CARD_H : CHIP_Y(count + 1);
}

/* A quien curar */
static void _drawHeal(struct GUIFont* font, const struct Member* m, int count, const struct HealView* view) {
	bool can = _canHeal(m, view);
	bool item = view->with.slot >= 0;
	const struct Member* owner = &m[view->owner];
	char about[64];
	char text[64];
	int i;
	for (i = 0; i < count; ++i) {
		bool on = can && (view->all ? view->needs != 0 : view->needs >> i & 1);
		int x = CHIP_X(i);
		int y = CHIP_Y(i);
		if (count <= FEW) {
			y = (i >> 1) * CARD_H;
			gsUiPanel(x, y, CHIP_W, CARD_H, on ? BTN_ON : BTN_OFF);
			_drawCardBody(font, &m[i], x, y, CHIP_W, false);
			continue;
		}
		gsUiPanel(x, y, CHIP_W, CHIP_H, on ? BTN_ON : BTN_OFF);
		_face(font, &m[i], x + 6, y + 5, 19);
		if (view->kind == HEAL_HP || view->kind == HEAL_PP) {
			int value = view->kind == HEAL_PP ? m[i].pp : m[i].hp;
			int max = view->kind == HEAL_PP ? m[i].ppMax : m[i].hpMax;
			gsUiText(font, x + 31, y + 15, GUI_ALIGN_LEFT, on ? COL_TEXT : COL_OFF, "%s", m[i].name);
			gsUiText(font, x + 151, y + 15, GUI_ALIGN_RIGHT, max && value * 4 <= max ? COL_BAD : on ? COL_TEXT : COL_OFF, "%i/%i", value, max);
			gsUiBar(x + 31, y + 19, 120, value, max);
		} else {
			const char* status = _statusName(m[i].status & (view->kind == HEAL_REVIVE ? 1 : 6), 0);
			gsUiText(font, x + 31, y + 19, GUI_ALIGN_LEFT, on ? COL_TEXT : COL_OFF, "%s", m[i].name);
			gsUiText(font, x + 151, y + 19, GUI_ALIGN_RIGHT, status ? COL_TEXT : COL_OFF, "%s", status ? status : "Bien");
		}
	}
	_describe(item ? itemTexts + ITEM_ID(view->with.id) : spellTexts + view->with.id, about, sizeof(about));
	if (view->note) {
		snprintf(text, sizeof(text), "%s", healNotes[view->note]);
	} else if (view->busy) {
		strcpy(text, "Ahora no se puede");
	} else if (item) {
		snprintf(text, sizeof(text), gsT("%s tiene %i"), owner->name, ITEM_COUNT(view->with.id));
	} else {
		snprintf(text, sizeof(text), gsT("Cuesta %i PP. %s tiene %i"), view->cost, owner->name, owner->pp);
	}
	int y = _drawAbout(font, _healTop(count), item ? _itemName(ITEM_ID(view->with.id)) : gsSpellsName(view->with.id), about, text, view->note);
	if (item) {
		gsUiItem(gsItemsIcon(view->with.id), 10, y + 7);
	} else {
		gsUiSpell(gsSpellsIcon(view->with.id), 10, y + 7, true);
	}
	const char* hint = !view->needs ? "Nadie lo necesita" : view->all ? "Toca: cura a todos" : "Toca a quién curar";
	if (view->cast) {
		_button(font, 0, view->castable, "Lanzar");
		_hint(font, 1, 1, view->needs ? "Toca a quién" : "Todos bien");
	} else {
		_hint(font, 0, 2, hint);
	}
	gsUiBack(font, BUTTON_X(2), BUTTON_Y, BUTTON_W, BUTTON_H);
}

static void _touchHeal(int x, int y, const struct Member* m, int count, const struct HealView* view) {
	int chip = count > FEW ? _chipAt(x, y) : y < _healTop(count) ? y / CARD_H * 2 + (x >= CHIP_W) : -1;
	if (y >= BUTTON_Y - 2) {
		int button = x * 3 / 320;
		if (button == 2) {
			healing = false;
		} else if (button == 0 && view->castable) {
			gsSpellsCast(view->with.member, view->with.id);
		}
	} else if (chip >= 0 && chip < count && _canHeal(m, view) && (view->all ? view->needs != 0 : view->needs >> chip & 1)) {
		gsHealUse(&view->with, m[chip].id);
	}
}

static int _find(const int* ids, int count, int id) {
	int i;
	for (i = 0; i < count; ++i) {
		if (ids[i] == id) {
			return i;
		}
	}
	return -1;
}

static int _tabX(int i) {
	return i * 320 / TAB_MAX;
}

#define CHESTS_W 104
#define CHESTS_H 27

/* Sobre el mapa, en el rincon de abajo que no tape al grupo */
static int _chestsX(void) {
	return chestsLeft ? 8 : 312 - CHESTS_W;
}

static int _chestsY(const struct Views* views) {
	return (views->favorites.count ? FAVORITES_Y : TAB_Y) - 6 - CHESTS_H;
}

static void _touchGuide(int y);

static void _touch(const touchPosition* pos, const struct Member* m, const int* ids, int count, bool detail, const struct Views* views) {
	const struct ItemView* item = &views->item;
	int i, x, y, w;
	if (pos->py >= TAB_Y) {
		tab = pos->px * TAB_MAX / 320;
		_closePages();
	} else if (views->backups.open) {
		gsBackupsTouch(pos->px, pos->py);
	} else if (views->heal.open) {
		_touchHeal(pos->px, pos->py, m, count, &views->heal);
	} else if (views->chests.open) {
		gsChestsTouch(&views->chests, pos->px, pos->py);
	} else if (tab == TAB_MAP && views->favorites.count && pos->py >= FAVORITES_Y) {
		int member;
		unsigned spell;
		if (gsFavoritesTouch(&views->favorites, pos->px, &member, &spell)) {
			healing = true;
			healWith = (struct GsHealing) { member, -1, spell };
		}
	} else if (tab == TAB_MAP) {
		y = _chestsY(views);
		if (gsTowerOpened()) {
			gsMapTouch(pos->px, pos->py);
		} else if (pos->py >= y && pos->py < y + CHESTS_H && pos->px >= _chestsX() && pos->px < _chestsX() + CHESTS_W) {
			gsChestsShow(true);
		} else if (views->lost.here && pos->py >= y - CHESTS_H && pos->py < y && pos->px >= _chestsX() && pos->px < _chestsX() + CHESTS_W) {
			tab = TAB_DJINN;
			_closePages();
			backTab = TAB_MAP;
			listing = true;
			listPage = 0;
		} else {
			gsMapTouch(pos->px, pos->py);
		}
	} else if (views->bestiary.open) {
		gsBestiaryTouch(&views->bestiary, pos->px, pos->py);
	} else if (views->tower.open) {
		gsTowerPageTouch(&views->tower, pos->px, pos->py);
	} else if (views->guide.open) {
		_touchGuide(pos->py);
	} else if (tab == TAB_GAME) {
		gsQuickTouch(&views->quick, pos->px, pos->py);
	} else if (tab == TAB_ITEMS && item->slot >= 0) {
		_touchItem(pos->px, pos->py, m, count, item);
	} else if (tab == TAB_ITEMS) {
		int current = _find(ids, count, bag);
		if (current < 0) {
			current = 0;
		}
		if (pos->py < HEAD_H) {
			if (pos->px < ARROW_W) {
				bag = ids[(current + count - 1) % count];
			} else if (pos->px >= 320 - ARROW_W) {
				bag = ids[(current + 1) % count];
			}
		} else if (pos->py >= HEAD_H && pos->py < STRIP_Y) {
			i = (pos->py - HEAD_H) / ITEM_H * ITEM_COLUMNS + pos->px / ITEM_W;
			if (i < ITEM_SLOTS && ITEM_ID(m[current].items[i])) {
				bag = ids[current];
				picked = i;
				pickedId = ITEM_ID(m[current].items[i]);
				amount = 1;
				sure = false;
				taker = -1;
				comparing = false;
			}
		}
	} else if (views->battle.open) {
		if (pos->py >= STRIP_Y && pos->px >= TEAM_X) {
			partyShown = true;
		} else if (pos->py < _foesH(views->battle.count)) {
			/* A su ficha, si ya se le ha derrotado alguna vez */
			i = pos->py / _foeH(views->battle.count) * 2 + (pos->px >= 160);
			if (i >= views->battle.count) {
				i = views->battle.count - 1;
			}
			if (views->battle.foes[i].known) {
				gsBestiaryShowEnemy(views->battle.foes[i].enemy);
			}
		} else if (pos->py < STRIP_Y) {
			/* A la lista entera de invocaciones */
			tab = TAB_DJINN;
			_closePages();
			backTab = TAB_PARTY;
			summoning = true;
			summonPage = 0;
		}
	} else if (views->classes.open) {
		_touchClasses(pos->px, pos->py, &views->classes);
	} else if (tab == TAB_PARTY && detail) {
		if (pos->py >= STRIP_Y && pos->px >= SHORT_X) {
			selected = -1;
		} else if (pos->py < CARD_H) {
			if (count > 1 && (pos->px < SIDE_W + 6 || pos->px >= 320 - SIDE_W - 6)) {
				i = _find(ids, count, selected) + (pos->px < 160 ? count - 1 : 1);
				selected = bag = ids[i % count];
				gsSpellsReset();
			}
		} else if (pos->px >= CLASS_X - 6 && pos->py >= CARD_H + 8 && pos->py < CARD_H + 38) {
			char name[24];
			_className(m[_find(ids, count, selected)].class, name, sizeof(name));
			classing = name[0];
			classPage = -1;
			classPicked = -1;
		} else {
			unsigned spell = gsSpellsTouch(&views->spells, pos->px, pos->py);
			if (spell) {
				healing = true;
				healWith = (struct GsHealing) { selected, -1, spell };
			}
		}
	} else if (tab == TAB_PARTY) {
		for (i = 0; i < count; ++i) {
			_cardPos(i, count, &x, &y, &w);
			if (pos->px >= x && pos->px < x + w && pos->py >= y && pos->py < y + CARD_H) {
				/* En Objetos se vera el mismo */
				selected = bag = ids[i];
				gsSpellsReset();
			}
		}
	} else if (views->lost.open && views->extra.lost < 0) {
		_touchLostList(pos->px, pos->py, &views->lost);
	} else if (summoning) {
		_touchSummons(pos->px, pos->py, &views->extra);
	} else if (element >= 0 && views->extra.lost >= 0) {
		_touchLost(pos->px, pos->py);
	} else if (element >= 0 && views->djinn.planned) {
		_touchPlan(pos->px, pos->py, m, &views->djinn);
	} else if (element >= 0 && views->djinn.index >= 0) {
		_touchDjinn(pos->px, pos->py, m, count, &views->djinn);
	} else if (element >= 0) {
		if (pos->py >= STRIP_Y) {
			element = -1;
		} else if (pos->py >= ELEMENT_ROW_Y) {
			int row = (pos->py - ELEMENT_ROW_Y) / ELEMENT_ROW_H;
			i = row + (pos->px >= 160 ? ELEMENT_ROWS : 0);
			bool owned = !gsTowerInside();
			int j;
			for (j = 0; j < count; ++j) {
				owned |= m[j].held[element] >> i & 1;
			}
			/* Los que faltan en la torre no estan donde en el juego */
			if (row < ELEMENT_ROWS && i < djinnPerElement && owned) {
				/* Uno de los dos se descarta al leer: _readExtra, los que tiene alguien, y _readDjinn, los demas */
				djinn = lost = i;
				partner = -1;
				plan.open = false;
				hinted = false;
			}
		}
	} else if (pos->py >= 4 * ELEMENT_H) {
		if (pos->px >= 160 || gsTowerOpened()) {
			summoning = true;
			summonPage = 0;
		} else {
			listing = true;
			listPage = 0;
		}
	} else {
		for (i = 0; i < 4; ++i) {
			if (pos->py >= _elementY(i) && pos->py < _elementY(i) + ELEMENT_H) {
				element = i;
			}
		}
	}
}

#define GUIDE_ROWS 4

/* En la torre, ni los cofres ni los Djinn de la historia: solo el bestiario y las invocaciones */
static int _guideRows(void) {
	return gsTowerOpened() ? 2 : GUIDE_ROWS;
}

static int _guideRow(int n) {
	return gsTowerOpened() ? n * (GUIDE_ROWS - 1) : n;
}

static void _readGuide(const u8* ram, struct Views* views) {
	static struct GsSummon summons[GS_SUMMONS_MAX];
	struct GuideView* view = &views->guide;
	u8 standby[4];
	int i, done, total;
	view->open = true;
	view->foes = gsBestiaryCount(ram);
	total = gsChestsCount(&views->chests, &done);
	view->chests = done;
	view->chestsTotal = total;
	view->summonsTotal = gsSummonsRead(ram, summons, standby);
	for (i = 0; i < view->summonsTotal; ++i) {
		view->summons += summons[i].owned;
	}
}

/* Todo lo que se va completando, junto y a la vista */
static void _drawGuide(struct GUIFont* font, const struct Views* views) {
	const struct GuideView* view = &views->guide;
	const struct {
		const char* title;
		const char* text;
		enum GsCommand icon;
		int have, total; /* total 0: sin final conocido */
		bool known;
	} rows[GUIDE_ROWS] = {
		{ "Bestiario", "Los enemigos que has derrotado", CMD_MONSTER, view->foes, 0, gsBestiaryKnown() },
		{ "Cofres", "Lo que falta en cada lugar", CMD_ITEM, view->chests, view->chestsTotal, view->chestsTotal },
		{ "Djinn que faltan", "Dónde encontrar cada uno", CMD_DJINN, views->lost.total - views->lost.count, views->lost.total, true },
		/* En el primer juego se conocen todas desde el principio */
		{ "Invocaciones", "Los Djinn que pide cada una", CMD_SUMMON, membersBase == 0x520 ? view->summons : 0, membersBase == 0x520 ? view->summonsTotal : 0, view->summonsTotal },
	};
	int count = _guideRows();
	int n;
	for (n = 0; n < count; ++n) {
		int i = _guideRow(n);
		int y = n * TAB_Y / count;
		int h = (n + 1) * TAB_Y / count - y;
		bool all = rows[i].total && rows[i].have == rows[i].total;
		gsUiPanel(0, y, 320, h, rows[i].known ? BTN_ON : BTN_OFF);
		gsUiCommand(rows[i].icon, 14, y + (h - GS_COMMAND_SIDE) / 2, rows[i].known);
		gsUiTitle(font, 50, y + h / 2 - 2, GUI_ALIGN_LEFT, rows[i].known ? COL_TEXT : COL_OFF, rows[i].title);
		gsUiText(font, 50, y + h / 2 + 13, GUI_ALIGN_LEFT, rows[i].known ? COL_TEXT : COL_OFF, "%s", rows[i].known ? rows[i].text : "No disponible en esta versión");
		if (!rows[i].known) {
			continue;
		}
		if (rows[i].total) {
			gsUiText(font, 292, y + h / 2 + 4, GUI_ALIGN_RIGHT, all ? COL_GOOD : COL_GOLD, "%i/%i", rows[i].have, rows[i].total);
		} else if (rows[i].have) {
			gsUiText(font, 292, y + h / 2 + 4, GUI_ALIGN_RIGHT, COL_GOLD, "%i", rows[i].have);
		}
		gsUiArrow(301, y + h / 2 - 4, true);
	}
}

static void _touchGuide(int y) {
	switch (_guideRow(y * _guideRows() / TAB_Y)) {
	case 0:
		gsBestiaryShow(true);
		break;
	case 1:
		gsChestsShowPlaces();
		break;
	case 2:
		listing = true;
		listPage = 0;
		break;
	case 3:
		summoning = true;
		summonPage = 0;
		break;
	}
}

/* Todo lo que decide el aspecto del panel, salvo el mapa */
struct Shown {
	struct Member members[MEMBERS];
	const char* title;
	int count;
	int tab;
	int element;
	int selected;
	int bag;
	u32 coins;
	int turn;
	struct Views views;
};

/* true si ya esta pintado justo esto. Una vez por segundo se repinta de todos modos. */
static bool _unchanged(const struct Member* members, int count, int shown, int current, u32 coins, const struct Views* views) {
	static struct Shown last;
	static struct Shown now;
	static int age = 0;
	memset(&now, 0, sizeof(now));
	memcpy(now.members, members, count * sizeof(*members));
	now.title = gameTitle;
	now.count = count;
	now.tab = tab;
	now.element = element;
	now.selected = shown;
	now.bag = current;
	now.coins = coins;
	now.turn = tab == TAB_PARTY ? turn : 0;
	memcpy(&now.views, views, sizeof(now.views));
	if (++age < 60 && !memcmp(&now, &last, sizeof(now))) {
		return true;
	}
	age = 0;
	last = now;
	return false;
}

/* Los iconos del menu de los juegos, cada uno con su nombre debajo; el elegido, sobre un boton */
static void _drawTabs(struct GUIFont* font) {
	static const struct {
		const char* title;
		enum GsCommand icon;
	} tabs[TAB_MAX] = {
		{ "Grupo", CMD_STATUS }, { "Djinn", CMD_DJINN }, { "Objetos", CMD_ITEM }, { "Mapa", CMD_ROUTE }, { "Guía", CMD_GUIDE }, { "Partida", CMD_SAVE },
	};
	bool tower = gsTowerOpened();
	int i;
	for (i = 0; i < TAB_MAX; ++i) {
		int x = _tabX(i);
		int w = _tabX(i + 1) - x;
		bool on = i == (int) tab;
		if (on) {
			/* Un marco fino: el de los botones taparia el icono y el nombre */
			gsRect(x, TAB_Y, w, 240 - TAB_Y, COL_TEXT);
			gsRect(x + 1, TAB_Y + 1, w - 2, 240 - TAB_Y - 2, 0xFF6B4900);
			gsRect(x + 1, TAB_Y + 1, w - 3, 240 - TAB_Y - 3, 0xFFBD8108);
		}
		gsUiCommand(tower && i == TAB_GUIDE ? CMD_FIGHT : tabs[i].icon, x + (w - GS_COMMAND_SIDE) / 2, TAB_Y + 1, true);
		gsUiText(font, x + w / 2, gsUiSkinned() ? TAB_Y + 32 : TAB_Y + 22, GUI_ALIGN_HCENTER, on ? COL_GOLD : COL_LABEL, "%s", i == TAB_PARTY && fighting ? "Combate" : tower && i == TAB_GUIDE ? "Torre" : tower && i == TAB_GAME ? "Ajustes" : tabs[i].title);
	}
}

/* Solo lo de la pestaña abierta */
static void _readViews(const u8* ram, const struct Member* m, int count, int current, int shown, struct Views* views) {
	memset(views, 0, sizeof(*views));
	views->djinn.index = -1;
	views->extra.lost = -1;
	views->item.slot = -1;
	gsBackupsRead(&views->backups);
	if (!count) {
		return;
	}
	if (tab == TAB_PARTY && shown >= 0 && classing) {
		_readClasses(m, count, shown, &views->classes);
	} else if (tab == TAB_PARTY && shown >= 0) {
		gsSpellsRead(ram, m[shown].id, &views->spells);
	} else if (tab == TAB_PARTY && fighting && !partyShown && !healing) {
		gsBestiaryRead(ram, &views->bestiary);
		if (!views->bestiary.open) {
			_readBattle(ram, m, count, &views->battle);
		}
	} else if (tab == TAB_MAP) {
		gsFavoritesRead(ram, &views->favorites);
		gsChestsRead(ram, place, &views->chests);
		_readLost(ram, m, count, &views->lost);
	} else if (tab == TAB_GAME) {
		gsQuickRead(ram, &views->quick);
	} else if (tab == TAB_GUIDE && !listing && !summoning) {
		gsBestiaryRead(ram, &views->bestiary);
		gsChestsRead(ram, place, &views->chests);
		_readLost(ram, m, count, &views->lost);
		if (!views->bestiary.open && !views->chests.open) {
			gsTowerPageRead(&views->tower);
		}
		if (!views->bestiary.open && !views->chests.open && !views->tower.open) {
			_readGuide(ram, views);
		}
	} else if (tab == TAB_DJINN || tab == TAB_GUIDE) {
		_readExtra(ram, m, count, &views->extra);
		_readLost(ram, m, count, &views->lost);
		_readDjinn(ram, m, count, &views->djinn);
	} else if (tab == TAB_ITEMS) {
		_readItem(ram, m, count, current, &views->item);
		gsBestiaryRead(ram, &views->bestiary);
	}
	_readHeal(ram, m, count, &views->heal);
}

bool gsPanelDraw(struct mCore* core, struct GUIFont* font, bool keep) {
	if (!ready || !gameTitle) {
		return false;
	}
	size_t size = 0;
	const u8* ram = core->getMemoryBlock(core, GBA_REGION_EWRAM, &size);
	if (!ram || size < membersBase + MEMBERS * MEMBER_STRIDE) {
		return false;
	}

	static struct Member members[MEMBERS];
	int ids[MEMBERS] = { 0 };
	int count = 0;
	int i;
	/* En la pantalla de titulo ya hay un grupo de ejemplo, pero ninguna escena */
	bool playing = (s16) _u16(&ram[sceneOffset]) > 1;
	for (i = 0; playing && i < MEMBERS; ++i) {
		const u8* p = &ram[membersBase + i * MEMBER_STRIDE];
		if (!(ram[JOINED_FLAGS] & (1 << i)) || !p[OFF_NAME] || p[OFF_LEVEL] < 1 || p[OFF_LEVEL] > 99) {
			continue;
		}
		_readMember(p, &members[count]);
		members[count].id = i;
		ids[count] = i;
		++count;
	}

	/* Al empezar un combate se enseña, y al acabar se vuelve a lo de antes */
	static struct Foe foes[FOES];
	int foeCount = count ? _readFoes(ram, foes) : 0;
	bool battle = foeCount;
	_watchFoes(foes, foeCount);
	if (battle != fighting) {
		fighting = battle;
		if (battle) {
			tabBefore = tab;
			tab = TAB_PARTY;
			_closePages();
		} else if (tab == TAB_PARTY) {
			tab = tabBefore;
			_closePages();
		}
	}

	/* Alli hay dos Djinn mas de cada elemento */
	if (membersBase == 0x520) {
		djinnPerElement = gsTowerInside() ? DJINN_MAX : DJINN_GAME;
	}
	/* Al entrar en la torre se enseña como va */
	static bool climbing = false;
	if (climbing != gsTowerInside()) {
		climbing = gsTowerInside();
		if (climbing) {
			tab = TAB_GUIDE;
		}
		_closePages();
	}

	/* Tras un jefe, a su recompensa o al resumen, este donde este */
	static bool called = false;
	if (!battle && called != gsTowerCalls()) {
		called = !called;
		if (called) {
			tab = TAB_GUIDE;
			_closePages();
		}
	}

	static struct Views views;
	int current = _find(ids, count, bag);
	if (current < 0) {
		current = 0;
	}
	int shown = _find(ids, count, selected);
	place = tab == TAB_MAP || tab == TAB_DJINN || tab == TAB_GUIDE ? gsMapPlace(core) : -1;
	_readViews(ram, members, count, current, shown, &views);
	turn = 0;
	for (i = 0; i < count; ++i) {
		if (members[i].status & (members[i].status - 1)) {
			turn = osGetTime() / 1500 & 0xFFFF;
		}
	}
	for (i = 0; i < views.battle.count; ++i) {
		if (views.battle.foes[i].status & (views.battle.foes[i].status - 1)) {
			turn = osGetTime() / 1500 & 0xFFFF;
		}
	}

	bool touching = hidKeysHeld() & KEY_TOUCH;
	if (touching && !wasTouching) {
		touchPosition pos;
		hidTouchRead(&pos);
		if (count) {
			_touch(&pos, members, ids, count, shown >= 0, &views);
		} else if (views.backups.open) {
			gsBackupsTouch(pos.px, pos.py);
		} else if (gsBackupsCount() && pos.py >= BACKUPS_Y) {
			gsBackupsShow(true);
		}
		current = _find(ids, count, bag);
		if (current < 0) {
			current = 0;
		}
		shown = _find(ids, count, selected);
		_readViews(ram, members, count, current, shown, &views);
	}
	if (touching && wasTouching) {
		touchPosition pos;
		hidTouchRead(&pos);
		gsMapDrag(pos.px, pos.py);
	} else if (!touching) {
		gsMapRelease();
	}
	wasTouching = touching;

	u32 coins = _u32(&ram[COINS]);
	bool same = _unchanged(members, count, shown, current, coins, &views);
	if (keep && same && (!count || tab != TAB_MAP || views.chests.open)) {
		return true;
	}

	gsUiClear(320);
	if (views.backups.open) {
		gsBackupsDraw(font, &views.backups);
		if (count) {
			_drawTabs(font);
		}
		return true;
	}
	if (!count) {
		int faces = djinnPerElement > 9 ? 8 : 4;
		int x = 160 - faces * 18;
		gsUiWindow(0, 62, 320, 116);
		for (i = 0; i < faces; ++i) {
			/* En el segundo, primero sus protagonistas */
			gsRect(x + i * 36 + 1, 77, GS_FACE_SIDE + 2, GS_FACE_SIDE + 2, COL_BLACK);
			gsUiFace(font, faces > 4 ? i ^ 4 : i, x + i * 36 + 2, 78, GS_FACE_SIDE);
		}
		gsUiTitle(font, 160, 138, GUI_ALIGN_HCENTER, COL_TEXT, gsTowerOpened() ? "Torre de Weyard" : gameTitle);
		gsUiText(font, 160, 158, GUI_ALIGN_HCENTER, gsTowerOpened() ? COL_GOLD : COL_LABEL, gsTowerOpened() ? "Preparando la torre..." : "Empieza o carga una partida");
		if (gsBackupsCount()) {
			gsUiButton(font, 90, BACKUPS_Y, 140, STRIP_H, BTN_ON, "Copias de seguridad");
		}
		return true;
	}

	if (views.heal.open) {
		_drawHeal(font, members, count, &views.heal);
	} else if (views.battle.open) {
		_drawBattle(font, &views.battle);
	} else if (views.bestiary.open) {
		gsBestiaryDraw(font, &views.bestiary);
	} else if (views.classes.open && views.classes.picked >= 0) {
		_drawClass(font, &members[shown], &views.classes);
	} else if (views.classes.open) {
		_drawClasses(font, &members[shown], &views.classes);
	} else if (tab == TAB_PARTY && shown >= 0) {
		_drawDetail(font, &members[shown], count > 1, &views.spells);
	} else if (tab == TAB_PARTY) {
		_drawParty(font, members, count);
	} else if (views.chests.open) {
		gsChestsDraw(font, &views.chests);
	} else if (tab == TAB_MAP) {
		int buttons = gsTowerOpened() ? 0 : CHESTS_H * (views.lost.here ? 2 : 1);
		gsMapCover(_chestsX(), _chestsY(&views) + CHESTS_H - buttons, CHESTS_W, buttons);
		gsMapDraw(core, font, views.favorites.count ? FAVORITES_Y : TAB_Y);
		if (views.favorites.count) {
			gsFavoritesDraw(font, &views.favorites);
		}
		if (gsMapPinIn(_chestsX(), _chestsY(&views) + CHESTS_H - buttons, CHESTS_W, buttons)) {
			chestsLeft = !chestsLeft;
		}
		if (buttons) {
			gsChestsButton(font, &views.chests, _chestsX(), _chestsY(&views), CHESTS_W, CHESTS_H);
		}
		if (buttons > CHESTS_H) {
			gsUiButton(font, _chestsX(), _chestsY(&views) - CHESTS_H, CHESTS_W, CHESTS_H, BTN_ON, "Djinn aquí");
		}
	} else if (views.tower.open) {
		gsTowerPageDraw(font, &views.tower);
	} else if (views.guide.open) {
		_drawGuide(font, &views);
	} else if (tab == TAB_GAME) {
		gsQuickDraw(font, &views.quick);
	} else if (tab == TAB_ITEMS && views.item.slot >= 0) {
		if (views.item.comparing) {
			_drawComparing(font, members, count, &views.item);
		} else if (views.item.partner >= 0) {
			_drawSwap(font, members, &views.item);
		} else {
			_drawItem(font, members, count, &views.item);
		}
	} else if (tab == TAB_ITEMS) {
		_drawItems(font, &members[current], count > 1, coins, views.item.note, views.heal.note);
	} else if (views.lost.open && views.extra.lost < 0) {
		_drawLostList(font, &views.lost);
	} else if (views.extra.summoning) {
		_drawSummons(font, &views.extra);
	} else if (views.extra.lost >= 0) {
		_drawLost(font, &views.extra);
	} else if (views.djinn.index >= 0) {
		if (views.djinn.planned) {
			_drawPlan(font, members, &views.djinn);
		} else if (views.djinn.partner >= 0) {
			_drawTrade(font, members, &views.djinn);
		} else {
			_drawDjinn(font, members, count, &views.djinn);
		}
	} else if (element >= 0) {
		_drawElement(font, members, count);
	} else {
		_drawElements(font, members, count);
	}
	_drawTabs(font);
	return true;
}
