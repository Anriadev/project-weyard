/* El recibidor de la Torre de Weyard: la sala de la arena del propio juego, con otros guiones y
 * dialogos. Solo cambia la copia de la ROM que hay en memoria, y mientras se esta dentro.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#ifndef GS_TOWERHUB_H
#define GS_TOWERHUB_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define GS_HUB_SCENE 312
#define GS_HUB_DOOR 1 /* entradas: por la puerta, y delante de la reja */
#define GS_HUB_GATE 0

enum GsHubWant {
	HUB_WANT_NOTHING,
	HUB_WANT_CLIMB, /* ha cruzado la reja */
	HUB_WANT_LEAVE,
	HUB_WANT_HEAL,
};

enum GsHubNews {
	HUB_NEWS_NOTHING,
	HUB_NEWS_WON,
	HUB_NEWS_LOST,
	HUB_NEWS_TOP,
	HUB_NEWS_AGAIN, /* ha llegado al ultimo que cabe en el tablero */
	HUB_NEWS_DAILY_WON,
	HUB_NEWS_DAILY_LOST,
};

/* Lo que se gana en un piso, ademas de los fragmentos */
#define GS_HUB_GAINS 9
enum GsHubGainKind {
	HUB_GAIN_NOTHING,
	HUB_GAIN_ITEM,
	HUB_GAIN_DJINNI,
	HUB_GAIN_SUMMON,
	HUB_GAIN_POWER,
	HUB_GAIN_PLACE, /* el piso desde el que se empieza ahora */
	HUB_GAIN_CHEST, /* con estos fragmentos */
	HUB_GAIN_FOUNTAIN,
	HUB_GAIN_MERCHANT,
	HUB_GAIN_ENDLESS,
	HUB_GAIN_CHOICE, /* una recompensa por elegir en la pantalla tactil */
	HUB_GAIN_STREAK = HUB_GAIN_CHEST + 15, /* dias seguidos con el reto superado; su texto va tras los de las reglas */
};

struct GsHubGain {
	uint8_t kind;
	uint8_t who;
	uint16_t value; /* objeto, Psinergia o piso */
};

/* Lo que cuentan los personajes */
struct GsHubFacts {
	int floor;
	int level;
	int price; /* de curar */
	int best;
	int reward;
	int start; /* piso del que se parte al perder o al volver */
	int rule; /* la del piso, o 0 */
	bool boss;
	bool enough; /* llega para curarse */
	bool hurt; /* hay a quien curar */
	bool choice; /* falta elegir la recompensa */
};

/* Despues de gsGearLoadGame, que comprueba que ese hueco de la ROM esta libre */
bool gsHubLoadGame(uint8_t* rom, size_t romSize, int region);
/* Pone o quita los dialogos, y lo que vende la tienda */
void gsHubOpen(bool open);
void gsHubStock(const uint16_t* items, int count);

/* En cada fotograma: false si la sala aun no esta cargada */
bool gsHubPrepare(uint8_t* ram, const struct GsHubFacts* facts);
/* Lo que han pedido, una sola vez */
enum GsHubWant gsHubWant(uint8_t* ram);
bool gsHubWanted(const uint8_t* ram);
void gsHubTell(uint8_t* ram, enum GsHubNews news, const struct GsHubGain* gains, int count);

#endif
