/* Llamar a rutinas del propio juego desde el panel (proyecto GoldenSun3DS).
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include "gs-call.h"

#include <mgba/core/core.h>
#include <mgba/internal/arm/arm.h>
#include <mgba/internal/arm/isa-inlines.h>
#include <mgba/internal/gba/gba.h>

#include <string.h>

/* Aqui no se ejecuta nunca nada en Thumb: sirve de direccion de vuelta */
#define RETURN_TO 0x080000C0
#define MAX_STEPS 2000000

static struct {
	int32_t gprs[16];
	union PSR cpsr;
	enum ExecutionMode mode;
} saved;

static uint32_t _u32(const uint8_t* p) {
	return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t) p[3] << 24);
}

bool gsCallCheck(const uint8_t* rom, size_t romSize, uint32_t entry, uint32_t address) {
	return romSize >= entry + 8 && _u32(&rom[entry]) == 0x47204C00 && _u32(&rom[entry + 4]) == address;
}

bool gsCallCalm(struct mCore* core, const uint8_t* ram) {
	const struct ARMCore* cpu = core->cpu;
	return ram && !(ram[GS_FLAGS] & GS_FLAGS_BUSY) && cpu->halted && cpu->privilegeMode == MODE_SYSTEM && !cpu->cpsr.i;
}

static void _jump(struct ARMCore* cpu, uint32_t address, enum ExecutionMode mode) {
	_ARMSetMode(cpu, mode);
	cpu->gprs[ARM_PC] = address;
	if (mode == MODE_THUMB) {
		cpu->cycles += ThumbWritePC(cpu);
	} else {
		cpu->cycles += ARMWritePC(cpu);
	}
}

void gsCallBegin(struct mCore* core) {
	struct ARMCore* cpu = core->cpu;
	memcpy(saved.gprs, cpu->gprs, sizeof(saved.gprs));
	saved.cpsr = cpu->cpsr;
	saved.mode = cpu->executionMode;
	/* Se queda despierto: el juego mira si ya paso el fotograma y, si no, vuelve a pararse */
	cpu->halted = 0;
	cpu->gprs[ARM_SP] &= ~7;
}

/* El tiempo del juego sigue corriendo, como si la llamada fuera de su propio programa */
int32_t gsCall(struct mCore* core, uint32_t address, int r0, int r1, int r2, int r3) {
	struct ARMCore* cpu = core->cpu;
	int steps;
	cpu->gprs[0] = r0;
	cpu->gprs[1] = r1;
	cpu->gprs[2] = r2;
	cpu->gprs[3] = r3;
	cpu->gprs[ARM_LR] = RETURN_TO | 1;
	_jump(cpu, address & ~1, MODE_THUMB);
	for (steps = 0; steps < MAX_STEPS; ++steps) {
		core->step(core);
		if (cpu->gprs[ARM_PC] == RETURN_TO + WORD_SIZE_THUMB && cpu->executionMode == MODE_THUMB) {
			break;
		}
	}
	return cpu->gprs[0];
}

void gsCallEnd(struct mCore* core) {
	struct ARMCore* cpu = core->cpu;
	int32_t pc = saved.gprs[ARM_PC] - (saved.mode == MODE_THUMB ? WORD_SIZE_THUMB : WORD_SIZE_ARM);
	memcpy(cpu->gprs, saved.gprs, sizeof(saved.gprs));
	_jump(cpu, pc, saved.mode);
	cpu->cpsr = saved.cpsr;
}
