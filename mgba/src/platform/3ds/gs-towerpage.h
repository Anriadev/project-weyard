/* Pagina de la Torre de Weyard en la pantalla tactil, mientras se esta dentro.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#ifndef GS_TOWERPAGE_H
#define GS_TOWERPAGE_H

#include <3ds.h>

#include "gs-tower.h"

struct GUIFont;

#define GS_TOWER_CELLS 40 /* huecos de una pagina del album */
#define GS_TOWER_ROWS 5 /* objetos que se ven a la vez */

enum GsTowerPage {
	TOWER_PAGE_MAIN,
	TOWER_PAGE_GEAR, /* la lista de lo que se vende */
	TOWER_PAGE_FORGE, /* mejorar lo que se lleva puesto */
	TOWER_PAGE_CHOICE, /* la recompensa de un jefe */
	TOWER_PAGE_DIARY,
	TOWER_PAGE_BOSSES,
	TOWER_PAGE_DEEDS,
	TOWER_PAGE_ALBUM, /* las clases, y una de ellas */
	TOWER_PAGE_SHELF,
	TOWER_PAGE_DAILY, /* el reto de hoy */
	TOWER_PAGE_LAP, /* el tramo recien superado */
	TOWER_PAGE_HELP, /* que es cada cosa; sale sola la primera vez */
};

/* Todo lo que decide su aspecto */
struct GsTowerPageView {
	bool open;
	enum GsTowerPage which;
	bool sure; /* se ha tocado «Salir» una vez */
	int doubt; /* se ha tocado otro tramo, o el modo dificil, con este a medias */
	struct GsTowerView tower;
	int page; /* de la tienda o de los jefes */
	int pages;
	struct {
		uint16_t item; /* 0: hueco vacio */
		struct GsGearStats stats;
	} rows[GS_TOWER_ROWS];
	int smith; /* de quien es lo que se mejora */
	struct GsTowerForge forges[GS_TOWER_ROWS];
	int pick; /* recompensa o pieza tocada una vez */
	struct GsGearStats prize;
	struct GsTowerDiary diary;
	int enemies;
	struct GsTowerDaily daily;
	int have[ALBUM_MAX];
	int total[ALBUM_MAX];
	enum GsTowerAlbum album;
	struct GsTowerPiece cells[GS_TOWER_CELLS];
	int count; /* huecos llenos */
	int cell; /* el tocado */
	bool over; /* hay un tramo recien superado */
	struct GsTowerLap lap;
};

/* itemNames, itemTexts, spellTexts: mensajes con el nombre y la descripcion del primer objeto, y la de la primera Psinergia */
void gsTowerPageLoadGame(unsigned itemNames, unsigned itemTexts, unsigned spellTexts);
void gsTowerPageShow(bool open);
void gsTowerPageRead(struct GsTowerPageView* view);
void gsTowerPageTouch(const struct GsTowerPageView* view, int x, int y);
void gsTowerPageDraw(struct GUIFont* font, const struct GsTowerPageView* view);

#endif
