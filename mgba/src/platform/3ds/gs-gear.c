/* Lo inventado para la torre de Project Weyard. Los datos los escribe tools/torre/pisos.py en
 * gs-towergear.h y gs-towerfloors.h. Direcciones: ver docs/RAM_MAP.md.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include "gs-gear.h"

#include "gs-region.h"
#include "gs-text.h"

#include <string.h>

/* Relleno libre del final de la ROM. Detras, hasta 0xFC0000, va gs-towerhub.c, que confia en esta
 * comprobacion; gs-transfer.c usa los ultimos 0x2000. */
#define FREE_AT 0xF7A000
#define FREE_END 0xFA8000
#define FREE_CHECKED 0xFC0000
#define ROM_SIZE 0x1000000

#define ITEMS 0xB2364
#define ITEM_SIZE 44
#define ITEM_COUNT 461
#define BOOST_PRICE 5000
#define ITEM_OFF_TYPE 2
#define ITEM_OFF_EQUIP 4
#define ITEM_OFF_ICON 6
#define ITEM_OFF_ATTACK 8
#define ITEM_OFF_DEFENSE 10
#define ITEM_OFF_UNLEASH_CHANCE 11
#define ITEM_OFF_UNLEASH 14
#define ITEM_OFF_ELEMENT 20
#define ITEM_OFF_EFFECTS 24
#define UNLEASH_CHANCE 7 /* 35 % */

#define ABILITIES 0xB7C14
#define ABILITY_SIZE 12
#define ABILITY_COUNT 734
#define DJINN 0xC6BB0
#define DJINN_SIZE 12
#define FIRST_DJINNI 300

#define DJINNI -1

#define ICONS 370 /* los del juego; detras, los nuestros */
#define ICON_PIXELS 256
#define ICON_REFS 4

enum { TYPE_WEAPON = 1, TYPE_ARMOR = 2 };

struct Piece {
	uint16_t item;
	uint8_t type;
	uint8_t users;
	uint16_t attack;
	uint8_t defense;
	uint16_t unleash;
	uint8_t element;
	uint16_t floor; /* donde se consigue */
	uint8_t effects[4][2];
	const char* names[2]; /* con el codigo de articulo del juego delante */
	const char* texts[2];
};

struct Power {
	uint16_t ability;
	uint16_t like; /* de quien es la animacion */
	uint8_t row[4]; /* blanco, clase, elemento y efecto */
	uint16_t icon;
	uint8_t reach;
	uint8_t pp;
	uint16_t strength;
	int8_t who;
	uint8_t level;
	int8_t stats[6]; /* de los Djinn: PV, PP, ataque, defensa, agilidad y suerte */
	const char* names[2];
	const char* texts[2];
};

#include "gs-towergear.h"

#define GS_ONLY_STOCKS
#include "gs-towerfloors.h"

static const uint32_t iconTables[2] = { 0x4EB58, 0x4ED4C };
static const uint32_t iconRefs[2][ICON_REFS] = { { 0x3D4CC, 0x3D67C, 0x3D8A0, 0x3D988 }, { 0x3D52C, 0x3D6DC, 0x3D900, 0x3D9E8 } };
/* Que se ve al usar cada Psinergia, y como se colocan los demas mientras */
static const uint32_t showTables[2] = { 0x128C50, 0x128C68 };
static const uint32_t stageTables[2] = { 0x128970, 0x128988 };

/* A Barbamuerta, de Golden Sun, este juego no le dejo dibujo: el de un pirata, con color de fantasma */
static const uint32_t spriteTables[2] = { 0x130D0C, 0x130D24 };
#define GHOST_PIRATE (350 + 8)
static const uint8_t ghostSprite[4] = { 0x3E, 0x02, 0x82, 0x26 };

static uint8_t* cart = NULL;
static uint32_t rows;
static uint32_t abilities;
static uint16_t prices[ITEM_COUNT]; /* los de fuera */
static int16_t attacks[ITEM_COUNT];
static int8_t defenses[ITEM_COUNT];
static uint8_t forged[ITEM_COUNT];
#define FORGE_PART 5 /* tanto por ciento de cada mejora */
#define DEFENSE_MOST 127
static bool opened = false;

static int _u16(const uint8_t* p) {
	return p[0] | p[1] << 8;
}

static uint32_t _u32(const uint8_t* p) {
	return _u16(p) | (uint32_t) _u16(p + 2) << 16;
}

static void _put16(uint8_t* p, int value) {
	p[0] = value;
	p[1] = value >> 8;
}

static void _put32(uint8_t* p, uint32_t value) {
	_put16(p, value);
	_put16(p + 2, value >> 16);
}

static uint8_t* _row(int item) {
	return &cart[rows + item * ITEM_SIZE];
}

