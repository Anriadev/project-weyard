/* Mover, activar y poner en reserva Djinn desde el panel (proyecto GoldenSun3DS).
 *
 * El panel no toca las estadisticas: llama a las mismas rutinas que usa el menu de Djinn del
 * propio juego, y es el juego quien recalcula clase, Psinergias y estadisticas. Se llaman solo
 * cuando el juego esta parado esperando al fotograma siguiente, y al acabar el procesador
 * queda como estaba. Direcciones: ver docs/RAM_MAP.md.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include "gs-djinn.h"

#include "gs-call.h"
#include "gs-region.h"

#include <mgba/core/core.h>
#include <mgba/internal/gba/memory.h>

#include <string.h>

#define MEMBERS 8
#define MEMBER_STRIDE 0x14C
#define JOINED_FLAGS 0x40
#define OFF_HELD 0xF8
#define OFF_SET 0x108
#define OFF_HELD_COUNT 0x118
#define HELD_MAX 10

/* Djinn en reserva o recuperandose: elemento, numero, personaje y turnos */
#define RECOVERY 0x254

#define PATIENCE 45 /* fotogramas que se espera a que el juego este en calma */
#define NOTE_FRAMES 150

enum {
	CALL_SET,
	CALL_STANDBY,
	CALL_RECOVERY_REMOVE,
	CALL_RECOVERY_ADD,
	CALL_TRANSFER,
	CALL_CALCULATE,
	CALL_CLEAR_SHORTCUTS,
	CALL_MAX
};

/* Entrada de la tabla de saltos de la ROM y la rutina que tiene que haber en ella */
static const struct {
	uint32_t entry;
	uint32_t address;
} routines[2][CALL_MAX] = {
	{
		[CALL_SET] = { 0x77000 + 54 * 8, 0x0807A2E5 },
		[CALL_STANDBY] = { 0x77000 + 55 * 8, 0x0807A351 },
		[CALL_RECOVERY_REMOVE] = { 0x77000 + 56 * 8, 0x0807A3A9 },
		[CALL_RECOVERY_ADD] = { 0x77000 + 57 * 8, 0x0807A459 },
		[CALL_TRANSFER] = { 0x77000 + 58 * 8, 0x0807A499 },
		[CALL_CALCULATE] = { 0x77000 + 2 * 8, 0x08077429 },
		[CALL_CLEAR_SHORTCUTS] = { 0x8A000 + 169 * 8, 0x08091859 },
	},
	{
		[CALL_SET] = { 0xAD000 + 43 * 8, 0x080B0C9D },
		[CALL_STANDBY] = { 0xAD000 + 44 * 8, 0x080B0D05 },
		[CALL_RECOVERY_REMOVE] = { 0xAD000 + 45 * 8, 0x080B0D59 },
		[CALL_RECOVERY_ADD] = { 0xAD000 + 46 * 8, 0x080B0E05 },
		[CALL_TRANSFER] = { 0xAD000 + 47 * 8, 0x080B0E41 },
		[CALL_CALCULATE] = { 0xAD000 + 1 * 8, 0x080AD3F9 },
		[CALL_CLEAR_SHORTCUTS] = { 0xC8000 + 186 * 8, 0x080D2455 },
	},
};

static uint32_t calls[CALL_MAX]; /* las mismas en la ROM cargada */
static int version = -1; /* fila de routines; -1 si no se puede cambiar nada */
static uint32_t membersBase;
static unsigned recoveryMax; /* detras de tantas entradas va la cuenta */

struct Change {
	int member, element, index;
	int target; /* -1: activar o poner en reserva */
	int otherElement, otherIndex; /* lo que se recibe a cambio; -1: nada */
};

static struct {
	bool pending;
	struct Change what;
	int patience;
} ask;

static struct {
	bool pending;
	bool known;
	struct Change what;
	uint32_t hash; /* de como estaban al calcularlo */
	struct GsStats after[2];
} preview;

static enum GsDjinnNote note;
static int noteFrames;

static uint32_t _u32(const uint8_t* p) {
	return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t) p[3] << 24);
}

static void _setNote(enum GsDjinnNote now) {
	note = now;
	noteFrames = NOTE_FRAMES;
}

void gsDjinnLoadGame(int game, const uint8_t* rom, size_t romSize) {
	int i;
	gsDjinnCancel();
	memset(&preview, 0, sizeof(preview));
	version = -1;
	if (game < 1 || game > 2 || !rom) {
		return;
	}
	membersBase = game == 2 ? 0x520 : 0x500;
	recoveryMax = game == 2 ? 72 : 64;
	for (i = 0; i < CALL_MAX; ++i) {
		calls[i] = gsRegionCall(rom, romSize, game, routines[game - 1][i].entry, routines[game - 1][i].address);
		if (!calls[i]) {
			return;
		}
	}
	version = game - 1;
}

