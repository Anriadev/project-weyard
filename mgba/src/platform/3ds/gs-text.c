/* Lectura de textos desde la ROM cargada (Golden Sun 1 y 2).
 * Los textos no se incluyen aqui: se descomprimen de la ROM de quien juega.
 *
 * Formato: cada simbolo se codifica con un arbol de Huffman elegido por el
 * simbolo anterior. El arbol va en preorden (0 = nodo, 1 = hoja) y sus hojas,
 * de 12 bits, estan guardadas hacia atras justo antes del arbol.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include "gs-text.h"

#include <string.h>

#define ROM_BASE 0x08000000
#define SEARCH_LIMIT 0x100000
#define MAX_SYMBOLS 96
#define MAX_TREE_BITS 0x4000
#define NEW_LINE 3

static const uint8_t* rom = NULL;
static uint32_t romSize;
static uint32_t contexts;
static uint32_t banks;

static uint32_t _r8(uint32_t offset) {
	return offset < romSize ? rom[offset] : 0;
}

static uint32_t _r16(uint32_t offset) {
	return _r8(offset) | (_r8(offset + 1) << 8);
}

static uint32_t _r32(uint32_t offset) {
	return _r16(offset) | (_r16(offset + 2) << 16);
}

static uint32_t _bit(uint32_t base, uint32_t bit) {
	return (_r8(base + (bit >> 3)) >> (bit & 7)) & 1;
}

/* Busca dos instrucciones ARM seguidas y devuelve la posicion que les sigue */
static uint32_t _findAfter(uint32_t start, uint32_t a, uint32_t b) {
	uint32_t limit = romSize < SEARCH_LIMIT ? romSize : SEARCH_LIMIT;
	uint32_t i;
	for (i = start; i + 12 <= limit; i += 4) {
		if (_r32(i) == a && _r32(i + 4) == b) {
			return i + 8;
		}
	}
	return 0;
}

bool gsTextInit(const uint8_t* data, size_t size) {
	rom = data;
	romSize = size;
	/* Las tablas se localizan por el codigo del juego que las usa */
	uint32_t decoder = data ? _findAfter(0, 0xE92D0060, 0xE890000E) : 0;
	uint32_t contextsAt = decoder ? _findAfter(decoder, 0xE8BD0060, 0xE12FFF1E) : 0;
	uint32_t banksAt = contextsAt ? _findAfter(contextsAt, 0xE880000E, 0xE12FFF1E) : 0;
	if (banksAt) {
		contexts = _r32(contextsAt) - ROM_BASE;
		banks = _r32(banksAt) - ROM_BASE;
		if (contexts < romSize && banks < romSize) {
			return true;
		}
	}
	rom = NULL;
	return false;
}

void gsTextDeinit(void) {
	rom = NULL;
}

/* Los juegos usan un codigo por letra, igual que Latin-1; el panel, UTF-8 */
static size_t _put(char* out, size_t at, size_t size, uint32_t code) {
	if (code >= 0x20 && code < 0x7F && at + 1 < size) {
		out[at++] = code;
	} else if (code >= 0xA0 && code < 0x100 && at + 2 < size) {
		out[at++] = 0xC0 | (code >> 6);
		out[at++] = 0x80 | (code & 0x3F);
	}
	return at;
}

void gsTextName(const uint8_t* name, size_t length, char* out, size_t outSize) {
	size_t written = 0;
	size_t i;
	for (i = 0; i < length && name[i]; ++i) {
		written = _put(out, written, outSize, name[i]);
	}
	out[written] = '\0';
}

bool gsTextRead(unsigned message, char* out, size_t outSize) {
	if (!rom || !outSize) {
		return false;
	}
	uint32_t bank = banks + (message >> 8) * 8;
	uint32_t data = _r32(bank) - ROM_BASE;
	uint32_t lengths = _r32(bank + 4) - ROM_BASE;
	unsigned i;
	for (i = message & 0xFF; i; --i) {
		uint32_t length;
		do {
			if (lengths >= romSize) {
				return false;
			}
			length = _r8(lengths++);
			data += length;
		} while (length == 0xFF);
	}

	size_t written = 0;
	uint32_t dataBit = 0;
	uint32_t symbol = 0;
	bool skipNext = false;
	for (i = 0; i < MAX_SYMBOLS; ++i) {
		uint32_t context = contexts + (symbol >> 8) * 8;
		uint32_t tree = _r32(context) - ROM_BASE + _r16(_r32(context + 4) - ROM_BASE + (symbol & 0xFF) * 2);
		if (tree >= romSize || data >= romSize) {
			return false;
		}
		uint32_t treeBit = 0;
		uint32_t leaf = 0;
		while (!_bit(tree, treeBit++)) {
			if (treeBit > MAX_TREE_BITS) {
				return false;
			}
			if (!_bit(data, dataBit++)) {
				continue;
			}
			/* Rama derecha: saltar el subarbol izquierdo contando sus hojas */
			int pending = 1;
			while (pending) {
				if (treeBit > MAX_TREE_BITS) {
					return false;
				}
				if (_bit(tree, treeBit++)) {
					++leaf;
					--pending;
				} else {
					++pending;
				}
			}
		}
		uint32_t at = tree - (leaf + (leaf >> 1));
		uint32_t high = _r8(at - 1);
		uint32_t low = _r8(at - 2);
		symbol = leaf & 1 ? ((high & 0xF) << 8) | low : (high << 4) | (low >> 4);
		if (!symbol) {
			out[written] = '\0';
			return true;
		}
		if (skipNext) {
			skipNext = false;
		} else if (symbol == 29) {
			/* Clase de articulo: codigo y un operando */
			skipNext = true;
		} else if (symbol == NEW_LINE) {
			written = _put(out, written, outSize, ' ');
		} else {
			written = _put(out, written, outSize, symbol);
		}
	}
	return false;
}