static bool _blank(const uint8_t* p, size_t size) {
	size_t i;
	for (i = 0; i < size; ++i) {
		if (p[i]) {
			return false;
		}
	}
	return true;
}

/* --- Textos --- */

#define TEXTS ((GS_GEAR + GS_POWERS) * 2)

/* Los textos van por grupos de 256, y cada grupo se copia una vez con todos sus cambios */
static uint32_t _writeTexts(uint32_t at, int region, const struct GsRegionTexts* texts) {
	static struct GsTextChange all[TEXTS];
	static struct GsTextChange group[TEXTS];
	bool done[TEXTS] = { false };
	int count = 0;
	int i, j;
	for (i = 0; i < GS_GEAR; ++i) {
		all[count++] = (struct GsTextChange) { texts->items + pieces[i].item, pieces[i].names[region] };
		all[count++] = (struct GsTextChange) { texts->itemTexts + pieces[i].item, pieces[i].texts[region] };
	}
	for (i = 0; i < GS_POWERS; ++i) {
		all[count++] = (struct GsTextChange) { texts->spells + powers[i].ability, powers[i].names[region] };
		if (*powers[i].texts[region]) { /* los golpes de las armas no tienen ficha */
			all[count++] = (struct GsTextChange) { texts->spellTexts + powers[i].ability, powers[i].texts[region] };
		}
	}
	const int total = count;
	for (i = 0; i < total; ++i) {
		count = 0;
		if (done[i]) {
			continue;
		}
		for (j = i; j < total; ++j) {
			if (all[j].message >> 8 == all[i].message >> 8) {
				group[count++] = all[j];
				done[j] = true;
			}
		}
		size_t used = gsTextReplace(cart, at, FREE_END - at, group, count);
		if (!used) {
			return 0;
		}
		at += (used + 3) & ~3;
	}
	return at;
}

/* --- Iconos --- */

static void _bits(uint8_t* to, unsigned* at, const char* bits) {
	for (; *bits; ++bits, ++*at) {
		if (*bits == '1') {
			to[*at >> 3] |= 1 << (*at & 7);
		}
	}
}

/* Como los guarda el juego: 0 repite el color, y 1 y un numero trae el que ocupa ese puesto entre los
 * usados. Devuelve los bytes. */
static unsigned _pack(const uint8_t* pixels, uint8_t* to) {
	static const char* const places[17] = {
		"", "00", "010", "011", "100", "101", "110", "11100", "11101", "11110", "1111100", "1111101", "1111110",
		"111111100", "111111101", "111111110", "111111111",
	};
	uint8_t queue[16];
	unsigned at = 0;
	int i, j;
	for (i = 0; i < 16; ++i) {
		queue[i] = i;
	}
	for (i = 0; i < ICON_PIXELS; ++i) {
		int ink = pixels[i];
		if (queue[0] == ink) {
			_bits(to, &at, "0");
			continue;
		}
		for (j = 1; queue[j] != ink; ++j) {}
		_bits(to, &at, "1");
		_bits(to, &at, places[j]);
		memmove(&queue[1], queue, j);
		queue[0] = ink;
	}
	_bits(to, &at, "1");
	_bits(to, &at, places[16]);
	return (at + 7) >> 3;
}

/* La tabla se copia a un sitio con hueco para los nuestros */
static uint32_t _writeIcons(uint32_t at, int region) {
	const uint32_t old = iconTables[region];
	const uint32_t table = at;
	int i;
	for (i = 0; i < ICON_REFS; ++i) {
		if (_u32(&cart[iconRefs[region][i]]) != 0x08000000 + old) {
			return 0;
		}
	}
	memcpy(&cart[table], &cart[old], ICONS * 4);
	at += (ICONS + GS_GEAR) * 4;
	for (i = 0; i < GS_GEAR; ++i) {
		uint8_t pixels[ICON_PIXELS];
		int j;
		if (at + ICON_PIXELS * 2 > FREE_END) {
			return 0;
		}
		for (j = 0; j < ICON_PIXELS; ++j) {
			pixels[j] = drawings[i][j >> 1] >> (j & 1) * 4 & 0xF;
		}
		_put32(&cart[table + (ICONS + i) * 4], 0x08000000 + at);
		at += (_pack(pixels, &cart[at]) + 3) & ~3;
	}
	for (i = 0; i < ICON_REFS; ++i) {
		_put32(&cart[iconRefs[region][i]], 0x08000000 + table);
	}
	return at;
}

/* --- Datos --- */