bool gsDjinnCanEdit(void) {
	return version >= 0;
}

int gsDjinnState(const uint8_t* ram, int member, int element, int index) {
	const uint8_t* unit = &ram[membersBase + member * MEMBER_STRIDE];
	unsigned count = _u32(&ram[RECOVERY + recoveryMax * 4]);
	unsigned i;
	if (!(_u32(&unit[OFF_HELD + element * 4]) >> index & 1)) {
		return DJINN_NONE;
	}
	if (_u32(&unit[OFF_SET + element * 4]) >> index & 1) {
		return DJINN_SET;
	}
	for (i = 0; i < count && i < recoveryMax; ++i) {
		const uint8_t* entry = &ram[RECOVERY + i * 4];
		if (entry[0] == element && entry[1] == index) {
			/* -1 es en reserva; -2, usado por una invocacion */
			int turns = (int8_t) entry[3];
			return turns > 0 || turns == -2 ? DJINN_RECOVERING : DJINN_STANDBY;
		}
	}
	return DJINN_STANDBY;
}

static int _held(const uint8_t* ram, int member) {
	const uint8_t* counts = &ram[membersBase + member * MEMBER_STRIDE + OFF_HELD_COUNT];
	return counts[0] + counts[1] + counts[2] + counts[3];
}

bool gsDjinnCanGive(const uint8_t* ram, int member, int target) {
	int from = _held(ram, member) - 1;
	int to = _held(ram, target) + 1;
	if (version == 1) {
		return to - from < 2;
	}
	/* En el primero, nadie del grupo puede quedar a mas de uno de otro */
	int least = from < to ? from : to;
	int most = from < to ? to : from;
	int i;
	for (i = 0; i < MEMBERS; ++i) {
		if (i == member || i == target || !(ram[JOINED_FLAGS] >> i & 1)) {
			continue;
		}
		int held = _held(ram, i);
		if (held < least) {
			least = held;
		}
		if (held > most) {
			most = held;
		}
	}
	return most - least < 2;
}

static void _ask(int member, int element, int index, int target, int otherElement, int otherIndex) {
	if (version < 0 || ask.pending) {
		return;
	}
	ask.pending = true;
	ask.what = (struct Change) { member, element, index, target, otherElement, otherIndex };
	ask.patience = PATIENCE;
}

void gsDjinnToggle(int member, int element, int index) {
	_ask(member, element, index, -1, -1, -1);
}

void gsDjinnGive(int member, int element, int index, int target) {
	_ask(member, element, index, target, -1, -1);
}

void gsDjinnTrade(int member, int element, int index, int target, int otherElement, int otherIndex) {
	_ask(member, element, index, target, otherElement, otherIndex);
}

void gsDjinnCancel(void) {
	ask.pending = false;
	note = DJINN_NOTE_NONE;
}

enum GsDjinnNote gsDjinnNote(void) {
	return note;
}

static void _call(struct mCore* core, int routine, int r0, int r1, int r2, int r3) {
	gsCall(core, calls[routine], r0, r1, r2, r3);
}

static bool _full(const uint8_t* ram, int member, int element) {
	return ram[membersBase + member * MEMBER_STRIDE + OFF_HELD_COUNT + element] >= HELD_MAX;
}

/* Lo que impide el cambio; DJINN_NOTE_NONE si ya no tiene sentido, -1 si se puede hacer */
static int _check(const uint8_t* ram, const struct Change* what) {
	int m = what->member;
	int t = what->target;
	int state = gsDjinnState(ram, m, what->element, what->index);
	if (state == DJINN_NONE || !(ram[JOINED_FLAGS] >> m & 1)) {
		return DJINN_NOTE_NONE;
	}
	if (state == DJINN_RECOVERING) {
		return DJINN_NOTE_RECOVERING;
	}
	if (t < 0) {
		return -1;
	}
	if (t == m || t >= MEMBERS || !(ram[JOINED_FLAGS] >> t & 1)) {
		return DJINN_NOTE_NONE;
	}
	if (_full(ram, t, what->element) || (what->otherIndex >= 0 && _full(ram, m, what->otherElement))) {
		return DJINN_NOTE_FULL;
	}
	if (what->otherIndex < 0) {
		return gsDjinnCanGive(ram, m, t) ? -1 : DJINN_NOTE_NONE;
	}
	int other = gsDjinnState(ram, t, what->otherElement, what->otherIndex);
	return other == DJINN_NONE ? DJINN_NOTE_NONE : other == DJINN_RECOVERING ? DJINN_NOTE_RECOVERING : -1;
}

