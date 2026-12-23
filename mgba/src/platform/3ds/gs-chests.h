/* Cofres y tesoros que faltan en cada lugar (proyecto GoldenSun3DS).
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#ifndef GS_CHESTS_H
#define GS_CHESTS_H

#include <3ds.h>

#include <stdbool.h>

struct GUIFont;
struct mCoreConfig;

enum GsChestKind {
	CHEST_ITEM,
	CHEST_COINS,
	CHEST_MIMIC,
	CHEST_TABLET, /* de invocacion */
};

struct GsChest {
	u8 place; /* numero del nombre del lugar */
	u8 kind; /* enum GsChestKind */
	u8 chest; /* 0: en una vasija, a la vista, enterrado... */
	u16 flag;
	u16 content; /* objeto o monedas */
	u16 scenes[2]; /* 0 si no se sabe */
};

/* Suceso del mapa que da un tesoro en el segundo juego */
struct GsChestEvent {
	u16 scene;
	u16 flag;
	u8 id;
};

#define GS_CHESTS_MAX 288
#define GS_CHEST_MARKS 16 /* en una misma escena; el maximo real es 10 */
#define GS_CHEST_PLACES 64

/* Todo lo que decide el aspecto de la pagina y del boton */
struct GsChestsView {
	bool open;
	bool marks; /* señalarlos en el mapa */
	s8 zone; /* la que se ve, o -1: la lista de lugares */
	s8 here; /* aquella en la que esta el grupo, o -1 */
	s8 page;
	s16 seen; /* tesoro del que se enseña el contenido, o -1 */
	u16 scene;
	u32 taken[GS_CHESTS_MAX / 32];
};

const struct GsChest* gsChestsData(int game, int* count);
const struct GsChestEvent* gsChestsEventData(int* count);

/* game: 1 o 2; 0 si no es un juego compatible. Mensajes con el primer nombre de lugar y de objeto. */
void gsChestsLoadGame(int game, unsigned placeNames, unsigned itemNames);
/* Desde el mapa: el lugar en el que se esta */
void gsChestsShow(bool open);
/* La lista de todos los lugares */
void gsChestsShowPlaces(void);
struct GsChestsView;
/* Cuantos hay; en done, los ya cogidos */
int gsChestsCount(const struct GsChestsView* view, int* done);
void gsChestsLoad(const struct mCoreConfig* config);
void gsChestsSave(struct mCoreConfig* config); /* solo si ha cambiado algo */
/* Si hay que señalar en el mapa los que faltan */
bool gsChestsMarked(void);
/* Segundo juego: sucesos con tesoro sin coger en la escena actual */
int gsChestsEvents(const u8* ram, u8 ids[GS_CHEST_MARKS]);
/* place: el de gsMapPlace */
void gsChestsRead(const u8* ram, int place, struct GsChestsView* view);
void gsChestsTouch(const struct GsChestsView* view, int x, int y);
void gsChestsDraw(struct GUIFont* font, const struct GsChestsView* view);

/* Boton sobre el mapa. false si no hay datos de este juego. */
bool gsChestsButton(struct GUIFont* font, const struct GsChestsView* view, int x, int y, int w, int h);

#endif
