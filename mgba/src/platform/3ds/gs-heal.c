/* Curar desde el panel con objetos o Psinergias (proyecto GoldenSun3DS).
 *
 * Sigue las mismas reglas que el menu de los juegos: el objeto cura lo que dice su ficha y la
 * Psinergia depende del poder de quien la lanza; si no cambia nada, no se gasta nada. Las cuentas
 * las hacen las rutinas del propio juego. Direcciones: ver docs/RAM_MAP.md.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include "gs-heal.h"

#include "gs-call.h"
#include "gs-region.h"

#include <mgba/core/core.h>
#include <mgba/internal/gba/memory.h>

#define MEMBERS 8
#define MEMBER_STRIDE 0x14C
#define JOINED_FLAGS 0x40
#define SLOTS 15
#define OFF_HP_MAX 0x34
#define OFF_PP_MAX 0x36
#define OFF_HP 0x38
#define OFF_PP 0x3A
#define OFF_ELEMENTS 0x48 /* poder y resistencia de cada elemento */
#define OFF_SPELLS 0x58
#define SPELL_SLOTS 32
#define OFF_ITEMS 0xD8
#define OFF_POISON 305

#define SPELL_IDS 734 /* las del segundo juego; el primero tiene 519 */
#define SPELL_MASK 0x3FFF
#define SPELL_IN_MENU 0x40
#define SPELL_ALL 255
#define FORMULA(FLAGS) ((FLAGS) & 0xF)
#define FORMULA_HP 1
#define FORMULA_PP 11
#define EFFECT_POISON 3
#define EFFECT_REVIVE 5
#define NO_ELEMENT 4
#define BASE_POWER 100
#define MULTIPLIER_ONE 256

#define ITEM_SIZE 0x2C
#define ITEM_TOTAL 0x200
#define ITEM_ID(ITEM) ((ITEM) & 0x1FF)
#define ITEM_OFF_TYPE 2
#define ITEM_OFF_USE 12
#define ITEM_OFF_SPELL 40
#define USE_CONSUMED 1
#define USE_EMPTIES 4
#define HERMES_WATER 184
#define EMPTY_BOTTLE 185

#define PATIENCE 45 /* fotogramas que se espera a que el juego este en calma */
#define NOTE_FRAMES 120

enum { CALL_CALCULATE, CALL_GAUGES, CALL_RECOVERY, CALL_REMOVE, CALL_MAX };

static const struct {
	uint32_t items;
	uint32_t spells;
	uint32_t spellSize;
	uint32_t members;
	/* Entrada de la tabla de saltos de la ROM y la rutina que tiene que haber en ella */
	struct {
		uint32_t entry;
		uint32_t address;
	} calls[CALL_MAX];
} games[2] = {
	{ 0x7B6A8, 0x7EE58, 16, 0x500, {
		[CALL_CALCULATE] = { 0x77000 + 2 * 8, 0x08077429 },
		[CALL_GAUGES] = { 0x77000 + 37 * 8, 0x0807822D },
		[CALL_RECOVERY] = { 0x77000 + 50 * 8, 0x08079C5D },
		[CALL_REMOVE] = { 0x77000 + 11 * 8, 0x080788C5 },
	} },
	{ 0xB2364, 0xB7C14, 12, 0x520, {
		[CALL_CALCULATE] = { 0xAD000 + 1 * 8, 0x080AD3F9 },
		[CALL_GAUGES] = { 0xAD000 + 26 * 8, 0x080AEA31 },
		[CALL_RECOVERY] = { 0xAD000 + 39 * 8, 0x080B0409 },
		[CALL_REMOVE] = { 0xAD000 + 10 * 8, 0x080AF149 },
	} },
};

static uint32_t calls[CALL_MAX]; /* las rutinas en la ROM cargada */
static int version = -1; /* fila de games; -1 si no se puede curar */
static const uint8_t* items;
static const uint8_t* spells;

static struct {
	bool pending;
	struct GsHealing with;
	int target;
	int patience;
} ask;

static enum GsHealNote note;
static int noteFrames;

static int _s16(const uint8_t* p) {
	return (int16_t) (p[0] | (p[1] << 8));
}

static void _put16(uint8_t* p, int value) {
	p[0] = value;
	p[1] = value >> 8;
}

static const uint8_t* _spell(uint16_t id) {
	return &spells[(id & SPELL_MASK) % SPELL_IDS * games[version].spellSize];
}