/* Entre gsCallBegin y gsCallEnd */
static enum GsDjinnNote _perform(struct mCore* core, const uint8_t* ram, const struct Change* what) {
	int m = what->member;
	int e = what->element;
	int n = what->index;
	int t = what->target;
	enum GsDjinnNote done;
	if (t >= 0) {
		_call(core, CALL_TRANSFER, m, e, n, t);
		done = DJINN_NOTE_GIVEN;
		if (what->otherIndex >= 0) {
			_call(core, CALL_TRANSFER, t, what->otherElement, what->otherIndex, m);
			done = DJINN_NOTE_TRADED;
		}
		_call(core, CALL_CALCULATE, m, 0, 0, 0);
		_call(core, CALL_CALCULATE, t, 0, 0, 0);
	} else if (gsDjinnState(ram, m, e, n) == DJINN_SET) {
		_call(core, CALL_STANDBY, m, e, n, 0);
		_call(core, CALL_RECOVERY_ADD, m, e, n, 0);
		_call(core, CALL_CALCULATE, m, 0, 0, 0);
		done = DJINN_NOTE_STANDBY;
	} else {
		_call(core, CALL_SET, m, e, n, 0);
		_call(core, CALL_RECOVERY_REMOVE, m, e, n, 0);
		_call(core, CALL_CALCULATE, m, 0, 0, 0);
		done = DJINN_NOTE_SET;
	}
	return done;
}

static void _apply(struct mCore* core, const uint8_t* ram) {
	int check = _check(ram, &ask.what);
	if (check >= 0) {
		if (check) {
			_setNote(check);
		}
		return;
	}
	gsCallBegin(core);
	enum GsDjinnNote done = _perform(core, ram, &ask.what);
	/* Como al cerrar el menu: quita los atajos de Psinergias que ya nadie sabe */
	_call(core, CALL_CLEAR_SHORTCUTS, 0, 0, 0, 0);
	gsCallEnd(core);
	_setNote(done);
}

static uint32_t _hash(const uint8_t* ram, const struct Change* what) {
	uint32_t hash = gsStatsHash(&ram[membersBase + what->member * MEMBER_STRIDE], 0);
	return what->target < 0 ? hash : gsStatsHash(&ram[membersBase + what->target * MEMBER_STRIDE], hash);
}

bool gsDjinnPreview(const uint8_t* ram, int member, int element, int index, int target, int otherElement, int otherIndex, struct GsStats after[2]) {
	struct Change what = { member, element, index, target, otherElement, otherIndex };
	memset(after, 0, sizeof(*after) * 2);
	if (version < 0) {
		return false;
	}
	uint32_t hash = _hash(ram, &what);
	if (!preview.known || preview.hash != hash || memcmp(&preview.what, &what, sizeof(what))) {
		preview.known = false;
		preview.pending = true;
		preview.what = what;
		preview.hash = hash;
		return false;
	}
	memcpy(after, preview.after, sizeof(preview.after));
	return true;
}

/* Hace el cambio, apunta el resultado y deja la memoria como estaba */
static void _preview(struct mCore* core, uint8_t* ram) {
	static uint8_t before[2][MEMBER_STRIDE];
	static uint8_t recovery[72 * 4 + 4];
	uint8_t* units[2];
	size_t recoverySize = recoveryMax * 4 + 4;
	int count = preview.what.target < 0 ? 1 : 2;
	int i;
	if (_check(ram, &preview.what) >= 0 || preview.hash != _hash(ram, &preview.what)) {
		return;
	}
	units[0] = &ram[membersBase + preview.what.member * MEMBER_STRIDE];
	units[1] = &ram[membersBase + preview.what.target * MEMBER_STRIDE];
	for (i = 0; i < count; ++i) {
		memcpy(before[i], units[i], MEMBER_STRIDE);
	}
	memcpy(recovery, &ram[RECOVERY], recoverySize);
	gsCallBegin(core);
	_perform(core, ram, &preview.what);
	gsCallEnd(core);
	memset(preview.after, 0, sizeof(preview.after));
	for (i = 0; i < count; ++i) {
		gsStatsRead(units[i], &preview.after[i]);
		memcpy(units[i], before[i], MEMBER_STRIDE);
	}
	memcpy(&ram[RECOVERY], recovery, recoverySize);
	preview.known = true;
}

void gsDjinnRun(struct mCore* core) {
	if (note && --noteFrames <= 0) {
		note = DJINN_NOTE_NONE;
	}
	if ((!ask.pending && !preview.pending) || version < 0) {
		return;
	}
	size_t size = 0;
	uint8_t* ram = core->getMemoryBlock(core, GBA_REGION_EWRAM, &size);
	if (!ask.pending) {
		if (gsCallCalm(core, ram)) {
			preview.pending = false;
			_preview(core, ram);
		}
		return;
	}
	if (gsCallCalm(core, ram)) {
		_apply(core, ram);
		ask.pending = false;
	} else if (--ask.patience <= 0) {
		ask.pending = false;
		_setNote(DJINN_NOTE_BUSY);
	}
}
