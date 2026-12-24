/* Psinergias de cada personaje y pestaña Partida del panel tactil (proyecto GoldenSun3DS).
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#ifndef GS_SHORTCUTS_H
#define GS_SHORTCUTS_H

#include <3ds.h>

#include <stdbool.h>

#include "gs-slots.h"

struct mCore;
struct mCoreConfig;
struct GUIFont;

#define GS_SPELLS_MAX 32

struct GsSpell {
	u16 id;
	u8 member;
	u8 element;
	u8 cost;
	u16 icon;
	bool field; /* se puede lanzar desde el panel */
	bool heal; /* se puede curar con ella */
	bool usable; /* le llegan los PP y sigue en pie */
};

/* Todo lo que decide el aspecto de las Psinergias de un personaje */
struct GsSpellsView {
	struct GsSpell spells[GS_SPELLS_MAX];
	int count;
	int page;
	int place;
	int notice;
	bool marking; /* se estan eligiendo las favoritas */
	u32 marked; /* un bit por Psinergia de la lista */
	int favorites;
};

#define GS_FAVORITES 6

/* Las favoritas que se pueden usar con el grupo de ahora */
struct GsFavoritesView {
	struct GsSpell spells[GS_FAVORITES];
	int count;
	int place;
	int notice;
};

/* Lo mismo de la pestaña Partida */
struct GsQuickView {
	int notice;
	bool saved;
	struct GsSlotsView slots;
	bool fast;
	int screen;
	int transfer; /* enum GsTransferState */
	int transferLevel;
	bool transferConfirm;
	bool replaced; /* gsBackupsReplaced */
};

/* game: 1 o 2; 0 si no es un juego compatible. keep: se vuelve de la pausa al mismo juego. */
void gsShortcutsLoadGame(struct mCore* core, int game, unsigned spellNames, const u8* rom, size_t romSize, bool keep);
/* Otra vez las tablas: la torre pone Psinergias nuevas en la ROM */
void gsSpellsReload(int game, const u8* rom, size_t romSize);

/* Antes de abrir el menu de mGBA o de salir: deja la memoria del juego como estaba */
void gsShortcutsPause(struct mCore* core);

/* Una vez por vuelta, entre dos fotogramas del juego. Recibe las teclas de la consola y
 * devuelve las que debe ver el juego. Aqui se guarda, se carga y se lanza lo que se pidio. */
uint16_t gsShortcutsInput(struct mCore* core, uint16_t keys);

bool gsShortcutsFast(void);

/* Tamaño de la imagen: 0 original, 1 ampliada, 2 estirada. Recibe el que hay y devuelve el que
 * debe haber, que es otro si se toco su boton. */
int gsShortcutsScreen(int current);

/* true mientras se esta lanzando una Psinergia */
bool gsShortcutsCasting(void);

/* Debajo de la tarjeta del personaje. ram: EWRAM del juego. */
void gsSpellsReset(void); /* vuelve a la primera pagina */
void gsSpellsRead(const u8* ram, int member, struct GsSpellsView* view);
/* Devuelve la Psinergia tocada si es de curar, o 0: quien llama elige a quien */
unsigned gsSpellsTouch(const struct GsSpellsView* view, int x, int y);
void gsSpellsDraw(struct GUIFont* font, const struct GsSpellsView* view);

const char* gsSpellsName(unsigned id);
int gsSpellsIcon(unsigned id);
int gsSpellsElement(unsigned id);
/* Las de curar que tambien sirven en el campo, como las de Mia */
bool gsSpellsCanCast(const u8* ram, unsigned id);
void gsSpellsCast(int member, unsigned id);

/* Psinergias favoritas, debajo del mapa. Se guardan en la configuracion, aparte las de cada juego. */
#define FAVORITES_Y 177
void gsFavoritesLoad(const struct mCoreConfig* config);
void gsFavoritesSave(struct mCoreConfig* config); /* solo si han cambiado */
void gsFavoritesRead(const u8* ram, struct GsFavoritesView* view);
/* Si la tocada es de curar devuelve true y deja en member y spell cual es */
bool gsFavoritesTouch(const struct GsFavoritesView* view, int x, int* member, unsigned* spell);
void gsFavoritesDraw(struct GUIFont* font, const struct GsFavoritesView* view);

/* ram: EWRAM del juego */
void gsQuickRead(const u8* ram, struct GsQuickView* view);
void gsQuickTouch(const struct GsQuickView* view, int x, int y);
void gsQuickDraw(struct GUIFont* font, const struct GsQuickView* view);

#endif
