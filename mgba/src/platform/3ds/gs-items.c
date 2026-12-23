/* Pasar, cambiar, equipar y quitar objetos desde el panel (proyecto GoldenSun3DS).
 *
 * Hace los mismos pasos, y en el mismo orden, que el menu de objetos del propio juego,
 * llamando a sus rutinas: es el juego quien recalcula clase, Psinergias y estadisticas.
 * Direcciones: ver docs/RAM_MAP.md.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include "gs-items.h"

#include "gs-call.h"
#include "gs-region.h"

#include <mgba/core/core.h>
#include <mgba/internal/gba/memory.h>

#include <string.h>

#define MEMBERS 8
#define MEMBER_STRIDE 0x14C
#define JOINED_FLAGS 0x40
#define OFF_ITEMS 0xD8
#define SLOTS 15
#define STACK_MAX 30

/* Ficha de cada objeto en la ROM */
#define ITEM_SIZE 0x2C
#define ITEM_TOTAL 0x200
#define ITEM_OFF_TYPE 2
#define ITEM_OFF_ICON 6
#define ITEM_OFF_FLAGS 3
#define ITEM_OFF_EQUIP 4 /* un bit por personaje */
#define ITEM_IS_STICKY 2
#define ITEM_STACKS 16

/* Al pasar un objeto se conserva si esta roto, pero no que estuviera equipado */
#define ITEM_MOVED(ITEM) ((ITEM) & (0x1FF | ITEM_BROKEN))

#define PATIENCE 45 /* fotogramas que se espera a que el juego este en calma */
#define NOTE_FRAMES 150

/* Lo que devuelven las rutinas */
#define ADD_FAILED -1
#define REMOVE_EMPTY -1
#define REMOVE_LAST 2
#define EQUIP_STUCK -2

enum { CALL_ADD, CALL_REMOVE, CALL_EQUIP, CALL_CALCULATE, CALL_PSYNERGY, CALL_CLEAR_SHORTCUTS, CALL_MAX };

static const struct {
	uint32_t items;
	uint32_t members;
	/* Entrada de la tabla de saltos de la ROM y la rutina que tiene que haber en ella */
	struct {
		uint32_t entry;
		uint32_t address;
	} calls[CALL_MAX];
} games[2] = {
	{ 0x7B6A8, 0x500, {
		[CALL_ADD] = { 0x77000 + 5 * 8, 0x08078589 },
		[CALL_REMOVE] = { 0x77000 + 11 * 8, 0x080788C5 },
		[CALL_EQUIP] = { 0x77000 + 10 * 8, 0x08078709 },
		[CALL_CALCULATE] = { 0x77000 + 2 * 8, 0x08077429 },
		[CALL_PSYNERGY] = { 0x77000 + 88 * 8, 0x08078BF1 },
		[CALL_CLEAR_SHORTCUTS] = { 0x8A000 + 169 * 8, 0x08091859 },
	} },
	{ 0xB2364, 0x520, {
		[CALL_ADD] = { 0xAD000 + 4 * 8, 0x080AED6D },
		[CALL_REMOVE] = { 0xAD000 + 10 * 8, 0x080AF149 },
		[CALL_EQUIP] = { 0xAD000 + 9 * 8, 0x080AEF35 },
		[CALL_CALCULATE] = { 0xAD000 + 1 * 8, 0x080AD3F9 },
		[CALL_PSYNERGY] = { 0xAD000 + 81 * 8, 0x080B02D5 },
		[CALL_CLEAR_SHORTCUTS] = { 0xC8000 + 186 * 8, 0x080D2455 },
	} },
};

enum { DO_NOTHING, DO_EQUIP, DO_REMOVE, DO_GIVE, DO_TRADE };

static uint32_t calls[CALL_MAX]; /* las rutinas en la ROM cargada */
static int version = -1; /* fila de games; -1 si no se puede cambiar nada */
static const uint8_t* definitions;

static struct {
	int what;
	int member, slot;
	uint16_t item;
	int target, amount;
	int otherSlot;
	uint16_t otherItem;
	int patience;
} ask;

/* Una comparacion por personaje */
static struct {
	bool pending;
	bool known;
	uint16_t item;
	uint32_t hash; /* de como estaba al calcularla */
	struct GsStats after;
} compare[MEMBERS];

static enum GsItemsNote note;
static int noteFrames;

static uint16_t _u16(const uint8_t* p) {
	return p[0] | (p[1] << 8);
}

static uint16_t _item(const uint8_t* ram, int member, int slot) {
	return _u16(&ram[games[version].members + member * MEMBER_STRIDE + OFF_ITEMS + slot * 2]);
}

