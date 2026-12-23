/* Pasar la partida terminada de Golden Sun a Golden Sun: The Lost Age (proyecto GoldenSun3DS).
 *
 * El segundo juego ya sabe recibir por cable la memoria del primero. Aqui se le entrega la misma
 * imagen, sacada del archivo .sav, y es su propia rutina la que copia personajes, Djinn, dinero y
 * sucesos. La imagen se deja un momento en un trozo vacio del final de la ROM cargada, que no
 * es de nadie. Direcciones: ver docs/RAM_MAP.md.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include "gs-transfer.h"

#include "gs-call.h"
#include "gs-region.h"
#include "gs-text.h"

#include <mgba/core/core.h>
#include <mgba/internal/gba/memory.h>

#include <string.h>

/* Guardado de los juegos: sectores con cabecera y, detras, la imagen de la memoria. En el primero, cada
 * partida empieza en una parte 0 a 2, y con ese primer sector basta. */
#define SECTOR 0x1000
#define SECTORS 16
#define SECTOR_HEADER 16
#define FILES 3
#define SAVE_FINISHED 49

/* Dentro de la imagen */
#define IMAGE_SIZE (SECTOR - SECTOR_HEADER + 0x20)
#define IMAGE_STATE 0x240
#define IMAGE_TIME (IMAGE_STATE + 4)
#define IMAGE_UNITS 0x500
#define IMAGE_UNITS_SHIFT 0x20 /* en el segundo juego van un poco mas adelante */
#define UNIT_LEVEL 0x0F
#define NAME_LEN 14

/* Opciones del estado: color y brillo de las ventanas, voz, velocidad y reposo */
static const uint16_t options[] = { 549, 550, 554, 556, 586 };

#define ROM_SIZE 0x1000000
#define ROM_FREE (ROM_SIZE - 0x2000)

#define FLAGS 0x40
#define FLAG(RAM, N) ((RAM)[FLAGS + ((N) >> 3)] >> ((N) & 7) & 1)
#define FLAG_REUNION 0x22
#define FLAG_TRANSFERRED 0x2F
#define ISAACS_PARTY 0x0F
#define RECOVERY 0x24C
#define RECOVERY_SIZE (0x254 + 72 * 4 + 4 - RECOVERY)
#define UNITS 0x520
#define UNIT_SIZE 0x14C
#define FELIX 4
#define PLAY_TIME 0x0300117C

#define APPLY_ENTRY (0xAD000 + 71 * 8)
#define APPLY_ADDRESS 0x080AE411

#define PATIENCE 45

static uint8_t* cart = NULL;
static uint8_t image[IMAGE_SIZE];
static uint32_t apply; /* la rutina en la ROM cargada */
static bool found; /* hay algun guardado del primer juego */
static bool finished; /* y esta terminado: image vale */
static char name[NAME_LEN * 2 + 1];
static int pending = 0; /* fotogramas que quedan de paciencia */

static uint32_t _u32(const uint8_t* p) {
	return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t) p[3] << 24);
}

static bool _free(const uint8_t* rom) {
	int i;
	for (i = 0; i < IMAGE_SIZE; ++i) {
		if (rom[ROM_FREE + i] != rom[ROM_FREE]) {
			return false;
		}
	}
	return true;
}

void gsTransferLoadGame(int game, uint8_t* rom, size_t romSize) {
	pending = 0;
	found = false;
	finished = false;
	cart = NULL;
	apply = game == 2 && rom && romSize == ROM_SIZE ? gsRegionCall(rom, romSize, game, APPLY_ENTRY, APPLY_ADDRESS) : 0;
	if (apply && _free(rom)) {
		cart = rom;
	}
}

static bool _valid(const uint8_t* sector) {
	unsigned sum = 0;
	int i;
	if (memcmp(sector, "CAMELOT", 7) || sector[7] >= FILES) {
		return false;
	}
	for (i = SECTOR_HEADER; i < SECTOR; ++i) {
		sum += sector[i];
	}
	return (sum & 0xFFFF) == (unsigned) (sector[8] | (sector[9] << 8));
}

