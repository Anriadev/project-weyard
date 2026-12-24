/* Letra, iconos y portadas de los propios juegos, leidos de la ROM de quien usa la consola.
 * El programa no incluye ninguno. No depende de la consola: se puede probar en un PC.
 * Formatos y posiciones: ver docs/RAM_MAP.md.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#ifndef GS_SKIN_H
#define GS_SKIN_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Iconos de menu de los juegos */
enum GsCommand {
	CMD_PSYNERGY = 1,
	CMD_ITEM = 2,
	CMD_LEAVE = 4,
	CMD_STATUS = 7,
	CMD_FIGHT = 14,
	CMD_DJINN = 15,
	CMD_SUMMON = 16,
	CMD_CONTINUE = 22,
	CMD_GUIDE = 23,
	CMD_MONSTER = 28,
	CMD_COINS = 32,
	CMD_FAST = 36,
	CMD_SAVE = 41,
	CMD_SCREEN = 43,
	CMD_ROUTE = 45,
};

enum {
	GS_ICON_SIDE = 16,
	GS_COMMAND_SIDE = 24,
	GS_HEAD_SIDE = 20,
	GS_GEM_SIDE = 10,
	GS_ENEMY_W = 128,
	GS_ENEMY_H = 64,
	GS_TITLE_W = 240,
	GS_TITLE_H = 160,
	GS_SMALL_COUNT = 96, /* letra pequeña: del espacio a la ultima ASCII */
	GS_LARGE_ROWS = 15,
	GS_SKIN_CHUNKS = 6,
};

/* Los pixeles salen en RGBA5551; los transparentes no se avisan */
typedef void (*GsSkinPut)(void* context, int x, int y, uint16_t color);

/* game: 1 o 2. true si la ROM es una de las versiones conocidas. */
bool gsSkinCheck(const uint8_t* rom, size_t size, int game);

/* Letra pequeña de los menus: 8 filas, un bit por pixel (el 0, a la izquierda) */
void gsSkinSmall(const uint8_t* rom, int game, int glyph, uint8_t rows[8]);
/* Letra de los dialogos: 15 filas, el bit 15 a la izquierda. code: Latin-1. Devuelve el ancho. */
int gsSkinLarge(const uint8_t* rom, int game, int code, uint16_t rows[GS_LARGE_ROWS]);

int gsSkinItems(int game);
int gsSkinSpells(int game);
bool gsSkinItem(const uint8_t* rom, size_t size, int game, int icon, GsSkinPut put, void* context);
bool gsSkinSpell(const uint8_t* rom, size_t size, int game, int icon, GsSkinPut put, void* context);
bool gsSkinCommand(const uint8_t* rom, size_t size, int game, int command, GsSkinPut put, void* context);
/* Cabeza del muñeco del protagonista (Isaac o Felix) mirando al frente, con un borde oscuro */
bool gsSkinHead(const uint8_t* rom, size_t size, int game, GsSkinPut put, void* context);
/* Gema dorada, con un borde oscuro, para señalar los tesoros */
bool gsSkinGem(const uint8_t* rom, size_t size, int game, GsSkinPut put, void* context);
/* Dibujo de combate de un enemigo (su numero en el juego), centrado en GS_ENEMY_W x GS_ENEMY_H */
/* false: el juego no le puso dibujo */
bool gsSkinEnemyDrawn(const uint8_t* rom, int game, int enemy);
bool gsSkinEnemy(const uint8_t* rom, size_t size, int game, int enemy, GsSkinPut put, void* context);
bool gsSkinTitle(const uint8_t* rom, size_t size, int game, GsSkinPut put, void* context);

/* Para no leer la ROM entera desde la tarjeta: trozo i que hace falta para la letra, los iconos
 * de menu, los retratos y la portada. Cada trozo puede depender de los anteriores. */
bool gsSkinChunk(const uint8_t* rom, int game, int i, uint32_t* at, uint32_t* length);

#endif