static bool _joined(const uint8_t* ram, int member) {
	return member >= 0 && member < MEMBERS && (ram[JOINED_FLAGS] >> member & 1);
}

static uint8_t _flags(uint16_t item) {
	return definitions[ITEM_ID(item) * ITEM_SIZE + ITEM_OFF_FLAGS];
}

static void _setNote(enum GsItemsNote now) {
	note = now;
	noteFrames = NOTE_FRAMES;
}

void gsItemsLoadGame(int game, const uint8_t* rom, size_t romSize) {
	int i;
	gsItemsCancel();
	memset(compare, 0, sizeof(compare));
	version = -1;
	if (game < 1 || game > 2 || !rom || romSize < gsRegionData(rom, game, games[game - 1].items) + ITEM_TOTAL * ITEM_SIZE) {
		return;
	}
	for (i = 0; i < CALL_MAX; ++i) {
		calls[i] = gsRegionCall(rom, romSize, game, games[game - 1].calls[i].entry, games[game - 1].calls[i].address);
		if (!calls[i]) {
			return;
		}
	}
	definitions = &rom[gsRegionData(rom, game, games[game - 1].items)];
	version = game - 1;
}

bool gsItemsCanEdit(void) {
	return version >= 0;
}

bool gsItemsCanEquip(int member, uint16_t item) {
	return version >= 0 && (_u16(&definitions[ITEM_ID(item) * ITEM_SIZE + ITEM_OFF_EQUIP]) >> member & 1);
}

int gsItemsIcon(uint16_t item) {
	return version >= 0 ? _u16(&definitions[ITEM_ID(item) * ITEM_SIZE + ITEM_OFF_ICON]) : -1;
}

bool gsItemsSticky(uint16_t item) {
	return version >= 0 && (_flags(item) & ITEM_IS_STICKY);
}

/* Cuantos lleva de un objeto que se apila, y cuantos huecos tiene ocupados */
static int _carried(const uint8_t* ram, int member, uint16_t item, int* used) {
	int found = 0;
	int i;
	*used = 0;
	for (i = 0; i < SLOTS; ++i) {
		uint16_t now = _item(ram, member, i);
		if (!now) {
			continue;
		}
		++*used;
		if (!found && ITEM_ID(now) == ITEM_ID(item)) {
			found = ITEM_COUNT(now);
		}
	}
	return found;
}

enum GsItemsGive gsItemsCheckGive(const uint8_t* ram, uint16_t item, int target) {
	int used;
	if (version < 0 || ((item & ITEM_EQUIPPED) && gsItemsSticky(item))) {
		return ITEMS_GIVE_STUCK;
	}
	int carried = _carried(ram, target, item, &used);
	if ((_flags(item) & ITEM_STACKS) && carried) {
		return carried >= STACK_MAX ? ITEMS_GIVE_FULL : ITEMS_GIVE_OK;
	}
	return used >= SLOTS ? ITEMS_GIVE_TRADE : ITEMS_GIVE_OK;
}

int gsItemsMaxGive(const uint8_t* ram, uint16_t item, int target) {
	int used;
	if (version < 0 || !(_flags(item) & ITEM_STACKS)) {
		return 1;
	}
	int room = STACK_MAX - _carried(ram, target, item, &used);
	int count = ITEM_COUNT(item);
	return count < room ? count : room;
}

static void _ask(int what, int member, int slot, uint16_t item, int target, int amount, int otherSlot, uint16_t otherItem) {
	if (version < 0 || ask.what) {
		return;
	}
	ask.what = what;
	ask.member = member;
	ask.slot = slot;
	ask.item = item;
	ask.target = target;
	ask.amount = amount;
	ask.otherSlot = otherSlot;
	ask.otherItem = otherItem;
	ask.patience = PATIENCE;
}

void gsItemsEquip(int member, int slot, uint16_t item) {
	_ask(DO_EQUIP, member, slot, item, -1, 0, -1, 0);
}

void gsItemsRemove(int member, int slot, uint16_t item) {
	_ask(DO_REMOVE, member, slot, item, -1, 0, -1, 0);
}

void gsItemsGive(int member, int slot, uint16_t item, int target, int amount) {
	_ask(DO_GIVE, member, slot, item, target, amount, -1, 0);
}

void gsItemsTrade(int member, int slot, uint16_t item, int target, int otherSlot, uint16_t otherItem) {
	_ask(DO_TRADE, member, slot, item, target, 0, otherSlot, otherItem);
}

void gsItemsCancel(void) {
	ask.what = DO_NOTHING;
	note = ITEMS_NOTE_NONE;
}

enum GsItemsNote gsItemsNote(void) {
	return note;
}

static int32_t _call(struct mCore* core, int routine, int r0, int r1) {
	return gsCall(core, calls[routine], r0, r1, 0, 0);
}