void gsTransferRead(const uint8_t* save, size_t size) {
	const uint8_t* newest[FILES] = { NULL };
	int i;
	if (finished) {
		return;
	}
	for (i = 0; i < SECTORS && (size_t) (i + 1) * SECTOR <= size; ++i) {
		const uint8_t* sector = &save[i * SECTOR];
		if (!_valid(sector)) {
			continue;
		}
		const uint8_t** best = &newest[sector[7]];
		uint16_t count = sector[10] | (sector[11] << 8);
		/* La cuenta da la vuelta */
		if (!*best || (int16_t) (count - ((*best)[10] | ((*best)[11] << 8))) > 0) {
			*best = sector;
		}
	}
	uint32_t time = 0;
	const uint8_t* chosen = NULL; /* sin la cabecera */
	for (i = 0; i < FILES; ++i) {
		if (!newest[i]) {
			continue;
		}
		found = true;
		if (newest[i][SAVE_FINISHED] && (!chosen || _u32(&newest[i][SECTOR_HEADER + IMAGE_TIME]) > time)) {
			chosen = &newest[i][SECTOR_HEADER];
			time = _u32(&chosen[IMAGE_TIME]);
		}
	}
	if (!chosen) {
		return;
	}
	memset(image, 0, sizeof(image));
	memcpy(image, chosen, IMAGE_UNITS);
	memcpy(&image[IMAGE_UNITS + IMAGE_UNITS_SHIFT], &chosen[IMAGE_UNITS], SECTOR - SECTOR_HEADER - IMAGE_UNITS);
	gsTextName(&chosen[IMAGE_UNITS], NAME_LEN, name, sizeof(name));
	finished = true;
}

enum GsTransferState gsTransferState(const uint8_t* ram) {
	if (!cart) {
		return TRANSFER_NONE;
	}
	if (FLAG(ram, FLAG_REUNION) || (ram[FLAGS] & ISAACS_PARTY)) {
		return TRANSFER_TOO_LATE;
	}
	if (!finished) {
		return found ? TRANSFER_UNFINISHED : TRANSFER_NO_SAVE;
	}
	return FLAG(ram, FLAG_TRANSFERRED) ? TRANSFER_DONE : TRANSFER_READY;
}

const char* gsTransferName(void) {
	return finished ? name : "";
}

int gsTransferLevel(void) {
	return finished ? image[IMAGE_UNITS + IMAGE_UNITS_SHIFT + UNIT_LEVEL] : 0;
}

void gsTransferAsk(void) {
	pending = PATIENCE;
}

void gsTransferCancel(void) {
	pending = 0;
}

static void _apply(struct mCore* core, uint8_t* ram) {
	static uint8_t recovery[RECOVERY_SIZE];
	static uint8_t units[4 * UNIT_SIZE];
	uint8_t blank = cart[ROM_FREE];
	unsigned i;
	/* La rutina tambien trae las opciones, activa los Djinn del grupo, lo cura y retrasa el reloj:
	 * al empezar la partida da igual, pero aqui se conserva lo que hubiera */
	memcpy(recovery, &ram[RECOVERY], sizeof(recovery));
	memcpy(units, &ram[UNITS + FELIX * UNIT_SIZE], sizeof(units));
	uint32_t time = core->rawRead32(core, PLAY_TIME, -1);
	for (i = 0; i < sizeof(options) / sizeof(*options); ++i) {
		image[IMAGE_STATE + options[i]] = ram[IMAGE_STATE + options[i]];
	}
	memcpy(&cart[ROM_FREE], image, sizeof(image));
	gsCallBegin(core);
	gsCall(core, apply, 0x08000000 + ROM_FREE, 0, 0, 0);
	gsCallEnd(core);
	memset(&cart[ROM_FREE], blank, sizeof(image));
	memcpy(&ram[RECOVERY], recovery, sizeof(recovery));
	memcpy(&ram[UNITS + FELIX * UNIT_SIZE], units, sizeof(units));
	core->rawWrite32(core, PLAY_TIME, -1, time);
}

int gsTransferRun(struct mCore* core) {
	if (!pending) {
		return 0;
	}
	size_t size = 0;
	uint8_t* ram = core->getMemoryBlock(core, GBA_REGION_EWRAM, &size);
	if (gsCallCalm(core, ram)) {
		enum GsTransferState state = gsTransferState(ram);
		pending = 0;
		if (state != TRANSFER_READY && state != TRANSFER_DONE) {
			return -1;
		}
		_apply(core, ram);
		return FLAG(ram, FLAG_TRANSFERRED) ? 1 : -1;
	}
	return --pending ? 0 : -1;
}
