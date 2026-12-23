/* Pasar la partida terminada de Golden Sun a Golden Sun: The Lost Age (proyecto GoldenSun3DS).
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#ifndef GS_TRANSFER_H
#define GS_TRANSFER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

struct mCore;

enum GsTransferState {
	TRANSFER_NONE, /* no es el segundo juego, o no se conoce esta version */
	TRANSFER_NO_SAVE,
	TRANSFER_UNFINISHED,
	TRANSFER_TOO_LATE, /* Isaac y los suyos ya estan en el grupo */
	TRANSFER_DONE, /* ya se paso; se puede repetir */
	TRANSFER_READY,
};

/* Al cargar un juego. rom se escribe un momento durante el traspaso y queda como estaba. */
void gsTransferLoadGame(int game, uint8_t* rom, size_t romSize);

/* Guardado del primer juego. Se queda con la partida terminada con mas horas. */
void gsTransferRead(const uint8_t* save, size_t size);

/* ram: EWRAM del segundo juego */
enum GsTransferState gsTransferState(const uint8_t* ram);
/* Nombre y nivel del protagonista de la partida encontrada */
const char* gsTransferName(void);
int gsTransferLevel(void);

void gsTransferAsk(void);
void gsTransferCancel(void);

/* Una vez por vuelta. 1: hecho; -1: no se pudo; 0: nada que decir */
int gsTransferRun(struct mCore* core);

#endif
