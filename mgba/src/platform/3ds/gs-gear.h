/* Lo inventado para la torre de Project Weyard en Golden Sun: The Lost Age: objetos, Djinn y Psinergias.
 *
 * Ocupan filas que el juego tiene vacias («?») y que nada entrega. Solo se cambia la copia de la ROM
 * que hay en la memoria de la consola, nunca el archivo. Los iconos son dibujos
 * nuestros (tools/torre/iconos.py). Los Djinn inventados toman el sitio de filas vacias y de algunos del
 * primer juego.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#ifndef GS_GEAR_H
#define GS_GEAR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define GS_GEAR 154 /* los cuarenta primeros, uno por jefe; hasta GS_PRIZES, de la torre sin fin; los demas se venden */
#define GS_PRIZES 64
#define GS_POWERS 120
#define GS_TOWER_FLOORS 200
#define GS_TOWER_PARTS 20 /* tramos de diez pisos */
#define GS_STOCK_PARTS 35 /* tramos con tienda propia, contando los de la torre sin fin */
#define GS_TOWER_STOCK 24
#define GS_BOOST_FIRST 191 /* los objetos que suben un dato para siempre */
#define GS_BOOST_LAST 196

struct GsPower {
	uint16_t ability;
	int8_t who; /* personaje que la aprende, -1 si es de un Djinni, o -2 si es el golpe de un arma */
	uint8_t level;
};

/* false si esta version del juego no se conoce. Se puede llamar otra vez con la misma ROM. */
bool gsGearLoadGame(int game, uint8_t* rom, size_t romSize);
/* Dentro de la torre las cosas valen fragmentos; fuera, lo de siempre */
void gsGearOpen(bool open);
/* En la torre sin fin, lo que sube los datos cuesta mas */
void gsGearBoosts(bool dear);
/* Lo que se vende en un tramo: numeros de objeto. Devuelve cuantos. */
int gsGearStock(int part, uint16_t items[GS_TOWER_STOCK]);
const struct GsPower* gsGearPower(int which);
int gsGearPiece(int which); /* numero de objeto de uno de los inventados */
int gsGearFloor(int which); /* piso del jefe que lo da, o de la tienda */

struct GsGearStats {
	int kind; /* 1 arma, 2 armadura, 3 escudo, 4 casco, 5 botas, 8 anillo, 9 camisa; 0 y 6, lo demas */
	int price;
	int attack;
	int defense;
	int users; /* un bit por personaje */
	int forged; /* mejoras que lleva */
	int unleash; /* Psinergia que suelta al golpear, o 0 */
	struct {
		int kind;
		int amount;
	} effects[4];
};
/* Mejoras, solo dentro de la torre: valen para todas las piezas iguales, y fuera de ella no existen */
#define GS_FORGE_MOST 5
void gsGearForge(int item, int level);
int gsGearForged(int item);
bool gsGearForgeNext(int item, int* more, bool* attack, int* price); /* lo que suma la siguiente mejora. false: no admite mas */
void gsGearStats(int item, struct GsGearStats* stats);

#endif