static void _writePiece(int which) {
	const struct Piece* p = &pieces[which];
	uint8_t* row = _row(p->item);
	int i;
	memset(row, 0, ITEM_SIZE); /* algunas eran llaves y materiales de la historia */
	row[ITEM_OFF_TYPE] = p->type;
	_put16(&row[ITEM_OFF_EQUIP], p->users);
	_put16(&row[ITEM_OFF_ICON], ICONS + which);
	_put16(&row[ITEM_OFF_ATTACK], p->attack);
	row[ITEM_OFF_DEFENSE] = p->defense;
	_put32(&row[ITEM_OFF_ELEMENT], p->element);
	if (p->unleash) {
		row[ITEM_OFF_UNLEASH_CHANCE] = UNLEASH_CHANCE;
		_put16(&row[ITEM_OFF_UNLEASH], p->unleash);
	}
	for (i = 0; i < 4; ++i) {
		row[ITEM_OFF_EFFECTS + i * 4] = p->effects[i][0];
		row[ITEM_OFF_EFFECTS + i * 4 + 1] = p->effects[i][1];
	}
}

static void _writePower(const struct Power* p, int region, uint32_t djinn) {
	uint8_t* row = &cart[abilities + p->ability * ABILITY_SIZE];
	memset(row, 0, ABILITY_SIZE);
	memcpy(row, p->row, sizeof(p->row));
	_put16(&row[4], p->icon);
	row[8] = p->reach;
	row[9] = p->pp;
	_put16(&row[10], p->strength);
	memcpy(&cart[showTables[region] + p->ability * 4], &cart[showTables[region] + p->like * 4], 4);
	cart[stageTables[region] + p->ability] = cart[stageTables[region] + p->like];
	if (p->who == DJINNI) {
		row = &cart[djinn + (p->ability - FIRST_DJINNI) * DJINN_SIZE];
		_put16(row, p->ability);
		memcpy(&row[4], p->stats, sizeof(p->stats));
	}
}

static bool _free(const uint8_t* rom) {
	int i;
	if (!_blank(&rom[FREE_AT], FREE_CHECKED - FREE_AT)) {
		return false;
	}
	for (i = 0; i < GS_POWERS; ++i) {
		if (powers[i].who != DJINNI && !_blank(&rom[abilities + powers[i].ability * ABILITY_SIZE], ABILITY_SIZE)) {
			return false;
		}
	}
	return true;
}

bool gsGearLoadGame(int game, uint8_t* rom, size_t romSize) {
	static const char mark[8] = "WEYARD5";
	const struct GsRegionTexts* texts;
	int region, i;
	if (game != 2 || !rom || romSize != ROM_SIZE || (region = gsRegion(rom)) < 0 || !(texts = gsRegionTexts(rom, game))) {
		cart = NULL;
		return false;
	}
	rows = gsRegionData(rom, game, ITEMS);
	abilities = gsRegionData(rom, game, ABILITIES);
	/* Al volver de la pausa la ROM sigue ya preparada: lo dice el propio hueco */
	if (!memcmp(&rom[FREE_AT], mark, sizeof(mark))) {
		cart = rom;
		return true;
	}
	cart = NULL;
	opened = false;
	/* La primera de las tablas de animaciones: la de atacar no tiene, y la de Temblor si */
	if (!_free(rom) || _u32(&rom[showTables[region] + 300 * 4]) != 0x4068 || rom[stageTables[region] + 317] != 6) {
		return false;
	}
	cart = rom;
	uint32_t at = _writeTexts(FREE_AT + sizeof(mark), region, texts);
	at = at ? _writeIcons(at, region) : 0;
	if (!at) {
		cart = NULL;
		return false;
	}
	for (i = 0; i < GS_GEAR; ++i) {
		_writePiece(i);
	}
	for (i = 0; i < GS_POWERS; ++i) {
		_writePower(&powers[i], region, gsRegionData(rom, game, DJINN));
	}
	if (!_u32(&rom[spriteTables[region] + GHOST_PIRATE * 8])) {
		memcpy(&rom[spriteTables[region] + GHOST_PIRATE * 8], ghostSprite, sizeof(ghostSprite));
	}
	memcpy(&rom[FREE_AT], mark, sizeof(mark));
	return true;
}

/* --- La tienda --- */

/* Un piso paga 10 + 5 por piso: el equipo de cuatro cuesta algo mas de lo que da un tramo entero */
static int _worth(int item, int part) {
	static const struct {
		uint16_t item;
		uint16_t price;
	} remedies[] = { { 180, 6 }, { 187, 10 }, { 181, 40 }, { 182, 110 }, { 183, 260 }, { 186, 180 }, { 189, 300 }, { 190, 900 } };
	unsigned i;
	for (i = 0; i < sizeof(remedies) / sizeof(*remedies); ++i) {
		if (remedies[i].item == item) {
			return remedies[i].price;
		}
	}
	int pay = 10 + 5 * (part * 10 + 5);
	int type = _row(item)[ITEM_OFF_TYPE];
	return pay * (type == TYPE_WEAPON ? 15 : type == TYPE_ARMOR ? 12 : 8) / 10;
}