/* Cada juego lo hace en su orden */
static void _refresh(struct mCore* core, int member, int target) {
	int first = version ? CALL_PSYNERGY : CALL_CALCULATE;
	int second = version ? CALL_CALCULATE : CALL_PSYNERGY;
	_call(core, first, member, 0);
	if (target >= 0) {
		_call(core, first, target, 0);
	}
	_call(core, second, member, 0);
	if (target >= 0) {
		_call(core, second, target, 0);
	}
}

static uint8_t _type(uint16_t item) {
	return definitions[ITEM_ID(item) * ITEM_SIZE + ITEM_OFF_TYPE];
}

enum GsItemsCompare gsItemsCompare(const uint8_t* ram, int member, uint16_t item, struct GsStats* after) {
	const uint8_t* unit = &ram[games[version].members + member * MEMBER_STRIDE];
	int i;
	memset(after, 0, sizeof(*after));
	for (i = 0; i < SLOTS; ++i) {
		uint16_t now = _item(ram, member, i);
		if (!(now & ITEM_EQUIPPED) || _type(now) != _type(item)) {
			continue;
		}
		if (ITEM_ID(now) == ITEM_ID(item)) {
			return ITEMS_COMPARE_WORN;
		}
		if (gsItemsSticky(now)) {
			return ITEMS_COMPARE_STUCK;
		}
	}
	uint32_t hash = gsStatsHash(unit, 0);
	if (!compare[member].known || compare[member].item != ITEM_ID(item) || compare[member].hash != hash) {
		compare[member].known = false;
		compare[member].item = ITEM_ID(item);
		compare[member].hash = hash;
		compare[member].pending = true;
		return ITEMS_COMPARE_WAIT;
	}
	*after = compare[member].after;
	return ITEMS_COMPARE_READY;
}

/* Se le pone el objeto, el juego recalcula, se apunta el resultado y se deja todo como estaba */
static void _compare(struct mCore* core, uint8_t* ram, int member) {
	static uint8_t before[MEMBER_STRIDE];
	uint8_t* unit = &ram[games[version].members + member * MEMBER_STRIDE];
	uint16_t item = compare[member].item;
	int place = -1;
	int i;
	if (!_joined(ram, member) || compare[member].hash != gsStatsHash(unit, 0)) {
		return;
	}
	memcpy(before, unit, MEMBER_STRIDE);
	for (i = 0; i < SLOTS; ++i) {
		uint16_t now = _item(ram, member, i);
		if ((now & ITEM_EQUIPPED) && _type(now) == _type(item)) {
			unit[OFF_ITEMS + i * 2 + 1] &= ~(ITEM_EQUIPPED >> 8);
			place = i;
			break;
		}
		/* Si no lleva ninguno de ese tipo: un hueco vacio o, a falta de el, algo sin equipar */
		if (!now || (place < 0 && !(now & ITEM_EQUIPPED))) {
			place = i;
		}
	}
	if (place < 0) {
		return;
	}
	unit[OFF_ITEMS + place * 2] = item & 0xFF;
	unit[OFF_ITEMS + place * 2 + 1] = (item | ITEM_EQUIPPED) >> 8;
	gsCallBegin(core);
	_refresh(core, member, -1);
	gsCallEnd(core);
	gsStatsRead(unit, &compare[member].after);
	compare[member].known = true;
	memcpy(unit, before, MEMBER_STRIDE);
}

/* Saca todo lo que haya en el hueco, de uno en uno. Devuelve cuantos habia. */
static int _takeAll(struct mCore* core, int member, int slot) {
	int count;
	for (count = 1; count <= STACK_MAX; ++count) {
		int result = _call(core, CALL_REMOVE, member, slot);
		if (result == REMOVE_LAST) {
			return count;
		}
		if (result == REMOVE_EMPTY) {
			break;
		}
	}
	return 0;
}

static bool _addAll(struct mCore* core, int member, uint16_t item, int count) {
	while (count--) {
		if (_call(core, CALL_ADD, member, ITEM_MOVED(item)) == ADD_FAILED) {
			return false;
		}
	}
	return true;
}

static bool _trade(struct mCore* core, uint8_t* ram) {
	static uint8_t before[2][MEMBER_STRIDE];
	uint8_t* mine = &ram[games[version].members + ask.member * MEMBER_STRIDE];
	uint8_t* theirs = &ram[games[version].members + ask.target * MEMBER_STRIDE];
	memcpy(before[0], mine, MEMBER_STRIDE);
	memcpy(before[1], theirs, MEMBER_STRIDE);
	int given = _takeAll(core, ask.member, ask.slot);
	int received = _takeAll(core, ask.target, ask.otherSlot);
	if (given && received && _addAll(core, ask.target, ask.item, given) && _addAll(core, ask.member, ask.otherItem, received)) {
		return true;
	}
	/* Como el juego: si algo no cabe, los dos se quedan como estaban */
	memcpy(mine, before[0], MEMBER_STRIDE);
	memcpy(theirs, before[1], MEMBER_STRIDE);
	return false;
}