static const uint8_t* _itemData(uint16_t item) {
	return &items[ITEM_ID(item) * ITEM_SIZE];
}

static uint16_t _spellOf(const struct GsHealing* with) {
	return with->slot < 0 ? with->id : _s16(&_itemData(with->id)[ITEM_OFF_SPELL]) & SPELL_MASK;
}

static void _setNote(enum GsHealNote now) {
	note = now;
	noteFrames = NOTE_FRAMES;
}

void gsHealLoadGame(int game, const uint8_t* rom, size_t romSize) {
	int i;
	gsHealCancel();
	version = -1;
	if (game < 1 || game > 2 || !rom || romSize < 0x100000) {
		return;
	}
	for (i = 0; i < CALL_MAX; ++i) {
		calls[i] = gsRegionCall(rom, romSize, game, games[game - 1].calls[i].entry, games[game - 1].calls[i].address);
		if (!calls[i]) {
			return;
		}
	}
	items = &rom[gsRegionData(rom, game, games[game - 1].items)];
	spells = &rom[gsRegionData(rom, game, games[game - 1].spells)];
	version = game - 1;
}

enum GsHealKind gsHealSpell(uint16_t spell) {
	if (version < 0 || !(spell & SPELL_MASK) || (spell & SPELL_MASK) >= (version ? SPELL_IDS : 519)) {
		return HEAL_NOTHING;
	}
	const uint8_t* p = _spell(spell);
	if (!(p[1] & SPELL_IN_MENU)) {
		return HEAL_NOTHING;
	}
	if (FORMULA(p[1]) == FORMULA_HP) {
		return HEAL_HP;
	}
	if (FORMULA(p[1]) == FORMULA_PP) {
		return HEAL_PP;
	}
	return p[3] == EFFECT_POISON ? HEAL_POISON : p[3] == EFFECT_REVIVE ? HEAL_REVIVE : HEAL_NOTHING;
}

enum GsHealKind gsHealItem(uint16_t item) {
	if (version < 0 || !ITEM_ID(item)) {
		return HEAL_NOTHING;
	}
	const uint8_t* p = _itemData(item);
	/* Del equipo no: algunas armas tambien curan, pero eso se decide en el menu del juego */
	if (p[ITEM_OFF_TYPE] || (p[ITEM_OFF_USE] != USE_CONSUMED && p[ITEM_OFF_USE] != USE_EMPTIES)) {
		return HEAL_NOTHING;
	}
	return gsHealSpell(_s16(&p[ITEM_OFF_SPELL]) & SPELL_MASK);
}

bool gsHealAll(const struct GsHealing* with) {
	return version >= 0 && _spell(_spellOf(with))[8] == SPELL_ALL;
}

int gsHealCost(const struct GsHealing* with) {
	return version < 0 || with->slot >= 0 ? 0 : _spell(with->id)[9];
}

bool gsHealNeeds(const uint8_t* ram, enum GsHealKind kind, int target) {
	if (version < 0 || !(ram[JOINED_FLAGS] >> target & 1)) {
		return false;
	}
	const uint8_t* unit = &ram[games[version].members + target * MEMBER_STRIDE];
	int hp = _s16(&unit[OFF_HP]);
	switch (kind) {
	case HEAL_HP:
		return hp > 0 && hp < _s16(&unit[OFF_HP_MAX]);
	case HEAL_PP:
		return _s16(&unit[OFF_PP]) < _s16(&unit[OFF_PP_MAX]);
	case HEAL_POISON:
		return unit[OFF_POISON];
	case HEAL_REVIVE:
		return hp == 0;
	default:
		return false;
	}
}

void gsHealUse(const struct GsHealing* with, int target) {
	if (version < 0 || ask.pending) {
		return;
	}
	ask.pending = true;
	ask.with = *with;
	ask.target = target;
	ask.patience = PATIENCE;
}

void gsHealCancel(void) {
	ask.pending = false;
	note = HEAL_NOTE_NONE;
}

enum GsHealNote gsHealNote(void) {
	return note;
}

static int32_t _call(struct mCore* core, int routine, int r0, int r1, int r2) {
	return gsCall(core, calls[routine], r0, r1, r2, 0);
}

static void _raise(uint8_t* unit, int offset, int max, int amount) {
	int value = _s16(&unit[offset]) + amount;
	int limit = _s16(&unit[max]);
	_put16(&unit[offset], value > limit ? limit : value);
}

