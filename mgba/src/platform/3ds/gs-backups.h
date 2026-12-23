/* Copias de seguridad de las partidas (proyecto GoldenSun3DS).
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#ifndef GS_BACKUPS_H
#define GS_BACKUPS_H

#include <3ds.h>

#include <stdbool.h>

struct mCore;
struct GUIFont;

/* Lo que decide el aspecto de la pagina */
struct GsBackupsView {
	bool open;
	bool failed;
	int count;
	int confirm; /* la que se ha tocado una vez; -1: ninguna */
	int version; /* cambia con la lista */
};

/* Al abrir un juego, no al volver de la pausa: guarda una copia si la partida ha cambiado */
void gsBackupsOpenGame(struct mCore* core);
int gsBackupsCount(void);
/* true si el estado con el que se abrio el juego trae otra partida que la de la tarjeta */
bool gsBackupsReplaced(void);

void gsBackupsShow(bool open);
void gsBackupsRead(struct GsBackupsView* view);
void gsBackupsTouch(int x, int y);
void gsBackupsDraw(struct GUIFont* font, const struct GsBackupsView* view);

/* Entre dos fotogramas. Recupera la que se pidio y reinicia el juego; true si lo hizo. */
bool gsBackupsRun(struct mCore* core);

#endif