static void _apply(struct mCore* core, uint8_t* ram) {
	int m = ask.member;
	int t = ask.target;
	int i;
	/* Lo que se ve en el panel puede haber cambiado mientras tanto */
	if (!_joined(ram, m) || !ask.item || _item(ram, m, ask.slot) != ask.item) {
		return;
	}
	bool stuck = (ask.item & ITEM_EQUIPPED) && gsItemsSticky(ask.item);
	bool moves = ask.what == DO_GIVE || ask.what == DO_TRADE;
	if (moves && (!_joined(ram, t) || t == m)) {
		return;
	}
	if (stuck) {
		_setNote(ITEMS_NOTE_STUCK);
		return;
	}
	if (ask.what == DO_GIVE) {
		enum GsItemsGive check = gsItemsCheckGive(ram, ask.item, t);
		if (check == ITEMS_GIVE_FULL) {
			_setNote(ITEMS_NOTE_FULL);
		}
		if (check != ITEMS_GIVE_OK || ask.amount < 1 || ask.amount > gsItemsMaxGive(ram, ask.item, t)) {
			return;
		}
	}
	if (ask.what == DO_TRADE) {
		if (!ask.otherItem || _item(ram, t, ask.otherSlot) != ask.otherItem) {
			return;
		}
		if ((ask.otherItem & ITEM_EQUIPPED) && gsItemsSticky(ask.otherItem)) {
			_setNote(ITEMS_NOTE_STUCK);
			return;
		}
	}
	if (ask.what == DO_EQUIP && ((ask.item & ITEM_EQUIPPED) || !gsItemsCanEquip(m, ask.item))) {
		return;
	}
	if (ask.what == DO_REMOVE && !(ask.item & ITEM_EQUIPPED)) {
		return;
	}

	gsCallBegin(core);
	enum GsItemsNote done = ITEMS_NOTE_FAILED;
	switch (ask.what) {
	case DO_EQUIP:
		i = _call(core, CALL_EQUIP, m, ask.slot);
		if (!i) {
			_refresh(core, m, -1);
			done = ITEMS_NOTE_EQUIPPED;
		} else if (i == EQUIP_STUCK) {
			done = ITEMS_NOTE_STUCK;
		}
		break;
	case DO_REMOVE:
		/* El juego no tiene rutina para esto: su menu tambien quita la marca a mano */
		ram[games[version].members + m * MEMBER_STRIDE + OFF_ITEMS + ask.slot * 2 + 1] &= ~(ITEM_EQUIPPED >> 8);
		_refresh(core, m, -1);
		done = ITEMS_NOTE_REMOVED;
		break;
	case DO_GIVE:
		for (i = 0; i < ask.amount; ++i) {
			if (_call(core, CALL_ADD, t, ITEM_MOVED(ask.item)) == ADD_FAILED) {
				break;
			}
			_call(core, CALL_REMOVE, m, ask.slot);
			done = ITEMS_NOTE_GIVEN;
		}
		_refresh(core, m, t);
		break;
	case DO_TRADE:
		if (_trade(core, ram)) {
			_refresh(core, m, t);
			done = ITEMS_NOTE_TRADED;
		}
		break;
	}
	/* Como el menu: quita los atajos de lo que ya nadie sabe o lleva */
	_call(core, CALL_CLEAR_SHORTCUTS, 0, 0);
	gsCallEnd(core);
	_setNote(done);
}

void gsItemsRun(struct mCore* core) {
	if (note && --noteFrames <= 0) {
		note = ITEMS_NOTE_NONE;
	}
	if (version < 0) {
		return;
	}
	size_t size = 0;
	uint8_t* ram = core->getMemoryBlock(core, GBA_REGION_EWRAM, &size);
	if (!ask.what) {
		int i;
		for (i = 0; i < MEMBERS; ++i) {
			if (compare[i].pending && gsCallCalm(core, ram)) {
				/* De una en una, para repartir el trabajo entre fotogramas */
				compare[i].pending = false;
				_compare(core, ram, i);
				break;
			}
		}
		return;
	}
	if (gsCallCalm(core, ram)) {
		_apply(core, ram);
		ask.what = DO_NOTHING;
	} else if (--ask.patience <= 0) {
		ask.what = DO_NOTHING;
		_setNote(ITEMS_NOTE_BUSY);
	}
}
