/* Ranuras de guardado rapido, con imagen (proyecto GoldenSun3DS).
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#ifndef GS_SLOTS_H
#define GS_SLOTS_H

#include <3ds.h>

#include <stdbool.h>

struct mCore;
struct GUIFont;

enum GsSlotsMode {
	SLOTS_CLOSED,
	SLOTS_SAVE,
	SLOTS_LOAD,
};

/* Todo lo que decide el aspecto de la pagina */
struct GsSlotsView {
	int mode; /* enum GsSlotsMode */
	int confirm; /* ranura que espera otro toque, o -1 */
	int version; /* cambia con cada lectura */
};

void gsSlotsDeinit(void);
/* game: 1 o 2; 0 si no es un juego compatible */
void gsSlotsLoadGame(struct mCore* core, int game);
bool gsSlotsAny(void);

void gsSlotsShow(enum GsSlotsMode mode);
void gsSlotsRead(struct GsSlotsView* view);
void gsSlotsTouch(const struct GsSlotsView* view, int x, int y);
/* note: aviso en la franja de abajo, o NULL */
void gsSlotsDraw(struct GUIFont* font, const struct GsSlotsView* view, const char* note);

/* Una vez por vuelta, entre dos fotogramas del juego. Devuelve lo que se ha pedido hacer con slot. */
enum GsSlotsMode gsSlotsRun(struct mCore* core, int* slot);
bool gsSlotsSave(struct mCore* core, int slot);
bool gsSlotsLoad(struct mCore* core, int slot);

#endif