void gsGearOpen(bool open) {
	int part, i;
	if (!cart || open == opened) {
		return;
	}
	opened = open;
	for (i = 0; i < ITEM_COUNT; ++i) {
		if (open) {
			prices[i] = _u16(_row(i));
			attacks[i] = _u16(&_row(i)[ITEM_OFF_ATTACK]);
			defenses[i] = _row(i)[ITEM_OFF_DEFENSE];
			forged[i] = 0;
		} else {
			_put16(_row(i), prices[i]);
			_put16(&_row(i)[ITEM_OFF_ATTACK], attacks[i]);
			_row(i)[ITEM_OFF_DEFENSE] = defenses[i];
		}
	}
	if (!open) {
		return;
	}
	for (part = 0; part < GS_STOCK_PARTS; ++part) {
		for (i = 0; i < GS_TOWER_STOCK && stocks[part][i]; ++i) {
			_put16(_row(stocks[part][i]), _worth(stocks[part][i], part));
		}
	}
	for (i = 0; i < GS_GEAR; ++i) {
		_put16(_row(pieces[i].item), _worth(pieces[i].item, pieces[i].floor / 10));
	}
}

/* Un tanto por ciento de lo suyo por mejora, y al menos un punto */
static int _better(int base, int level) {
	int more = (base * level * FORGE_PART + 50) / 100;
	return base <= 0 ? base : base + (more < level ? level : more);
}

void gsGearForge(int item, int level) {
	if (!opened || item <= 0 || item >= ITEM_COUNT || level < 0 || level > GS_FORGE_MOST) {
		return;
	}
	int defense = _better(defenses[item], level);
	forged[item] = level;
	_put16(&_row(item)[ITEM_OFF_ATTACK], _better(attacks[item], level));
	_row(item)[ITEM_OFF_DEFENSE] = defense > DEFENSE_MOST ? DEFENSE_MOST : defense;
}

int gsGearForged(int item) {
	return opened && item > 0 && item < ITEM_COUNT ? forged[item] : 0;
}

bool gsGearForgeNext(int item, int* more, bool* attack, int* price) {
	if (!opened || item <= 0 || item >= ITEM_COUNT || (attacks[item] <= 0 && defenses[item] <= 0) || forged[item] >= GS_FORGE_MOST) {
		return false;
	}
	int level = forged[item];
	*attack = attacks[item] > defenses[item]; /* suben los dos, pero se cuenta el principal */
	int base = *attack ? attacks[item] : defenses[item];
	*more = _better(base, level + 1) - _better(base, level);
	*price = _u16(_row(item)) * (level + 1) / 2;
	return true;
}

void gsGearBoosts(bool dear) {
	int item;
	for (item = GS_BOOST_FIRST; opened && item <= GS_BOOST_LAST; ++item) {
		_put16(_row(item), dear ? BOOST_PRICE : prices[item]);
	}
}

int gsGearStock(int part, uint16_t items[GS_TOWER_STOCK]) {
	int count = 0;
	if (part >= 0 && part < GS_STOCK_PARTS) {
		for (; count < GS_TOWER_STOCK && stocks[part][count]; ++count) {
			items[count] = stocks[part][count];
		}
	}
	return count;
}

int gsGearPiece(int which) {
	return pieces[which].item;
}

int gsGearFloor(int which) {
	return pieces[which].floor;
}

const struct GsPower* gsGearPower(int which) {
	static struct GsPower power;
	power = (struct GsPower) { powers[which].ability, powers[which].who, powers[which].level };
	return &power;
}

void gsGearStats(int item, struct GsGearStats* stats) {
	int i;
	memset(stats, 0, sizeof(*stats));
	if (!cart || item <= 0 || item >= ITEM_COUNT) {
		return;
	}
	const uint8_t* row = _row(item);
	stats->kind = row[ITEM_OFF_TYPE];
	stats->price = _u16(row);
	stats->attack = (int16_t) _u16(&row[ITEM_OFF_ATTACK]);
	stats->defense = (int8_t) row[ITEM_OFF_DEFENSE];
	stats->forged = gsGearForged(item);
	stats->users = row[ITEM_OFF_EQUIP];
	stats->unleash = row[ITEM_OFF_UNLEASH_CHANCE] ? _u16(&row[ITEM_OFF_UNLEASH]) : 0;
	/* Los grandes van partidos en dos: aqui, juntos */
	int j, count = 0;
	for (i = 0; i < 4; ++i) {
		int kind = row[ITEM_OFF_EFFECTS + i * 4];
		for (j = 0; j < count && stats->effects[j].kind != kind; ++j) {}
		if (kind) {
			count += j == count;
			stats->effects[j].kind = kind;
			stats->effects[j].amount += (int8_t) row[ITEM_OFF_EFFECTS + i * 4 + 1];
		}
	}
}