/* false si quien cura ya no tiene con que, porque algo cambio mientras tanto */
static bool _has(const uint8_t* ram, const struct GsHealing* with) {
	const uint8_t* unit = &ram[games[version].members + with->member * MEMBER_STRIDE];
	int i;
	if (!(ram[JOINED_FLAGS] >> with->member & 1)) {
		return false;
	}
	if (with->slot >= 0) {
		return with->slot < SLOTS && (uint16_t) _s16(&unit[OFF_ITEMS + with->slot * 2]) == with->id;
	}
	for (i = 0; i < SPELL_SLOTS; ++i) {
		if ((_s16(&unit[OFF_SPELLS + i * 4]) & SPELL_MASK) == with->id) {
			return true;
		}
	}
	return false;
}

static void _apply(struct mCore* core, uint8_t* ram) {
	const struct GsHealing* with = &ask.with;
	uint32_t base = games[version].members;
	uint8_t* user = &ram[base + with->member * MEMBER_STRIDE];
	enum GsHealKind kind = with->slot < 0 ? gsHealSpell(with->id) : gsHealItem(with->id);
	const uint8_t* spell = _spell(_spellOf(with));
	int cost = gsHealCost(with);
	bool all = gsHealAll(with);
	bool any = false;
	int i;
	if (kind == HEAL_NOTHING || !_has(ram, with)) {
		return;
	}
	if (with->slot < 0 && (_s16(&user[OFF_PP]) < cost || _s16(&user[OFF_HP]) <= 0)) {
		_setNote(HEAL_NOTE_NO_PP);
		return;
	}
	for (i = 0; i < MEMBERS; ++i) {
		any = any || ((all || i == ask.target) && gsHealNeeds(ram, kind, i));
	}
	if (!any) {
		_setNote(HEAL_NOTE_NO_EFFECT);
		return;
	}

	gsCallBegin(core);
	int amount = _s16(&spell[10]);
	if (kind == HEAL_HP && with->slot < 0) {
		int power = spell[2] < NO_ELEMENT ? _s16(&user[OFF_ELEMENTS + spell[2] * 4]) : BASE_POWER;
		amount = _call(core, CALL_RECOVERY, amount, power, MULTIPLIER_ONE);
	}
	for (i = 0; i < MEMBERS; ++i) {
		uint8_t* unit = &ram[base + i * MEMBER_STRIDE];
		if ((!all && i != ask.target) || !gsHealNeeds(ram, kind, i)) {
			continue;
		}
		if (kind == HEAL_HP) {
			_raise(unit, OFF_HP, OFF_HP_MAX, amount);
		} else if (kind == HEAL_PP) {
			_raise(unit, OFF_PP, OFF_PP_MAX, amount);
		} else if (kind == HEAL_REVIVE) {
			_put16(&unit[OFF_HP], _s16(&unit[OFF_HP_MAX]));
		} else {
			unit[OFF_POISON] = 0;
		}
		_call(core, CALL_GAUGES, i, 0, 0);
	}
	if (with->slot < 0) {
		_put16(&user[OFF_PP], _s16(&user[OFF_PP]) - cost);
		_call(core, CALL_GAUGES, with->member, 0, 0);
	} else if (_itemData(with->id)[ITEM_OFF_USE] == USE_CONSUMED) {
		_call(core, CALL_REMOVE, with->member, with->slot, 0);
	} else if (ITEM_ID(with->id) == HERMES_WATER) {
		_put16(&user[OFF_ITEMS + with->slot * 2], EMPTY_BOTTLE);
	}
	for (i = 0; i < MEMBERS; ++i) {
		if (ram[JOINED_FLAGS] >> i & 1) {
			_call(core, CALL_CALCULATE, i, 0, 0);
		}
	}
	gsCallEnd(core);
	_setNote(HEAL_NOTE_DONE);
}

void gsHealRun(struct mCore* core) {
	if (note && --noteFrames <= 0) {
		note = HEAL_NOTE_NONE;
	}
	if (!ask.pending || version < 0) {
		return;
	}
	size_t size = 0;
	uint8_t* ram = core->getMemoryBlock(core, GBA_REGION_EWRAM, &size);
	if (gsCallCalm(core, ram)) {
		_apply(core, ram);
		ask.pending = false;
	} else if (--ask.patience <= 0) {
		ask.pending = false;
		_setNote(HEAL_NOTE_BUSY);
	}
}
