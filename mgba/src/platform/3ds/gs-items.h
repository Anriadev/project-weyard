/* Pasar, cambiar, equipar y quitar objetos desde el panel (proyecto GoldenSun3DS).
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#ifndef GS_ITEMS_H
#define GS_ITEMS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "gs-stats.h"

struct mCore;

/* Hueco del inventario: numero de objeto, equipado, roto y cantidad menos uno */
#define ITEM_ID(ITEM) ((ITEM) & 0x1FF)
#define ITEM_EQUIPPED 0x200
#define ITEM_BROKEN 0x400
#define ITEM_COUNT(ITEM) (((ITEM) >> 11) + 1)

enum GsItemsNote {
	ITEMS_NOTE_NONE,
	ITEMS_NOTE_EQUIPPED,
	ITEMS_NOTE_REMOVED,
	ITEMS_NOTE_GIVEN,
	ITEMS_NOTE_TRADED,
	ITEMS_NOTE_FULL,
	ITEMS_NOTE_STUCK,
	ITEMS_NOTE_FAILED,
	ITEMS_NOTE_BUSY,
};

/* Que pasa si se quiere dar un objeto a otro personaje */
enum GsItemsGive {
	ITEMS_GIVE_OK,
	ITEMS_GIVE_TRADE, /* no le quedan huecos: hay que recibir otro a cambio */
	ITEMS_GIVE_FULL, /* ya tiene todos los que caben de ese */
	ITEMS_GIVE_STUCK, /* equipado y maldito: no se puede soltar */
};

/* game: 1 o 2; 0 si no es un juego compatible */
void gsItemsLoadGame(int game, const uint8_t* rom, size_t romSize);

/* false si esta version del juego no se conoce: el panel solo mira */
bool gsItemsCanEdit(void);

/* Datos del objeto en la ROM. item: contenido del hueco. */
bool gsItemsCanEquip(int member, uint16_t item);
int gsItemsIcon(uint16_t item); /* -1 si no se conoce */
bool gsItemsSticky(uint16_t item); /* una vez equipado no se puede quitar */

/* ram: EWRAM del juego */
enum GsItemsGive gsItemsCheckGive(const uint8_t* ram, uint16_t item, int target);
int gsItemsMaxGive(const uint8_t* ram, uint16_t item, int target);

/* Piden un cambio; se hace en gsItemsRun, en cuanto el juego este en calma. item es lo que el
 * jugador vio en el hueco: si ya no esta ahi, no se hace nada */
void gsItemsEquip(int member, int slot, uint16_t item);
void gsItemsRemove(int member, int slot, uint16_t item);
void gsItemsGive(int member, int slot, uint16_t item, int target, int amount);
void gsItemsTrade(int member, int slot, uint16_t item, int target, int otherSlot, uint16_t otherItem);
void gsItemsCancel(void);

enum GsItemsCompare {
	ITEMS_COMPARE_WAIT, /* se calcula en gsItemsRun, en cuanto el juego este en calma */
	ITEMS_COMPARE_READY,
	ITEMS_COMPARE_STUCK, /* lo que lleva puesto esta maldito y no lo puede soltar */
	ITEMS_COMPARE_WORN, /* es justo lo que lleva */
};

/* Como quedaria un personaje si se equipara ese objeto, lo tenga o no */
enum GsItemsCompare gsItemsCompare(const uint8_t* ram, int member, uint16_t item, struct GsStats* after);

/* Una vez por vuelta, entre dos fotogramas del juego */
void gsItemsRun(struct mCore* core);

enum GsItemsNote gsItemsNote(void);

#endif
