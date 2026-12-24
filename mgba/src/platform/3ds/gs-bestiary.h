/* Enemigos derrotados, con sus datos (proyecto GoldenSun3DS).
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#ifndef GS_BESTIARY_H
#define GS_BESTIARY_H

#include <3ds.h>

#include <stdbool.h>

struct GUIFont;
struct GsRegionTexts;

#define GS_FOES_MAX 384
#define GS_FIRST_ENEMY 8 /* numero en el juego del de la fila 0 */

struct GsBestiaryView {
	bool open;
	s16 page;
	s16 picked; /* puesto en la lista, o -1: la lista */
	bool direct; /* abierto en una ficha: al volver se cierra */
	u16 item; /* solo los que sueltan este objeto, si no es 0 */
	u32 beaten[GS_FOES_MAX / 32];
};

/* game: 1 o 2; 0 si no es un juego compatible. texts: NULL si no se conoce esta version. */
void gsBestiaryLoadGame(int game, const u8* rom, size_t romSize, const struct GsRegionTexts* texts);
/* false si no hay datos de este juego */
bool gsBestiaryKnown(void);
void gsBestiaryShow(bool open);
/* Cuantos distintos se han derrotado. Dentro de la torre cuentan los de la torre y ram no se mira. */
int gsBestiaryCount(const u8* ram);
/* Cuantos distintos hay entre las filas que cumplen algo */
int gsBestiaryTotal(bool (*has)(int row));
const char* gsBestiaryName(int row);
/* enemy: su numero en el juego. Solo hay ficha de los ya derrotados. */
bool gsBestiaryHas(const u8* ram, int enemy);
void gsBestiaryShowEnemy(int enemy);
/* Los derrotados que sueltan un objeto */
bool gsBestiaryDrops(const u8* ram, unsigned item);
void gsBestiaryShowItem(unsigned item);
/* Su dibujo de combate, de pie en ese hueco; dark: solo la sombra */
void gsBestiaryPicture(int row, int x, int y, int w, int h, bool dark);
/* Lo mismo con el Djinni de un elemento */
void gsBestiaryDjinni(int element, int x, int y, int w, int h, bool dark);
void gsBestiaryRead(const u8* ram, struct GsBestiaryView* view);
void gsBestiaryTouch(const struct GsBestiaryView* view, int x, int y);
void gsBestiaryDraw(struct GUIFont* font, const struct GsBestiaryView* view);

#endif
