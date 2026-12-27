/* La Torre de Weyard: doscientos pisos de combates en Golden Sun: The Lost Age.
 *
 * Para empezar un combate basta con pedirselo al juego como hace un encuentro al andar: el numero de
 * formacion en el estado del campo. La formacion y sus enemigos se preparan antes en la copia de la
 * ROM que hay en memoria, y se dejan como estaban al acabar. Entre combates el grupo espera en el
 * recibidor (gs-towerhub.c), donde los fragmentos hacen de monedas. Que hay en cada piso lo reparte
 * tools/torre/pisos.py. Direcciones: ver docs/RAM_MAP.md.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include "gs-tower.h"

#include "gs-call.h"
#include "gs-region.h"
#include "gs-text.h"
#include "gs-towerhub.h"

#include <mgba/core/config.h>
#include <mgba/core/core.h>
#include <mgba/internal/gba/gba.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define ROM_SIZE 0x1000000

/* Formaciones: 5 enemigos (u16), 5 minimos, 5 maximos, colocacion */
#define FORMATION_SIZE 24
#define FORMATION_OFF_LEAST 10
#define FORMATION_OFF_MOST 15
#define FORMATION_OFF_PLACING 20
#define KINDS 5
#define PLACING_CENTER 2
#define FORMATIONS 660
#define FORMATION_OURS 1 /* la de un Djinni que no sale nunca */
#define ENEMY_FIRST 8

#define ENEMIES 0xB9E7C
#define ENEMY_SIZE 76
#define ENEMY_OFF_LEVEL 15
#define ENEMY_OFF_STATS 16 /* PV, PP, ataque, defensa y agilidad (u16) */
#define ENEMY_OFF_ACTIONS 27 /* por turno */
#define ENEMY_OFF_REGEN 28
#define ENEMY_OFF_ELEMENTS 42 /* fila de la tabla de elementos */
#define ENEMY_OFF_ABILITIES 46
#define ENEMY_OFF_COINS 66
#define ENEMY_OFF_SPOILS 68
#define ENEMY_OFF_CHANCE 70
#define ENEMY_OFF_EXPERIENCE 72
#define ENEMY_ABILITIES 8
#define LEVEL_MAX 99
#define STAT_HP 0
#define STAT_ATTACK 2
#define STAT_DEFENSE 3
#define STAT_AGILITY 4
#define ROWS_MAX 14
#define ACTIONS_MOST 2 /* hasta el piso ACTIONS_FLOOR */
#define ACTIONS_FLOOR 150
#define HP_MOST 30000

/* Nivel de cada elemento, y luego poder y resistencia de cada uno, seguidos */
#define ELEMENT_ROWS 0xC6684
#define ELEMENT_ROW_SIZE 24
#define ELEMENT_ROW_OURS 1 /* la que se cambia en los pisos de un solo elemento */
#define ELEMENT_ROW_OFF_POWER 8
#define ELEMENT_ROW_OFF_RESIST 10
#define LATE_START 1.6f /* fuerza de los enemigos normales al empezar la torre sin fin */
#define POWER_MOST 400
#define FORCE_HASTE 150 /* desde aqui, ademas de pegar mas actuan una vez mas, y otra por cada paso */
#define FORCE_STEP 50
/* Las esferas del Mago Estelar: con mas turnos se curan unas a otras sin parar */
#define SPHERE_FIRST 370
#define SPHERE_LAST 373
#define RESIST_ALL 210
#define RESIST_WEAK 60

#define ABILITIES 0xB7C14
#define ABILITY_SIZE 12
#define ABILITY_COUNT 734
#define ABILITY_ATTACK 1
#define ABILITY_FLEE 498
#define EFFECT_CALL_ANY 0x32
#define EFFECT_CALL_SAME 0x33
#define EFFECT_REVIVE 0x57
#define CALLS_FLOOR 60 /* hasta aqui, los que llaman a otros pueden hacerlo, y poco */
#define KIND_CURE 1
#define SUMMONS 0xC150C

#define CHARACTERS 0xC0F4C
#define CHARACTER_SIZE 180
#define CHARACTER_OFF_LEVEL 150
#define CHARACTER_OFF_ITEMS 152
#define CHARACTER_ITEMS 13

/* IWRAM: puntero al estado del campo, y dentro el encuentro pedido */
#define FIELD_POINTER 0x0300006C
#define BATTLE_POINTER 0x03000024
#define BATTLE_OFF_SHIELD 2152 /* el campo que protege a Poseidon hasta usar el Tridente */
#define FIELD_OFF_REQUESTS 340
#define FIELD_REQUESTS 14
#define FIELD_BUTTONS_FIRST 3 /* abrir el menu, A y START */
#define FIELD_BUTTONS_LAST 5
#define FIELD_OFF_EXIT 344
#define FIELD_OFF_ENCOUNTER 356
#define FIELD_OFF_CUE 362
#define EXIT_AS_SET -1 /* a la escena que ya este puesta */

/* EWRAM */
#define JOINED_FLAGS 0x40
#define DJINN_FLAGS 0x46 /* 20 bits por elemento */
#define DJINN_FLAGS_SIZE 10
#define FLAG_BIT(N) (JOINED_FLAGS + ((N) >> 3)), (1 << ((N) & 7))
#define FLAG_BATTLE 0x08 /* en GS_FLAGS */
#define FLAG_HARD 0x2E /* el modo dificil del juego: la torre ya trae el suyo */
#define FLAG_NO_ENCOUNTERS 0x160
#define FLAG_CANNOT_SAVE 0x17C
#define FLAG_ARENA 0x17E /* con el, el menu solo deja cambiar los ajustes */
#define SIDE 0x24C /* invocaciones, monedas y Djinn fuera de activo */
#define SIDE_SIZE 0x12C
#define SIDE_OFF_COUNT 0x128
#define COINS 0x250
#define SHOP_CREDIT 0x378 /* al gastar mucho, la tienda regala boletos */
#define LEADER 0x454 /* quien camina */
#define WALKER 5
#define MARK 0x3A0 /* bytes que el juego no usa, dentro de lo que guarda */
#define STATE 0x420
#define STATE_ENTRANCE 0x02
#define STATE_BACKGROUND 0x16
#define STATE_MUSIC 0x2E
#define STATE_PARTY 0x38
#define STATE_SLEEP 0x6A
#define STATE_BATTLE_TYPE 0x6B
#define BOARD 0x510 /* lo que marca el tablero de encima de la reja */
#define SCENE_FIRST 2 /* antes, el titulo y elegir nombre */
#define HUB_CUE 1
/* START y A aceptan el nombre; las B contestan que no a traer datos del primer juego, y salen de alli */
#define BOOT_FIRST 120
#define BOOT_STEP 20
#define BOOT_PRESS 4
#define BOOT_KEYS 5
#define BOOT_AGAIN 1200 /* si para entonces no ha llegado, otra vez desde el principio y a otro ritmo */
#define BOOT_TRIES 4
#define KEY_BIT_A 1
#define KEY_BIT_B 2
#define KEY_BIT_START 8
#define STATE_RESULT 0x76
#define NO_ESCAPE 2
#define RESULT_LOST -1

#define UNITS 0x520
#define UNIT_SIZE 0x14C
#define MEMBERS 8
#define UNIT_NAME 15
#define UNIT_OFF_LEVEL 0x0F
#define UNIT_OFF_MAX 0x34
#define UNIT_OFF_NOW 0x38
#define UNIT_OFF_PSYNERGY 0x58
#define UNIT_OFF_ITEMS 0xD8
#define UNIT_OFF_DJINN 0xF8
#define UNIT_OFF_DJINN_SET 0x108
#define UNIT_OFF_DJINN_COUNT 0x118
#define UNIT_DJINN_SIZE 0x24 /* los que tiene, los activos y cuantos */
#define UNIT_OFF_EXPERIENCE 0x124
#define UNIT_OFF_SIDE 298
#define UNIT_OFF_WHO 330
#define SIDE_ENEMY 1
/* Los enemigos de la batalla en curso, y cuales de ellos son Djinn sueltos */
#define FOES 0x308C8
#define FOES_MAX 6
#define FOE_DJINNI 9
#define FOE_DJINNI_LAST 66
#define UNIT_OFF_POISON 305
#define PSYNERGIES 32
#define PSYNERGY_MASK 0x3FFF
#define PSYNERGY_LENT 0xC000 /* la da la clase o un objeto */
#define SLOTS 15
#define ITEM_MASK 0x1FF
#define ITEM_WORN 0x200
#define ELEMENTS 4
#define DJINN_EACH 20
#define DJINN_HELD 10

#define MUSIC_BATTLE 50
#define MUSIC_BOSS 52
#define MUSIC_TOP 57

#define PATIENCE 45
#define START_PATIENCE 600
#define NOTE_FRAMES 240
#define TRAVEL_PATIENCE 900
#define CHECK_FRAMES 60
/* Lo que se recupera solo despues de cada piso, en tanto por ciento, y lo que cobra la sanadora */
#define REST_FLOOR 10
#define REST_BOSS 60
#define REST_BLESSED 35
#define HEAL_BASE 5
#define HEAL_FLOOR 2
#define SHARDS_MAX 999999
#define START_LEVEL 5
#define TOP_LEVEL 90 /* en el piso 200 */
#define SECOND 60 /* fotogramas */

/* Paradas del camino, por el ultimo numero del piso superado */
#define STOP_CHEST 2
#define STOP_MERCHANT 4
#define STOP_FOUNTAIN 7
/* Los objetos de la torre sin fin, cada 25 pisos desde el 225 */
#define LATE_GEAR 25

enum {
	CALL_ADD, CALL_PSYNERGY, CALL_CALCULATE, CALL_GAUGES, CALL_LEARN, CALL_INIT, CALL_LEVEL_UP_TO, CALL_EXPERIENCE,
	CALL_DJINN_GIVE, CALL_DJINN_SET, CALL_DJINN_RECOVERED, CALL_CLEAR_SHORTCUTS, CALL_MAX
};

static const struct {
	uint32_t entry;
	uint32_t address;
} routines[CALL_MAX] = {
	[CALL_ADD] = { 0xAD000 + 4 * 8, 0x080AED6D },
	[CALL_PSYNERGY] = { 0xAD000 + 81 * 8, 0x080B02D5 },
	[CALL_CALCULATE] = { 0xAD000 + 1 * 8, 0x080AD3F9 },
	[CALL_GAUGES] = { 0xAD000 + 26 * 8, 0x080AEA31 },
	[CALL_LEARN] = { 0xAD000 + 16 * 8, 0x080AF6F5 },
	[CALL_INIT] = { 0xAD000 + 20 * 8, 0x080AF7AD },
	[CALL_LEVEL_UP_TO] = { 0xAD000 + 51 * 8, 0x080AFBB5 },
	[CALL_EXPERIENCE] = { 0xAD000 + 64 * 8, 0x080AF8D1 },
	[CALL_DJINN_GIVE] = { 0xAD000 + 42 * 8, 0x080B0B79 },
	[CALL_DJINN_SET] = { 0xAD000 + 43 * 8, 0x080B0C9D },
	[CALL_DJINN_RECOVERED] = { 0xAD000 + 45 * 8, 0x080B0D59 },
	[CALL_CLEAR_SHORTCUTS] = { 0xC8000 + 186 * 8, 0x080D2455 },
};

static const uint32_t formationTables[2] = { 0x12CE7C, 0x12CE94 };

struct Floor {
	uint16_t rows[KINDS];
	uint8_t counts[KINDS];
	int8_t djinni; /* elemento x 20 + numero, o -1 */
	int8_t summon;
	uint16_t item;
};
#include "gs-towerfloors.h"

/* Los que cambian de forma o llaman a otros en pleno combate */
static const struct {
	uint16_t row;
	uint16_t first;
	uint16_t last;
} followers[] = { { 361, 361, 369 }, { 156, 370, 373 } };

static const uint8_t backgrounds[] = { 86, 84, 101, 98, 95, 89, 102, 106 };
#define BACKGROUND_BOSS 99

/* Con que empieza cada uno: arma, ropa y remedios */
static const uint16_t beginnings[MEMBERS][5] = {
	{ 16, 90, 118, 180, 187 }, { 16, 90, 118, 180, 0 }, { 16, 90, 0, 180, 0 }, { 55, 89, 136, 180, 187 },
	{ 16, 90, 118, 180, 0 }, { 16, 89, 0, 180, 0 }, { 55, 89, 136, 180, 0 }, { 16, 90, 118, 180, 0 },
};
/* Quienes se reparten los Djinn de Venus, Mercurio, Marte y Jupiter */
static const uint8_t keepers[ELEMENTS][2] = { { 0, 4 }, { 3, 7 }, { 1, 5 }, { 2, 6 } };

static uint8_t* cart = NULL;
static uint32_t calls[CALL_MAX];
static uint32_t formations;
static uint32_t enemies;
static uint32_t abilities;
static uint32_t characters;
static uint32_t elementRows;
static uint32_t summonTable;

#define ENEMY_ROWS 384
#define GS_TOWER_SUMMONS 29
#define GS_TOWER_BASICS 4 /* las que se saben desde el principio */
#define ITEM_BITS 512
#define RARE_ITEMS 3 /* lo que trae el mercader hasta el piso 200 */
enum { DEED_FAST = 1, DEED_WHOLE = 2 };
#define FAST_BOSS 60 /* segundos */

/* Lo que se guarda en el archivo */
static struct Kept {
	char magic[4];
	uint32_t size;
	uint32_t sum; /* de lo que sigue */
	uint32_t best;
	uint8_t given[8]; /* un bit por jefe: su objeto ya esta entregado */
	uint8_t order[MEMBERS];
	uint8_t djinn[DJINN_FLAGS_SIZE];
	uint8_t spare[2];
	uint8_t side[SIDE_SIZE];
	uint8_t units[MEMBERS][UNIT_SIZE];
	/* Desde aqui, lo que no tenia la primera version */
	uint32_t wins;
	uint32_t losses;
	uint32_t deeds; /* logros que no salen de lo demas */
	uint32_t specials;
	uint16_t offer; /* piso del jefe cuya recompensa esta por elegir */
	uint8_t fresh; /* 1: era la primera vez que caia; 2: la primera en el modo dificil */
	uint8_t blessing;
	uint16_t times[GS_TOWER_BOSSES];
	uint8_t beaten[ENEMY_ROWS / 8]; /* un bit por fila */
	uint8_t found[ITEM_BITS / 8];
	uint16_t laps[GS_TOWER_PARTS]; /* segundos de combate del mejor paso por cada tramo; 0: ninguno */
	uint16_t day; /* dia del ultimo reto visto, desde 1970, y piso al que equivale */
	uint16_t height;
	uint16_t dayWon; /* dia del ultimo superado */
	uint16_t streak;
	uint16_t streakBest;
	uint16_t dailies;
	uint8_t hard;
	uint8_t medals[GS_TOWER_BOSSES / 8]; /* un bit por jefe vencido en el modo dificil */
	uint8_t later[64 - GS_TOWER_PARTS * 2 - 12 - 1 - GS_TOWER_BOSSES / 8];
	/* Desde aqui, lo que no tenia la segunda */
	uint8_t forged[ITEM_BITS / 2]; /* medio byte por objeto: sus mejoras */
	/* Desde aqui, lo que no tenia la tercera */
	uint32_t luck; /* distinta en cada torre */
	uint16_t wheel[GS_TOWER_WHEEL]; /* los premios de esta semana */
	uint16_t week; /* desde 1970, y el piso que valia al empezar */
	uint16_t weekHeight;
	uint16_t spun; /* dia de la ultima tirada */
	uint16_t spins;
	uint16_t events; /* los aparecidos, y los ganados */
	uint16_t eventsWon;
	uint16_t eventLike; /* piso del que salen sus enemigos, y al que equivale */
	uint16_t eventHeight;
	uint8_t event;
	uint8_t eventDjinni;
	uint8_t dry; /* pisos ganados sin que aparezca nada */
	uint8_t last;
	uint32_t known; /* las invocaciones aprendidas: en la RAM el juego rehace las dieciseis primeras en cada combate */
	uint8_t walker; /* quien camina por la sala, mas uno; 0: el de siempre */
	uint8_t rest[19];
} kept;
#define KEPT_FIRST offsetof(struct Kept, wins)
#define KEPT_SECOND offsetof(struct Kept, forged)
#define KEPT_THIRD offsetof(struct Kept, luck)
_Static_assert(KEPT_THIRD == 3532 && sizeof(struct Kept) == KEPT_THIRD + 64, "los archivos de antes dejarian de valer");
_Static_assert(KEPT_SECOND == 3276, "los archivos de antes dejarian de valer");
_Static_assert(offsetof(struct Kept, laps) == offsetof(struct Kept, found) + ITEM_BITS / 8, "los archivos de antes dejarian de valer");
static bool begun = false; /* hay grupo en kept */
static bool changed = false;
static char file[256] = "";
static int bestSaved = -1;

static enum GsTowerState state = TOWER_NONE;
static bool ask = false; /* salir */
static bool alone = false; /* se ha abierto la torre, y no el juego */
static bool left = false; /* ya se ha salido */
static bool playing; /* hay una partida abierta */
/* La torre empieza una partida ella sola, que no se guarda nunca, y entra desde ahi */
static bool booting;
static int bootFrames;
static int bootTries;
static int patience;
static bool inside = false;
static int start; /* pisos que se dan por superados al empezar o al perder */
static int climbed; /* los superados ahora */
static bool fighting; /* el combate pedido ya ha empezado */
static int waiting; /* fotogramas que quedan para que empiece */
static enum GsHubNews news; /* lo que hay que contar al volver de un piso */
static struct GsHubGain gains[GS_HUB_GAINS];
static int gained;
static struct {
	uint16_t left[2]; /* PV y PP con los que acabo el combate: la sala los rellena */
	uint32_t experience; /* antes del combate */
	uint32_t set[ELEMENTS]; /* sus Djinn activos */
	uint16_t most; /* sus PV maximos al acabar */
	uint16_t power; /* sus PP al empezar */
	uint8_t djinn[UNIT_DJINN_SIZE]; /* si duermen en este piso */
} before[MEMBERS];
static uint8_t queue[4]; /* cuantos Djinn esperaban para volver */
static bool asleep;
static int spent; /* fotogramas de combate */
static bool moved; /* se ha elegido otro tramo: la sala se vuelve a cargar */
static enum GsTowerPick pick;
static uint32_t lesson; /* experiencia del piso */
static int travel; /* fotogramas que quedan para llegar al recibidor */
static bool settling; /* el juego aun esta volviendo de un combate */
static int check; /* para mirar si algo del grupo ha cambiado */
static uint32_t stamp; /* cambia en cada piso: reconoce un estado cargado de fuera */
static int reward;
static struct GsTowerLap lap; /* el tramo que se esta subiendo; siempre se empieza por su primer piso */
static bool lapOver; /* ya se ha superado: solo falta la recompensa */
static int chest; /* piso del cofre que hay que abrir, o 0 */
static enum GsTowerNote note = TOWER_NOTE_NONE;
static int noteFrames;

/* Lo que se cambia en la ROM para un combate */
static struct {
	bool on;
	uint8_t formation[FORMATION_SIZE];
	int count;
	uint16_t rows[ROWS_MAX];
	uint8_t enemies[ROWS_MAX][ENEMY_SIZE];
	int powers;
	uint16_t abilities[ROWS_MAX * ENEMY_ABILITIES];
	uint16_t strengths[ROWS_MAX * ENEMY_ABILITIES];
	bool elements;
	uint8_t elementRow[ELEMENT_ROW_SIZE];
	int touched; /* filas de elementos con otro poder */
	uint16_t touchedRows[ROWS_MAX];
	uint8_t touchedData[ROWS_MAX][ELEMENT_ROW_SIZE];
} swapped;

static uint16_t _u16(const uint8_t* p) {
	return p[0] | (p[1] << 8);
}

static void _put16(uint8_t* p, int value) {
	p[0] = value;
	p[1] = value >> 8;
}

static uint32_t _u32(const uint8_t* p) {
	return _u16(p) | ((uint32_t) _u16(p + 2) << 16);
}

static void _put32(uint8_t* p, uint32_t value) {
	_put16(p, value);
	_put16(p + 2, value >> 16);
}

static uint8_t* _unit(uint8_t* ram, int member) {
	return &ram[UNITS + member * UNIT_SIZE];
}

static bool _joined(const uint8_t* ram, int member) {
	return ram[JOINED_FLAGS] >> member & 1;
}

static void _setFlag(uint8_t* ram, int at, int bit, bool on) {
	ram[at] = on ? ram[at] | bit : ram[at] & ~bit;
}

static uint8_t* _ram(struct mCore* core) {
	size_t size = 0;
	return core->getMemoryBlock(core, GBA_REGION_EWRAM, &size);
}

static void _setNote(enum GsTowerNote now) {
	note = now;
	noteFrames = NOTE_FRAMES;
}

static int32_t _call(struct mCore* core, int routine, int r0, int r1, int r2) {
	return gsCall(core, calls[routine], r0, r1, r2, 0);
}

/* --- Los enemigos --- */

/* Lo que añade la torre a cada enemigo sobre lo que daria el juego a ese nivel */
static float hardness[4] = { 0.92f, 0.0025f, 1, 0.0015f };
/* Por cada piso que pasa de los doscientos: vida y fuerza */
static float endless[2] = { 0.0015f, 0.0035f };

/* Los jefes que en las pruebas ganaban a un grupo como el que llega a ellos: vida y ataque, por ciento */
static const struct {
	uint8_t floor;
	uint8_t hp;
	uint8_t attack;
} mercies[] = {
	{ 17, 80, 90 }, { 95, 72, 78 }, { 100, 76, 85 }, { 115, 90, 95 }, { 130, 68, 80 }, { 140, 72, 85 }, { 150, 58, 75 }, { 177, 55, 80 }, { 190, 54, 70 }, { 195, 90, 95 },
};

/* Cuanto pega cada jefe, en tanto por ciento: los del juego son muy desiguales. Medido uno a uno
 * para que la torre suba poco a poco (docs/RAM_MAP.md, Dificultad). */
static uint8_t forces[GS_TOWER_BOSSES] = {
	179, 100, 148, 51, 122, 72, 100, 100, 148, 72,
	72, 100, 163, 85, 72, 51, 72, 72, 61, 72,
	148, 122, 61, 100, 148, 61, 100, 111, 179, 148,
	179, 85, 148, 163, 122, 179, 122, 100, 100, 216,
};

/* Los mismos, en la torre sin fin: a nivel 90 no guardan la misma proporcion */
static uint8_t lateForces[GS_TOWER_BOSSES] = {
	231, 158, 255, 255, 255, 255, 231, 130, 255, 255,
	255, 144, 255, 151, 130, 158, 130, 144, 191, 158,
	158, 158, 255, 255, 158, 144, 158, 149, 255, 158,
	255, 158, 196, 255, 158, 231, 149, 140, 144, 231,
};

/* --- El reto de hoy --- */

#define DAILY 2000 /* hace de numero de piso */
#define DAILY_FORCE 1.1f
#define WILD_FORCE 0.9f
#define WILD_GROWS 0.0022f /* por piso */
#define ROAMING_FORCE 1.2f /* el jefe errante pega mas que en su piso, y aguanta mas */
#define ROAMING_HP 1.25f
#define WILD_HP 0.6f
#define DAILY_NEAR 40 /* sus enemigos salen de entre los ultimos pisos superados */
#define DAILY_PAY 5
#define DAY_SECONDS 86400
#ifndef GS_NOW
#define GS_NOW time(NULL) /* la consola la da ya en hora local */
#endif
static bool dare; /* lo han pedido */
static bool rise; /* luchar en el piso que toca */
static bool cure;
static int buy; /* objeto que se quiere comprar */
static int restless; /* fotogramas que lleva abierto un menu o un dialogo */
#define RESTLESS 12
static bool wounded; /* alguien necesita curarse */
static int smith; /* objeto que se ha pedido mejorar */
static bool daring; /* el combate en curso es ese, o el de un evento */
static int trial; /* cual de los dos */

/* --- Los eventos --- */

#define EVENT 2001 /* tambien hace de numero de piso */
#define EVENT_CHANCE 35 /* por ciento, en cada piso ganado que no sea de un jefe */
#define EVENT_DRY 4 /* con tantos seguidos sin nada, el siguiente es seguro */
#define EVENT_NEAR 60
#define FARMED 20 /* tan por debajo del record, los Djinn casi siempre se repiten */
#define DJINN_ALL 80
static bool fight; /* lo han pedido */
static bool spin;
static int walk; /* a quien se ha elegido para caminar, mas uno */
static bool medalled; /* un jefe vencido por primera vez en el modo dificil: guarda un Djinni */
static bool freshFloor; /* el ultimo piso ganado lo ha sido por primera vez */
static int hit = -1; /* la ultima tirada */
static bool hitAgain;
static int hitWon;
static uint16_t wounds[MEMBERS][2]; /* los PV y PP de antes: no cuesta nada intentarlo */

static int _day(void) {
	return GS_NOW / DAY_SECONDS;
}

static unsigned _dice(unsigned seed) {
	seed = (seed ^ (seed >> 16)) * 0x45D9F3Bu;
	seed = (seed ^ (seed >> 16)) * 0x45D9F3Bu;
	return seed ^ (seed >> 16);
}

static bool _dailyBoss(void) {
	return _dice(kept.day) % 5 < 2;
}

/* El piso de los doscientos del que salen sus enemigos */
static int _dailyLike(void) {
	unsigned dice = _dice(kept.day + 0x10000);
	int top = kept.height < GS_TOWER_FLOORS ? kept.height : GS_TOWER_FLOORS;
	int reach = kept.height < GS_TOWER_FLOORS ? DAILY_NEAR : GS_TOWER_FLOORS;
	int first, like;
	reach = reach > top ? top : reach;
	first = top - reach;
	if (_dailyBoss()) {
		like = (first / 5 + 1 + dice % (top / 5 - first / 5)) * 5;
		return like % 100 ? like : like - 5; /* los dos dragones no salen de su sitio */
	}
	like = first + 1 + dice % reach;
	return like % 5 ? like : like - 1;
}

/* En diez dias salen las diez, y nunca la misma dos dias seguidos */
static enum GsTowerRule _dailyRule(void) {
	return 1 + (kept.day * 7 + kept.day / 10) % (RULE_MAX - 1);
}

/* Lo dificil que es: el del reto, como el ultimo piso superado cuando salio */
static int _height(int floor) {
	return floor == DAILY ? kept.height : floor == EVENT ? kept.eventHeight : floor;
}

static bool _isBoss(int floor) {
	if (floor == DAILY) {
		return _dailyBoss();
	}
	if (floor == EVENT) {
		return kept.event != EVENT_THIEVES;
	}
	return floor % 5 == 0 || floor == GS_TOWER_LAST;
}

/* El piso de los doscientos al que se parece. Cada vuelta de la torre sin fin los baraja a su manera, y
 * siempre igual: jefes con jefes, normales con normales, y los dos dragones, cada cien, en su sitio. */
static int _like(int floor) {
	static const uint8_t steps[][2] = { { 1, 1 }, { 7, 27 }, { 11, 43 }, { 13, 61 }, { 17, 77 } };
	int lap = (floor - 1) / GS_TOWER_FLOORS;
	int like = (floor - 1) % GS_TOWER_FLOORS + 1;
	int i;
	if (floor == DAILY) {
		return _dailyLike();
	}
	if (floor == EVENT) {
		return kept.eventLike;
	}
	if (floor == GS_TOWER_LAST) {
		return GS_TOWER_FLOORS; /* el dragon espera arriba del todo */
	}
	if (!lap || like % 100 == 0) {
		return like;
	}
	if (_isBoss(like)) {
		i = like / 5 - 1;
		i -= i >= GS_TOWER_BOSSES / 2;
		i = (i * steps[lap][0] + lap * 11) % (GS_TOWER_BOSSES - 2);
		return (i + (i >= GS_TOWER_BOSSES / 2 - 1)) * 5 + 5;
	}
	i = like - like / 5 - 1;
	i = (i * steps[lap][1] + lap * 37) % (GS_TOWER_FLOORS - GS_TOWER_BOSSES);
	return i + i / 4 + 1;
}

static const struct Floor* _floor(int floor) {
	/* Los Djinn del juego, uno por elemento */
	static const struct Floor wild[ELEMENTS] = {
		{ { 1 }, { 1 }, -1, -1, 0 }, { { 15 }, { 1 }, -1, -1, 0 }, { { 30 }, { 1 }, -1, -1, 0 }, { { 44 }, { 1 }, -1, -1, 0 },
	};
	if (floor == EVENT && kept.event == EVENT_DJINNI) {
		return &wild[kept.eventDjinni / DJINN_EACH % ELEMENTS];
	}
	return &floors[_like(floor) - 1];
}

/* Dos pisos de cada tramo, y tres pasados los doscientos */
static enum GsTowerRule _rule(int floor) {
	static const uint8_t order[] = {
		RULE_GOLD, RULE_FAST, RULE_VENUS, RULE_POISON, RULE_STEEL, RULE_NO_DJINN, RULE_VENUS + 1, RULE_NO_PSYNERGY,
		RULE_GOLD, RULE_VENUS + 2, RULE_FAST, RULE_STEEL, RULE_JUPITER, RULE_NO_DJINN, RULE_POISON,
	};
	int step = floor % GS_TOWER_PART;
	int part = floor / GS_TOWER_PART;
	if (floor == DAILY) {
		return _dailyRule();
	}
	if (floor == EVENT) {
		return kept.event == EVENT_THIEVES ? RULE_GOLD : RULE_NONE;
	}
	if (!part || (step != 3 && step != 8 && (step != 6 || floor <= GS_TOWER_FLOORS))) {
		return RULE_NONE;
	}
	return order[((part - 1) * 2 + (step == 8) + (step == 6) * 7) % sizeof(order)];
}

static bool _joinedBy(int floor, int row) {
	const struct Floor* f = _floor(floor);
	int i;
	for (i = 0; i < KINDS; ++i) {
		if (f->counts[i] && f->rows[i] == row) {
			return true;
		}
	}
	return false;
}

/* El modo dificil: aguantan mas, pegan mas y ganan el doble de fragmentos quienes los vencen */
#define HARD_HP 1.35f
#define HARD_FORCE 1.2f
#define HARD_AGILITY 1.1f
#define HARD_PAY 2
#define HARD_FLOOR GS_TOWER_PART /* se abre con el primer tramo */

static bool _hard(int floor) {
	return kept.hard && floor < DAILY;
}

/* El dragon del final son varios combates seguidos: con todo el aumento no se acababa nunca. Sube la mitad. */
static float _harder(int floor, float times) {
	return !_hard(floor) ? 1 : _like(floor) == GS_TOWER_FLOORS ? (1 + times) / 2 : times;
}

static float _baseForce(int floor) {
	int boss = _like(floor) / 5 - 1;
	if (floor >= DAILY) {
		int height = _height(floor);
		bool wild = floor == EVENT && kept.event == EVENT_DJINNI;
		/* Las tablas van por el jefe: las mismas cuentas, a la altura del reto */
		float force = height <= GS_TOWER_FLOORS ? (_isBoss(floor) && !wild ? forces[boss] / 100.0f : 1) : _isBoss(floor) && !wild ? lateForces[boss] / 100.0f * (height > 2 * GS_TOWER_FLOORS ? 1 + (height - 2 * GS_TOWER_FLOORS) * endless[1] : 1) : LATE_START + (height - GS_TOWER_FLOORS) * endless[1];
		return force * (floor == DAILY ? DAILY_FORCE : wild ? WILD_FORCE + (height < GS_TOWER_FLOORS ? height : GS_TOWER_FLOORS) * WILD_GROWS : kept.event == EVENT_BOSS ? ROAMING_FORCE : 1);
	}
	if (floor <= GS_TOWER_FLOORS) {
		return _isBoss(floor) ? forces[boss] / 100.0f : 1;
	}
	if (_isBoss(floor)) {
		/* La primera vuelta ya sube en la tabla */
		int late = floor - 2 * GS_TOWER_FLOORS;
		return lateForces[boss] / 100.0f * (late > 0 ? 1 + late * endless[1] : 1);
	}
	return LATE_START + (floor - GS_TOWER_FLOORS) * endless[1];
}

static float _force(int floor) {
	return _baseForce(floor) * _harder(floor, HARD_FORCE);
}

/* Sube deprisa al principio, como un grupo que empieza, y luego casi medio nivel por piso */
static float _levelOf(int floor) {
	float level;
	floor = _height(floor);
	if (floor > GS_TOWER_FLOORS) {
		level = TOP_LEVEL + (floor - GS_TOWER_FLOORS) * 0.045f;
		return level > LEVEL_MAX ? LEVEL_MAX : level;
	}
	return START_LEVEL + (TOP_LEVEL - START_LEVEL) * powf((floor - 1) / (float) (GS_TOWER_FLOORS - 1), 0.8f);
}

static int _floorLevel(int floor) {
	int level = _levelOf(floor) + 0.5f;
	return level > LEVEL_MAX ? LEVEL_MAX : level;
}

static uint8_t* _enemy(int row) {
	return &cart[enemies + row * ENEMY_SIZE];
}

/* Lo que aguanta y pega un enemigo a ese nivel, medido contra un grupo equipado con lo que vende la torre */
static int _most(int stat, int level, bool boss, int together) {
	switch (stat) {
	case STAT_HP:
		/* Que un jefe dure, pero no una hora: los que van juntos se lo reparten */
		return boss ? 9 * powf(level, 1.65f) / together : 30 + level * 14;
	case STAT_ATTACK:
		return (level < 28 ? 12 + level * 6.4f : level * 10.4f - 100) * (boss ? 1.22f : 1);
	case STAT_DEFENSE:
		return level < 28 ? level * 3.3f : level * 4.9f - 45;
	case STAT_AGILITY:
		return level * 6;
	}
	return 9999;
}

/* Lo que cambian la regla del piso, la ayuda elegida y la torre sin fin */
static float _twist(int stat, int floor) {
	static const struct {
		float hp, attack, defense, agility;
	} rules[RULE_MAX] = {
		[RULE_NONE] = { 1, 1, 1, 1 },
		[RULE_NO_DJINN] = { 0.65f, 0.72f, 0.7f, 0.7f },
		[RULE_NO_PSYNERGY] = { 0.85f, 1, 1, 1 },
		[RULE_STEEL] = { 0.6f, 1, 4, 1 },
		[RULE_FAST] = { 0.85f, 0.9f, 1, 2 },
		[RULE_POISON] = { 0.85f, 0.9f, 1, 1 },
		[RULE_GOLD] = { 1.3f, 1.05f, 1, 1 },
		[RULE_VENUS] = { 0.9f, 1, 1.15f, 1 },
		[RULE_VENUS + 1] = { 0.9f, 1, 1.15f, 1 },
		[RULE_VENUS + 2] = { 0.9f, 1, 1.15f, 1 },
		[RULE_JUPITER] = { 0.9f, 1, 1.15f, 1 },
	};
	enum GsTowerRule rule = _rule(floor);
	int late = _height(floor) > GS_TOWER_FLOORS ? _height(floor) - GS_TOWER_FLOORS : 0;
	enum GsTowerBlessing blessing = floor >= DAILY ? BLESSING_NONE : kept.blessing;
	float value = 1;
	unsigned i;
	if (floor == EVENT && stat == STAT_HP && kept.event != EVENT_THIEVES) {
		return (kept.event == EVENT_BOSS ? ROAMING_HP : WILD_HP) * (1 + late * endless[0]);
	}
	switch (stat) {
	case STAT_HP:
		value = rules[rule].hp * (1 + late * endless[0]) * (blessing == BLESSING_STRENGTH ? 0.8f : 1) * _harder(floor, HARD_HP);
		break;
	case STAT_ATTACK:
		value = rules[rule].attack * _force(floor) * (blessing == BLESSING_SHIELD ? 0.88f : 1);
		break;
	case STAT_DEFENSE:
		value = rules[rule].defense * (1 + late * 0.001f);
		break;
	case STAT_AGILITY:
		value = rules[rule].agility * (blessing == BLESSING_WIND ? 0.5f : 1) * _harder(floor, HARD_AGILITY);
		break;
	}
	for (i = 0; i < sizeof(mercies) / sizeof(*mercies); ++i) {
		if (mercies[i].floor == _like(floor) && !(floor == EVENT && kept.event == EVENT_DJINNI)) {
			value *= (stat == STAT_HP ? mercies[i].hp : stat == STAT_ATTACK ? mercies[i].attack : 100) / 100.0f;
		}
	}
	return value;
}

/* Las curvas salen de los enemigos del propio juego: cuanto crece cada dato con el nivel. Como los hay
 * que vienen de muy abajo o de muy arriba, el resultado se queda entre lo que aguanta el grupo. */
static void _scale(uint8_t* enemy, int level, int floor, int together) {
	static const struct {
		float shift;
		float power;
		float least; /* parte del tope */
	} curves[5] = { { 28, 4.1f, 0.45f }, { 28, 3.7f, 0 }, { 6, 1.66f, 0.7f }, { 10, 2.28f, 0.4f }, { 6, 1.75f, 0.2f } };
	bool boss = _isBoss(floor);
	int from = enemy[ENEMY_OFF_LEVEL];
	int i;
	for (i = 0; i < 5; ++i) {
		uint8_t* p = &enemy[ENEMY_OFF_STATS + i * 2];
		float value = _u16(p) * powf((level + curves[i].shift) / (from + curves[i].shift), curves[i].power);
		int most = _most(i, level, boss, together);
		int climb = _height(floor) > GS_TOWER_FLOORS ? GS_TOWER_FLOORS : _height(floor);
		if (boss) {
			/* Los jefes ya llevan lo suyo en el tope */
		} else if (i == STAT_HP) {
			most *= hardness[0] + climb * hardness[1];
		} else if (i == STAT_ATTACK) {
			most *= hardness[2] + climb * hardness[3];
		}
		int least = most * (boss && i == STAT_HP ? 0.8f : curves[i].least);
		value = value > most ? most : value < least ? least : value;
		_put16(p, value * _twist(i, floor));
	}
	if (_u16(&enemy[ENEMY_OFF_STATS]) > HP_MOST) {
		_put16(&enemy[ENEMY_OFF_STATS], HP_MOST);
	}
	/* Los que se curan solos en cada turno: el juego lo cuenta de diez en diez */
	int regen = _u16(&enemy[ENEMY_OFF_STATS]) / 600;
	if (enemy[ENEMY_OFF_REGEN] > regen) {
		enemy[ENEMY_OFF_REGEN] = regen;
	}
	int calls = 0;
	enemy[ENEMY_OFF_LEVEL] = level;
	/* La torre paga en fragmentos */
	_put16(&enemy[ENEMY_OFF_COINS], 0);
	_put16(&enemy[ENEMY_OFF_SPOILS], 0);
	_put16(&enemy[ENEMY_OFF_CHANCE], 0);
	for (i = 0; i < ENEMY_ABILITIES; ++i) {
		uint8_t* p = &enemy[ENEMY_OFF_ABILITIES + i * 2];
		int id = _u16(p);
		int effect = id < ABILITY_COUNT ? cart[abilities + id * ABILITY_SIZE + 3] : 0;
		/* Los que piden refuerzos o se levantan unos a otros no acabarian nunca */
		bool endlessly = effect == EFFECT_REVIVE || ((effect == EFFECT_CALL_ANY || effect == EFFECT_CALL_SAME) && (_height(floor) > CALLS_FLOOR || calls++));
		if (id == ABILITY_FLEE || endlessly) {
			_put16(p, ABILITY_ATTACK);
		}
	}
}

/* Cuantas veces actua por turno: los que son pocos pelean como si fueran mas */
static void _hurry(uint8_t* enemy, int row, int floor, int together) {
	int actions = 1;
	int height = _height(floor);
	if (_isBoss(floor)) {
		actions = together == 1 ? (height < 10 ? 1 : height < ACTIONS_FLOOR ? 2 : 3) : together == 2 && height >= 40 ? 2 : 1;
	} else if (together == 1) {
		actions = height < 10 ? 1 : 2;
	} else if (together == 2) {
		actions = height < 60 ? 1 : 2;
	}
	if (enemy[ENEMY_OFF_ACTIONS] < actions || (height < ACTIONS_FLOOR && enemy[ENEMY_OFF_ACTIONS] > ACTIONS_MOST)) {
		enemy[ENEMY_OFF_ACTIONS] = actions;
	}
	int force = _baseForce(floor) * 100 + 0.5f; /* el modo dificil no da mas turnos */
	if (force >= FORCE_HASTE && (row < SPHERE_FIRST || row > SPHERE_LAST)) {
		/* Los normales van en grupo: con una mas les basta */
		int more = (force - FORCE_HASTE) / FORCE_STEP + 1;
		int most = _isBoss(floor) ? 3 : 1;
		enemy[ENEMY_OFF_ACTIONS] += more > most ? most : more;
	}
	/* Un jefe del reto ya actua varias veces: le basta con adelantarse */
	if (_rule(floor) == RULE_FAST && enemy[ENEMY_OFF_ACTIONS] < (floor >= DAILY && _isBoss(floor) ? 2 : 3)) {
		++enemy[ENEMY_OFF_ACTIONS];
	}
	if (swapped.elements) {
		enemy[ENEMY_OFF_ELEMENTS] = ELEMENT_ROW_OURS; /* el otro byte es una marca suya */
	}
}

/* Los ataques que solo usan los enemigos tienen un poder fijo: se ajusta como lo demas */
static void _empower(const uint8_t* enemy, int from, int level, int floor) {
	int i, j;
	for (i = 0; i < ENEMY_ABILITIES; ++i) {
		int id = _u16(&enemy[ENEMY_OFF_ABILITIES + i * 2]);
		if (!((id >= 420 && id < 520) || (id >= 640 && id < ABILITY_COUNT))) {
			continue;
		}
		uint8_t* row = &cart[abilities + id * ABILITY_SIZE];
		int kind = row[1] & 0xF;
		int strength = _u16(&row[10]);
		if (!strength || (kind != KIND_CURE && kind != 3 && kind != 5 && kind != 6 && kind != 8)) {
			continue;
		}
		for (j = 0; j < swapped.powers && swapped.abilities[j] != id; ++j) {}
		if (j < swapped.powers) {
			continue;
		}
		swapped.abilities[j] = id;
		swapped.strengths[j] = strength;
		++swapped.powers;
		float value = strength * (level + 10.0f) / (from + 10.0f) * _force(floor);
		float most = 600 * _force(floor);
		if (kind == KIND_CURE) {
			/* Que curarse unos a otros no haga el combate interminable */
			int most = _u16(&enemy[ENEMY_OFF_STATS]) / 12;
			value = strength < most ? strength : most;
		}
		_put16(&row[10], value > most ? (int) most : (int) value);
	}
}

/* Las magias comunes son las mismas que las del grupo: no se tocan, se cambia el poder de quien las lanza */
static void _charge(int row, float force) {
	uint8_t* p = &cart[elementRows + row * ELEMENT_ROW_SIZE];
	int i;
	for (i = 0; i < swapped.touched && swapped.touchedRows[i] != row; ++i) {}
	if (i < swapped.touched || i == ROWS_MAX || force == 1) {
		return;
	}
	swapped.touchedRows[i] = row;
	memcpy(swapped.touchedData[i], p, ELEMENT_ROW_SIZE);
	++swapped.touched;
	for (i = 0; i < ELEMENTS; ++i) {
		int power = _u16(&p[ELEMENT_ROW_OFF_POWER + i * 4]) + (int) ((force - 1) * 200);
		_put16(&p[ELEMENT_ROW_OFF_POWER + i * 4], power < 0 ? 0 : power > POWER_MOST ? POWER_MOST : power);
	}
}

static void _unswap(void) {
	int i;
	if (!swapped.on || !cart) {
		return;
	}
	memcpy(&cart[formations + FORMATION_OURS * FORMATION_SIZE], swapped.formation, FORMATION_SIZE);
	for (i = 0; i < swapped.count; ++i) {
		memcpy(_enemy(swapped.rows[i]), swapped.enemies[i], ENEMY_SIZE);
	}
	for (i = 0; i < swapped.powers; ++i) {
		_put16(&cart[abilities + swapped.abilities[i] * ABILITY_SIZE + 10], swapped.strengths[i]);
	}
	for (i = 0; i < swapped.touched; ++i) {
		memcpy(&cart[elementRows + swapped.touchedRows[i] * ELEMENT_ROW_SIZE], swapped.touchedData[i], ELEMENT_ROW_SIZE);
	}
	swapped.touched = 0;
	if (swapped.elements) {
		memcpy(&cart[elementRows + ELEMENT_ROW_OURS * ELEMENT_ROW_SIZE], swapped.elementRow, ELEMENT_ROW_SIZE);
	}
	swapped.on = false;
}

static void _change(int row, int floor, int together, int experience) {
	uint8_t* enemy = _enemy(row);
	int level = _floorLevel(floor);
	int from = enemy[ENEMY_OFF_LEVEL];
	int i;
	for (i = 0; i < swapped.count; ++i) {
		if (swapped.rows[i] == row) {
			return;
		}
	}
	if (i == ROWS_MAX || !from) {
		return;
	}
	swapped.rows[i] = row;
	memcpy(swapped.enemies[i], enemy, ENEMY_SIZE);
	++swapped.count;
	_scale(enemy, level, floor, together);
	_hurry(enemy, row, floor, together);
	_empower(enemy, from, level, floor);
	_charge(enemy[ENEMY_OFF_ELEMENTS], _force(floor));
	_put16(&enemy[ENEMY_OFF_EXPERIENCE], experience > 0xFFFF ? 0xFFFF : experience);
}

static void _swap(int floor) {
	const struct Floor* f = _floor(floor);
	enum GsTowerRule rule = _rule(floor);
	uint8_t* ours = &cart[formations + FORMATION_OURS * FORMATION_SIZE];
	int together = 0;
	unsigned i;
	int row;
	_unswap();
	memcpy(swapped.formation, ours, FORMATION_SIZE);
	swapped.count = 0;
	swapped.powers = 0;
	swapped.on = true;
	swapped.elements = rule >= RULE_VENUS;
	if (swapped.elements) {
		/* Con el poder del primero de ellos */
		uint8_t* row = &cart[elementRows + ELEMENT_ROW_OURS * ELEMENT_ROW_SIZE];
		memcpy(swapped.elementRow, row, ELEMENT_ROW_SIZE);
		memmove(row, &cart[elementRows + _enemy(f->rows[0])[ENEMY_OFF_ELEMENTS] * ELEMENT_ROW_SIZE], ELEMENT_ROW_SIZE);
		for (i = 0; i < ELEMENTS; ++i) {
			_put16(&row[ELEMENT_ROW_OFF_RESIST + i * 4], i == (unsigned) rule - RULE_VENUS ? RESIST_WEAK : RESIST_ALL);
		}
	}
	memset(ours, 0, FORMATION_SIZE);
	for (i = 0; i < KINDS; ++i) {
		_put16(&ours[i * 2], f->rows[i]);
		ours[FORMATION_OFF_LEAST + i] = f->counts[i];
		ours[FORMATION_OFF_MOST + i] = f->counts[i];
		together += f->counts[i];
	}
	ours[FORMATION_OFF_PLACING] = _isBoss(floor) ? PLACING_CENTER : 0;
	for (i = 0; i < KINDS; ++i) {
		if (f->counts[i]) {
			_change(f->rows[i], floor, together, lesson / together);
		}
	}
	for (i = 0; i < sizeof(followers) / sizeof(*followers); ++i) {
		for (row = followers[i].first; f->rows[0] == followers[i].row && row <= followers[i].last; ++row) {
			_change(row, floor, together, row == 361 ? lesson : 0);
		}
	}
}

/* --- El grupo --- */

static bool _playing(const uint8_t* ram) {
	int i;
	for (i = 0; i < MEMBERS; ++i) {
		if (_joined(ram, i) && ram[UNITS + i * UNIT_SIZE + UNIT_OFF_LEVEL]) {
			return true;
		}
	}
	return false;
}

/* percent de los PV y PP maximos. Entre gsCallBegin y gsCallEnd. */
static void _rest(struct mCore* core, uint8_t* ram, int percent) {
	int i, j;
	for (i = 0; i < MEMBERS; ++i) {
		uint8_t* unit = _unit(ram, i);
		for (j = 0; j < 2; ++j) {
			int most = _u16(&unit[UNIT_OFF_MAX + j * 2]);
			int now = (int16_t) _u16(&unit[UNIT_OFF_NOW + j * 2]);
			now = (now < 0 ? 0 : now) + (most * percent + 99) / 100;
			_put16(&unit[UNIT_OFF_NOW + j * 2], now > most ? most : now);
		}
		unit[UNIT_OFF_POISON] = 0;
		_call(core, CALL_GAUGES, i, 0, 0);
	}
}

static void _refresh(struct mCore* core) {
	int i;
	for (i = 0; i < MEMBERS; ++i) {
		_call(core, CALL_PSYNERGY, i, 0, 0);
		_call(core, CALL_CALCULATE, i, 0, 0);
		_call(core, CALL_GAUGES, i, 0, 0);
	}
}

/* Sin sus Djinn cada uno pelea con su clase de siempre. Entre gsCallBegin y gsCallEnd. */
static void _sleep(struct mCore* core, uint8_t* ram) {
	int i;
	for (i = 0; i < MEMBERS; ++i) {
		uint8_t* djinn = &_unit(ram, i)[UNIT_OFF_DJINN];
		memcpy(before[i].djinn, djinn, UNIT_DJINN_SIZE);
		memset(djinn, 0, UNIT_DJINN_SIZE);
	}
	memcpy(queue, &ram[SIDE + SIDE_OFF_COUNT], sizeof(queue));
	memset(&ram[SIDE + SIDE_OFF_COUNT], 0, sizeof(queue));
	asleep = true;
	_refresh(core);
	/* Los PV y PP que ya no caben */
	_rest(core, ram, 0);
}

static void _wake(struct mCore* core, uint8_t* ram) {
	int i;
	if (!asleep) {
		return;
	}
	for (i = 0; i < MEMBERS; ++i) {
		memcpy(&_unit(ram, i)[UNIT_OFF_DJINN], before[i].djinn, UNIT_DJINN_SIZE);
	}
	memcpy(&ram[SIDE + SIDE_OFF_COUNT], queue, sizeof(queue));
	asleep = false;
	_refresh(core);
}

/* Los que se dejaron en espera a proposito siguen igual; los gastados en el combate vuelven */
static void _returnDjinn(struct mCore* core, uint8_t* ram) {
	int i, e, d;
	for (i = 0; i < MEMBERS; ++i) {
		const uint8_t* unit = _unit(ram, i);
		for (e = 0; e < ELEMENTS; ++e) {
			for (d = 0; d < DJINN_EACH; ++d) {
				uint32_t bit = 1u << d;
				if ((before[i].set[e] & _u32(&unit[UNIT_OFF_DJINN + e * 4]) & bit) && !(_u32(&unit[UNIT_OFF_DJINN_SET + e * 4]) & bit)) {
					_call(core, CALL_DJINN_RECOVERED, i, e, d);
					_call(core, CALL_DJINN_SET, i, e, d);
				}
			}
		}
	}
}

/* El ultimo hueco es para lo que hay que hacer: elegir la recompensa */
static void _gain(int kind, int who, int value) {
	int prize = kind == HUB_GAIN_ITEM ? PRIZE_ITEM : kind == HUB_GAIN_DJINNI ? PRIZE_DJINNI : kind == HUB_GAIN_SUMMON || kind == HUB_GAIN_POWER ? PRIZE_SPELL : -1;
	if (prize >= 0 && news < HUB_NEWS_DAILY_WON && lap.prizes < GS_TOWER_PRIZES) {
		lap.prize[lap.prizes].kind = prize;
		lap.prize[lap.prizes++].id = prize == PRIZE_DJINNI ? (value - 300) / DJINN_EACH : value;
	}
	if (gained < GS_HUB_GAINS - (kind != HUB_GAIN_CHOICE)) {
		gains[gained++] = (struct GsHubGain) { kind, who, value };
	}
}

/* El juego da a la reserva la mitad y a los caidos nada: aqui todos aprenden lo mismo */
static void _teach(struct mCore* core, uint8_t* ram) {
	int i;
	for (i = 0; i < MEMBERS; ++i) {
		uint8_t* unit = _unit(ram, i);
		uint32_t experience = before[i].experience + lesson;
		int level = unit[UNIT_OFF_LEVEL];
		if (_u32(&unit[UNIT_OFF_EXPERIENCE]) < experience) {
			_put32(&unit[UNIT_OFF_EXPERIENCE], experience);
		}
		experience = _u32(&unit[UNIT_OFF_EXPERIENCE]);
		while (level < LEVEL_MAX && experience >= (uint32_t) _call(core, CALL_EXPERIENCE, i, level + 1, 0)) {
			++level;
		}
		if (level > unit[UNIT_OFF_LEVEL]) {
			_call(core, CALL_LEVEL_UP_TO, i, level, 0);
		}
	}
}

static void _newLap(void) {
	memset(&lap, 0, sizeof(lap));
	lapOver = false;
}

static int _forged(int item) {
	return kept.forged[item >> 1] >> (item & 1) * 4 & 0xF;
}

static int _topLevel(const uint8_t* ram) {
	int i, top = 0;
	for (i = 0; i < MEMBERS; ++i) {
		int level = ram[UNITS + i * UNIT_SIZE + UNIT_OFF_LEVEL];
		top = level > top ? level : top;
	}
	return top;
}

/* Al llegar al punto de guardado */
static void _closeLap(const uint8_t* ram) {
	int part = (lap.last - 1) / GS_TOWER_PART;
	lap.levels[1] = _topLevel(ram);
	if (part < GS_TOWER_PARTS) {
		lap.bestSeconds = kept.laps[part];
		if (!kept.laps[part] || lap.seconds < kept.laps[part]) {
			kept.laps[part] = lap.seconds > 0xFFFF ? 0xFFFF : lap.seconds;
			changed = true;
		}
	}
	lapOver = true;
}

static bool _knows(const uint8_t* unit, int ability) {
	int i;
	for (i = 0; i < PSYNERGIES; ++i) {
		int entry = _u16(&unit[UNIT_OFF_PSYNERGY + i * 4]);
		if (!(entry & PSYNERGY_LENT) && (entry & PSYNERGY_MASK) == ability) {
			return true;
		}
	}
	return false;
}

static void _keep(const uint8_t* ram);

static bool _hand(struct mCore* core, const uint8_t* ram, int item) {
	struct GsGearStats stats;
	int pass, i, slot;
	gsGearStats(item, &stats);
	/* Primero, alguien que lo pueda usar */
	for (pass = 0; pass < 2; ++pass) {
		for (i = 0; i < MEMBERS; ++i) {
			int member = ram[STATE + STATE_PARTY + i];
			if (member >= MEMBERS || (!pass && !(stats.users >> member & 1))) {
				continue;
			}
			for (slot = 0; slot < SLOTS && _u16(&ram[UNITS + member * UNIT_SIZE + UNIT_OFF_ITEMS + slot * 2]); ++slot) {}
			if (slot < SLOTS && _call(core, CALL_ADD, member, item, 0) >= 0) {
				_gain(HUB_GAIN_ITEM, member, item);
				return true;
			}
		}
	}
	return false;
}

static bool _give(struct mCore* core, uint8_t* ram, int djinni) {
	int element = djinni / DJINN_EACH;
	int index = djinni % DJINN_EACH;
	int first = keepers[element][0];
	int second = keepers[element][1];
	int firstHas = _unit(ram, first)[UNIT_OFF_DJINN_COUNT + element];
	int secondHas = _unit(ram, second)[UNIT_OFF_DJINN_COUNT + element];
	int keeper = secondHas < firstHas ? second : first;
	int i;
	if (_unit(ram, keeper)[UNIT_OFF_DJINN_COUNT + element] >= DJINN_HELD) {
		/* Se han cambiado de manos */
		for (i = 0; i < MEMBERS && _unit(ram, i)[UNIT_OFF_DJINN_COUNT + element] >= DJINN_HELD; ++i) {}
		if (i == MEMBERS) {
			return false;
		}
		keeper = i;
	}
	if (_call(core, CALL_DJINN_GIVE, keeper, element, index) < 0) {
		return false;
	}
	ram[DJINN_FLAGS + (djinni >> 3)] |= 1 << (djinni & 7);
	_call(core, CALL_DJINN_SET, keeper, element, index);
	_gain(HUB_GAIN_DJINNI, keeper, 300 + djinni);
	return true;
}

/* Todo lo que corresponde a los pisos superados y a los niveles, y aun no se tiene */
static void _collect(struct mCore* core, uint8_t* ram) {
	int floor, i;
	for (floor = 1; floor <= (int) kept.best && floor <= GS_TOWER_FLOORS; ++floor) {
		const struct Floor* f = &floors[floor - 1];
		if (f->djinni >= 0 && !(ram[DJINN_FLAGS + (f->djinni >> 3)] >> (f->djinni & 7) & 1)) {
			_give(core, ram, f->djinni);
		}
		if (f->summon >= 0 && !(kept.known >> f->summon & 1)) {
			kept.known |= 1u << f->summon;
			_put32(&ram[SIDE], kept.known);
			_gain(HUB_GAIN_SUMMON, 0, _u16(&cart[summonTable + f->summon * 8]));
		}
	}
	for (i = 0; i < GS_POWERS; ++i) {
		const struct GsPower* power = gsGearPower(i);
		int who = power->who;
		if (who >= 0 && _unit(ram, who)[UNIT_OFF_LEVEL] >= power->level && !_knows(_unit(ram, who), power->ability)) {
			if (_call(core, CALL_LEARN, who, power->ability, 0) >= 0) {
				_gain(HUB_GAIN_POWER, who, power->ability);
			}
		}
	}
}

/* --- La recompensa de los jefes --- */

/* El objeto propio de ese jefe: su puesto entre los inventados, o -1 */
static int _prize(int floor) {
	if (floor <= GS_TOWER_FLOORS) {
		return floor / 5 - 1;
	}
	int late = floor - GS_TOWER_FLOORS;
	return late % LATE_GEAR || late / LATE_GEAR > GS_PRIZES - GS_TOWER_BOSSES ? -1 : GS_TOWER_BOSSES - 1 + late / LATE_GEAR;
}

static int _pay(int floor) {
	return 10 + floor * 5;
}

static void _offer(struct GsTowerOffer* offer) {
	static const uint16_t boosts[] = { 191, 193, 194, 192, 195, 196 }; /* suben los datos para siempre */
	int floor = kept.offer;
	int prize = _prize(floor);
	memset(offer, 0, sizeof(*offer));
	if (!floor) {
		return;
	}
	offer->floor = floor;
	if (prize >= 0 && !(kept.given[prize >> 3] >> (prize & 7) & 1)) {
		offer->item = gsGearPiece(prize);
	} else if (kept.fresh) {
		offer->item = boosts[floor / 5 % 6];
	} else {
		offer->item = floor < 50 ? 182 : floor < 100 ? 189 : floor < 150 ? 183 : 190;
	}
	offer->shards = _pay(floor) * (kept.fresh ? 4 : 2);
	offer->medal = kept.fresh & 2;
	offer->blessing = 1 + (floor / 5 * 7 + floor / 50) % (BLESSING_MAX - 1);
}

static void _choose(struct mCore* core, uint8_t* ram) {
	struct GsTowerOffer offer;
	int prize = _prize(kept.offer);
	enum GsTowerPick picked = pick;
	pick = 0;
	_offer(&offer);
	if (!offer.floor) {
		return;
	}
	if (picked == PICK_ITEM) {
		gsCallBegin(core);
		bool room = _hand(core, ram, offer.item);
		gsCallEnd(core);
		if (!room) {
			_setNote(TOWER_NOTE_NO_ROOM);
			return;
		}
		if (prize >= 0 && offer.item == gsGearPiece(prize)) {
			kept.given[prize >> 3] |= 1 << (prize & 7);
		}
	} else if (picked == PICK_SHARDS) {
		uint32_t coins = _u32(&ram[COINS]) + offer.shards;
		_put32(&ram[COINS], coins > SHARDS_MAX ? SHARDS_MAX : coins);
		lap.shards += offer.shards;
	} else {
		kept.blessing = offer.blessing;
	}
	kept.offer = 0;
	changed = true;
	_keep(ram);
}

/* Como el juego al empezar una partida, pero con otro nivel y otras cosas */
static void _begin(struct mCore* core, uint8_t* ram) {
	uint8_t rows[MEMBERS * CHARACTER_SIZE];
	int i, j;
	memset(&kept, 0, sizeof(kept));
	memset(&ram[UNITS], 0, MEMBERS * UNIT_SIZE);
	memset(&ram[DJINN_FLAGS], 0, DJINN_FLAGS_SIZE);
	memset(&ram[SIDE], 0, SIDE_SIZE);
	kept.luck = _dice(GS_NOW);
	kept.known = (1u << GS_TOWER_BASICS) - 1;
	_put32(&ram[SIDE], kept.known); /* las demas invocaciones las guardan los jefes */
	ram[JOINED_FLAGS] = 0xFF;
	memcpy(rows, &cart[characters], sizeof(rows));
	for (i = 0; i < MEMBERS; ++i) {
		uint8_t* row = &cart[characters + i * CHARACTER_SIZE];
		ram[STATE + STATE_PARTY + i] = i;
		row[CHARACTER_OFF_LEVEL] = START_LEVEL;
		memset(&row[CHARACTER_OFF_ITEMS], 0, CHARACTER_ITEMS * 2);
		for (j = 0; j < 5; ++j) {
			_put16(&row[CHARACTER_OFF_ITEMS + j * 2], beginnings[i][j]);
		}
	}
	_call(core, CALL_INIT, 0, 0, 0);
	memcpy(&cart[characters], rows, sizeof(rows));
	for (i = 0; i < MEMBERS; ++i) {
		_put32(&_unit(ram, i)[UNIT_OFF_EXPERIENCE], _call(core, CALL_EXPERIENCE, i, START_LEVEL, 0));
	}
	begun = true;
}

/* Los objetos que se llevan encima ya cuentan como conseguidos */
static void _note(struct Kept* k) {
	int i, j;
	for (i = 0; i < MEMBERS; ++i) {
		for (j = 0; j < SLOTS; ++j) {
			int item = _u16(&k->units[i][UNIT_OFF_ITEMS + j * 2]) & ITEM_MASK;
			if (item) {
				k->found[item >> 3] |= 1 << (item & 7);
			}
		}
	}
}

/* De la memoria a kept, si algo ha cambiado */
static void _keep(const uint8_t* ram) {
	static struct Kept now;
	now = kept;
	memcpy(now.order, &ram[STATE + STATE_PARTY], sizeof(now.order));
	memcpy(now.djinn, &ram[DJINN_FLAGS], sizeof(now.djinn));
	memcpy(now.side, &ram[SIDE], sizeof(now.side));
	memcpy(now.units, &ram[UNITS], sizeof(now.units));
	_note(&now);
	if (memcmp(&now, &kept, sizeof(now))) {
		kept = now;
		changed = true;
	}
}

static void _unpack(uint8_t* ram) {
	ram[JOINED_FLAGS] = 0xFF;
	memcpy(&ram[STATE + STATE_PARTY], kept.order, sizeof(kept.order));
	memcpy(&ram[DJINN_FLAGS], kept.djinn, sizeof(kept.djinn));
	memcpy(&ram[SIDE], kept.side, sizeof(kept.side));
	_put32(&ram[SIDE], kept.known);
	memcpy(&ram[UNITS], kept.units, sizeof(kept.units));
}

/* --- Entrar y salir --- */

static int _shards(void) {
	return begun ? _u32(&kept.side[COINS - SIDE]) : 0;
}

/* El ultimo punto de guardado */
static int _lastPart(void) {
	return kept.best / GS_TOWER_PART;
}

int gsTowerStock(uint16_t items[GS_TOWER_SHELF]) {
	int part = climbed / GS_TOWER_PART;
	int count = gsGearStock(part < GS_STOCK_PARTS ? part : GS_STOCK_PARTS - 1, items);
	if (climbed % GS_TOWER_PART == STOP_MERCHANT && climbed > GS_TOWER_FLOORS) {
		/* Ya no hay equipo mejor: trae lo que sube los datos para siempre */
		int item;
		for (item = GS_BOOST_FIRST; item <= GS_BOOST_LAST; ++item) {
			items[count++] = item;
		}
	} else if (climbed % GS_TOWER_PART == STOP_MERCHANT) {
		/* El mercader trae equipo de dos tramos mas arriba */
		uint16_t rare[GS_TOWER_STOCK];
		struct GsGearStats stats;
		int total = gsGearStock(part + 2 < GS_STOCK_PARTS ? part + 2 : GS_STOCK_PARTS - 1, rare);
		int left = RARE_ITEMS;
		int i;
		for (i = 0; i < total && left; ++i) {
			int item = rare[(i * 5 + part) % total];
			gsGearStats(item, &stats);
			int j;
			for (j = 0; j < count && items[j] != item; ++j) {}
			if (stats.kind && stats.kind != 6 && j == count) {
				items[count++] = item;
				--left;
			}
		}
	}
	return count;
}

static void _stock(void) {
	uint16_t items[GS_TOWER_SHELF];
	int count = gsTowerStock(items);
	gsGearBoosts(climbed > GS_TOWER_FLOORS);
	gsHubStock(items, count);
}

static void _mark(uint8_t* ram) {
	/* Si el juego deja de tenerla es que se ha cargado otra cosa */
	memcpy(&ram[MARK], "WTWR", 4);
	_put32(&ram[MARK + 4], ++stamp);
}

static bool _marked(const uint8_t* ram) {
	return !memcmp(&ram[MARK], "WTWR", 4);
}

static void _forget(void) {
	_unswap();
	inside = false;
	booting = false;
	fighting = false;
	waiting = 0;
	asleep = false;
	moved = false;
	pick = 0;
	dare = false;
	rise = false;
	cure = false;
	buy = 0;
	smith = 0;
	daring = false;
	fight = false;
	spin = false;
	walk = 0;
	news = HUB_NEWS_NOTHING;
	travel = 0;
	settling = false;
	gsHubOpen(false);
	gsGearOpen(false);
	ask = false;
	state = cart ? TOWER_OUT : TOWER_NONE;
}

static void _goHome(struct mCore* core) {
	uint8_t* ram = _ram(core);
	/* A mitad de un piso, o al volver de el, vale lo que habia antes de subir */
	if (_marked(ram) && state == TOWER_LOBBY && !settling) {
		_keep(ram);
	}
	_forget();
	core->reset(core);
}

static int _walker(void) {
	return kept.walker && kept.walker <= MEMBERS ? kept.walker - 1 : WALKER;
}

static void _travel(struct mCore* core, uint8_t* ram, int entrance) {
	uint32_t field = core->rawRead32(core, FIELD_POINTER, -1);
	ram[STATE + STATE_SLEEP] = 0;
	_put16(&ram[BOARD], climbed + 1);
	_put32(&ram[LEADER], _walker());
	_put16(&ram[STATE], GS_HUB_SCENE);
	_put16(&ram[STATE + STATE_ENTRANCE], entrance);
	core->rawWrite16(core, field + FIELD_OFF_EXIT, -1, EXIT_AS_SET);
	travel = TRAVEL_PATIENCE;
}

static bool _enter(struct mCore* core, uint8_t* ram) {
	int i, e;
	if (!_playing(ram) || core->rawRead32(core, FIELD_POINTER, -1) >> 24 != 2) {
		return false;
	}
	inside = true;
	stamp = core->frameCounter(core) * 2654435761u;
	reward = 0;
	gained = 0;
	gsGearOpen(true);
	gsCallBegin(core);
	if (begun) {
		_unpack(ram);
	} else {
		_begin(core, ram);
	}
	for (i = 1; i < ITEM_BITS; ++i) {
		gsGearForge(i, _forged(i));
	}
	start = _lastPart() * GS_TOWER_PART;
	climbed = start;
	for (i = 0; i < MEMBERS; ++i) {
		for (e = 0; e < ELEMENTS; ++e) {
			before[i].set[e] = 0;
		}
	}
	_collect(core, ram);
	_refresh(core);
	_rest(core, ram, 100);
	_call(core, CALL_CLEAR_SHORTCUTS, 0, 0, 0);
	gsCallEnd(core);
	gained = 0;
	_newLap();
	_setFlag(ram, FLAG_BIT(FLAG_HARD), false);
	_mark(ram);
	gsHubOpen(true);
	_stock();
	gsHubWant(ram);
	_travel(core, ram, GS_HUB_DOOR);
	state = TOWER_LOBBY;
	check = 0;
	return true;
}

/* daily: DAILY, EVENT o 0 */
static bool _climb(struct mCore* core, uint8_t* ram, int daily) {
	int floor = daily ? daily : climbed + 1;
	bool boss = _isBoss(floor);
	uint32_t field = core->rawRead32(core, FIELD_POINTER, -1);
	int i, e;
	if (field >> 24 != 2) {
		return false;
	}
	/* Los botones que se hayan quedado pulsados al hablar ya no cuentan */
	for (i = FIELD_BUTTONS_FIRST; i <= FIELD_BUTTONS_LAST; ++i) {
		core->rawWrite16(core, field + FIELD_OFF_REQUESTS + i * 2, -1, 0);
	}
	/* Si el juego ya tiene algo que atender, que lo haga antes */
	for (i = 0; i < FIELD_REQUESTS; ++i) {
		if (core->rawRead16(core, field + FIELD_OFF_REQUESTS + i * 2, -1)) {
			return false;
		}
	}
	_keep(ram);
	daring = daily;
	trial = daily;
	if (!daily && kept.event) {
		/* Se va al subir otro piso */
		kept.event = EVENT_NONE;
		changed = true;
	}
	if (daily) {
		gsCallBegin(core);
		for (i = 0; i < MEMBERS; ++i) {
			memcpy(wounds[i], &_unit(ram, i)[UNIT_OFF_NOW], sizeof(wounds[i]));
		}
		_rest(core, ram, 100);
		gsCallEnd(core);
	} else if (lapOver || !lap.first) {
		_newLap();
		lap.first = floor;
		lap.levels[0] = _topLevel(ram);
	}
	for (i = 0; i < MEMBERS; ++i) {
		const uint8_t* unit = _unit(ram, i);
		before[i].experience = _u32(&unit[UNIT_OFF_EXPERIENCE]);
		before[i].power = _u16(&unit[UNIT_OFF_NOW + 2]);
		for (e = 0; e < ELEMENTS; ++e) {
			before[i].set[e] = _u32(&unit[UNIT_OFF_DJINN_SET + e * 4]);
		}
	}
	/* Lo que separa el nivel de este piso del siguiente */
	uint32_t steps[2];
	enum GsTowerRule rule = _rule(floor);
	gsCallBegin(core);
	for (i = 0; i < 2; ++i) {
		float level = _levelOf(_height(floor) + i);
		uint32_t low = _call(core, CALL_EXPERIENCE, 0, (int) level, 0);
		uint32_t high = level < LEVEL_MAX ? _call(core, CALL_EXPERIENCE, 0, (int) level + 1, 0) : (int) low;
		steps[i] = low + (high - low) * (level - (int) level);
	}
	if (rule == RULE_NO_DJINN) {
		_sleep(core, ram);
	}
	gsCallEnd(core);
	lesson = steps[1] - steps[0];
	if (!daily && kept.blessing == BLESSING_WISDOM) {
		lesson += lesson / 2;
	}
	for (i = 0; rule == RULE_POISON && i < MEMBERS; ++i) {
		_unit(ram, i)[UNIT_OFF_POISON] = 1;
	}
	_swap(floor);
	uint8_t* now = &ram[STATE];
	_put16(&now[STATE_BACKGROUND], boss ? BACKGROUND_BOSS : backgrounds[(floor / 5 + floor % 5 % 2 * 3) % sizeof(backgrounds)]);
	_put16(&now[STATE_MUSIC], !boss ? MUSIC_BATTLE : daily || floor % 50 ? MUSIC_BOSS : MUSIC_TOP);
	now[STATE_BATTLE_TYPE] = NO_ESCAPE;
	_put16(&ram[BOARD], climbed + 1);
	core->rawWrite16(core, field + FIELD_OFF_ENCOUNTER, -1, FORMATION_OURS);
	_mark(ram);
	fighting = false;
	spent = 0;
	waiting = START_PATIENCE;
	state = TOWER_BATTLE;
	return true;
}

static bool _hurt(const uint8_t* ram) {
	int i;
	for (i = 0; i < MEMBERS; ++i) {
		const uint8_t* unit = &ram[UNITS + i * UNIT_SIZE];
		if (memcmp(&unit[UNIT_OFF_NOW], &unit[UNIT_OFF_MAX], 4) || unit[UNIT_OFF_POISON]) {
			return true;
		}
	}
	return false;
}

static int _heal(void) {
	return HEAL_BASE + (climbed + 1) * HEAL_FLOOR;
}

/* Lo que queda apuntado de cada victoria */
static void _record(const uint8_t* ram, int floor) {
	const struct Floor* f = _floor(floor);
	int boss = _like(floor) / 5 - 1;
	int seconds = spent / SECOND + 1;
	int i;
	++kept.wins;
	for (i = 0; i < KINDS; ++i) {
		if (f->counts[i]) {
			kept.beaten[f->rows[i] >> 3] |= 1 << (f->rows[i] & 7);
		}
	}
	if (_rule(floor) && floor > (int) kept.best) {
		++kept.specials;
	}
	if (_isBoss(floor)) {
		if ((!kept.times[boss] || seconds < kept.times[boss])) {
			kept.times[boss] = seconds > 0xFFFF ? 0xFFFF : seconds;
		}
		if (seconds <= FAST_BOSS) {
			kept.deeds |= DEED_FAST;
		}
		for (i = 0; i < MEMBERS && (int16_t) _u16(&ram[UNITS + i * UNIT_SIZE + UNIT_OFF_NOW]) > 0; ++i) {}
		if (i == MEMBERS) {
			kept.deeds |= DEED_WHOLE;
		}
	}
	changed = true;
}

static int _dailyStreak(void) {
	/* Con el de hoy por hacer, la de ayer sigue en pie */
	return kept.dayWon == kept.day || kept.dayWon + 1 == kept.day ? kept.streak : 0;
}

static int _dailyShards(void) {
	int days = _dailyStreak() + (kept.dayWon != kept.day);
	int pay = _pay(kept.height) * DAILY_PAY * (_isBoss(DAILY) ? 12 : 10) / 10;
	return pay * (10 + (days > GS_TOWER_WEEK ? GS_TOWER_WEEK : days) - 1) / 10 * (_rule(DAILY) == RULE_GOLD ? 3 : 2) / 2;
}

/* El del septimo dia: lo que sube un dato para siempre. No cambia en toda la semana de racha. */
static int _dailyItem(void) {
	int days = _dailyStreak() + (kept.dayWon != kept.day);
	return GS_BOOST_FIRST + (kept.day - days + 1 + (days - 1) / GS_TOWER_WEEK) % (GS_BOOST_LAST - GS_BOOST_FIRST + 1);
}

/* Sin contar lo que se da por uno repetido */
static int _eventShards(void) {
	return _pay(kept.eventHeight) * (kept.event == EVENT_DJINNI ? 2 : kept.event == EVENT_BOSS ? 6 : 8);
}

/* Lo que llevan los ladrones */
static int _eventItem(void) {
	static const uint16_t loot[] = { 182, 191, 189, 194, 183, 193, 190, 195, 186, 192, 196 };
	return loot[_dice(kept.luck + kept.events) % (sizeof(loot) / sizeof(*loot))];
}

static void _finishDaily(const uint8_t* ram) {
	const struct Floor* f = _floor(trial);
	int i;
	changed = true;
	if ((int16_t) _u16(&ram[STATE + STATE_RESULT]) == RESULT_LOST) {
		lesson = 0;
		news = HUB_NEWS_DAILY_LOST;
		++kept.losses;
		return;
	}
	news = HUB_NEWS_DAILY_WON;
	if (trial == EVENT) {
		reward = _eventShards();
		++kept.eventsWon;
	} else {
		reward = _dailyShards();
		kept.streak = _dailyStreak() + 1;
		kept.dayWon = kept.day;
		if (kept.streak > kept.streakBest) {
			kept.streakBest = kept.streak;
		}
		++kept.dailies;
	}
	++kept.wins;
	for (i = 0; i < KINDS; ++i) {
		if (f->counts[i]) {
			kept.beaten[f->rows[i] >> 3] |= 1 << (f->rows[i] & 7);
		}
	}
}

static void _finish(uint8_t* ram) {
	int floor = climbed + 1;
	bool fresh = floor > (int) kept.best;
	int i, j;
	_unswap();
	fighting = false;
	settling = true;
	travel = TRAVEL_PATIENCE;
	state = TOWER_LOBBY;
	gained = 0;
	chest = 0;
	if (daring) {
		_finishDaily(ram);
		return;
	}
	if ((int16_t) _u16(&ram[STATE + STATE_RESULT]) == RESULT_LOST) {
		/* Lo ganado se queda, pero hay que volver al punto de guardado */
		climbed = start;
		lesson = 0;
		news = HUB_NEWS_LOST;
		kept.blessing = BLESSING_NONE;
		_newLap();
		++kept.losses;
		changed = true;
		_put16(&ram[BOARD], climbed + 1);
		return;
	}
	for (i = 0; i < MEMBERS; ++i) {
		const uint8_t* unit = _unit(ram, i);
		for (j = 0; j < 2; ++j) {
			before[i].left[j] = _u16(&unit[UNIT_OFF_NOW + j * 2]);
		}
		before[i].most = _u16(&unit[UNIT_OFF_MAX]);
		if (_rule(floor) == RULE_NO_PSYNERGY || (asleep && before[i].left[1] > before[i].power)) {
			before[i].left[1] = before[i].power;
		}
	}
	_record(ram, floor);
	lap.last = floor;
	lap.seconds += spent / SECOND + 1;
	lap.experience += lesson;
	for (i = 0; i < KINDS; ++i) {
		lap.foes += _floor(floor)->counts[i];
	}
	if (_isBoss(floor)) {
		lap.boss = _floor(floor)->rows[0];
	}
	reward = _pay(floor);
	if (_isBoss(floor)) {
		reward *= 3;
	} else if (_rule(floor)) {
		reward *= _rule(floor) == RULE_GOLD ? 4 : 2;
	}
	if (kept.blessing == BLESSING_FORTUNE) {
		reward += reward / 2;
	}
	if (_hard(floor)) {
		reward *= HARD_PAY;
	}
	freshFloor = fresh;
	medalled = false;
	if (fresh) {
		kept.best = floor;
	} else {
		reward /= 2;
	}
	climbed = floor;
	news = HUB_NEWS_WON;
	if (climbed == GS_TOWER_FLOORS && fresh) {
		news = HUB_NEWS_TOP;
	} else if (climbed >= GS_TOWER_LAST) {
		climbed = GS_TOWER_LAST / GS_TOWER_PART * GS_TOWER_PART;
		news = HUB_NEWS_AGAIN;
	}
	if (climbed % GS_TOWER_PART == 0) {
		start = climbed;
		kept.blessing = BLESSING_NONE;
	}
	if (_isBoss(floor)) {
		int boss = _like(floor) / 5 - 1;
		bool medal = _hard(floor) && !(kept.medals[boss >> 3] >> (boss & 7) & 1);
		if (medal) {
			kept.medals[boss >> 3] |= 1 << (boss & 7);
			medalled = true;
		}
		kept.offer = floor;
		kept.fresh = fresh | medal << 1;
	} else if (fresh && floor % GS_TOWER_PART == STOP_CHEST) {
		chest = floor;
	}
	/* El tablero se pinta al cargar la sala */
	_put16(&ram[BOARD], climbed + 1);
}

/* Lo que habia tras la reja, ademas de los enemigos */
static void _unlock(struct mCore* core, uint8_t* ram) {
	static const uint16_t treasures[] = { 194, 181, 191, 186, 193, 189, 195, 182, 192, 190, 196, 183 };
	uint32_t shards = _pay(chest) * 2;
	uint32_t coins = _u32(&ram[COINS]) + shards;
	_put32(&ram[COINS], coins > SHARDS_MAX ? SHARDS_MAX : coins);
	lap.shards += shards;
	_gain(HUB_GAIN_CHEST, 0, shards);
	if (!_hand(core, ram, treasures[chest / GS_TOWER_PART % (sizeof(treasures) / sizeof(*treasures))])) {
		_setNote(TOWER_NOTE_NO_ROOM);
	}
	chest = 0;
}

/* --- Djinn sueltos, eventos y ruleta --- */

static bool _hasDjinni(const uint8_t* flags, int djinni) {
	return flags[djinni >> 3] >> (djinni & 7) & 1;
}

static void _shower(uint8_t* ram, int shards) {
	uint32_t coins = _u32(&ram[COINS]) + shards;
	_put32(&ram[COINS], coins > SHARDS_MAX ? SHARDS_MAX : coins);
}

/* Lo que se da por uno repetido */
static int _repeated(enum GsTowerSlot kind, int height) {
	return _pay(height) * (kind == SLOT_SUMMON ? 15 : kind == SLOT_DJINNI ? 8 : 4);
}

/* Uno al azar de los ochenta. missing: por ciento de que sea de los que faltan. Los que guarda un jefe
 * tambien pueden salir antes: luego ese jefe da fragmentos. */
static int _pickDjinni(unsigned dice, int missing) {
	int lack[DJINN_ALL];
	int i, count = 0;
	for (i = 0; i < DJINN_ALL; ++i) {
		if (!_hasDjinni(kept.djinn, i)) {
			lack[count++] = i;
		}
	}
	if (count && (int) (dice % 100) < missing) {
		return lack[dice / 100 % count];
	}
	return dice / 100 % DJINN_ALL;
}

/* Un Djinni, o fragmentos si ya se tiene. Entre gsCallBegin y gsCallEnd. Devuelve los fragmentos. */
static int _wild(struct mCore* core, uint8_t* ram, int djinni, int height) {
	if (!_hasDjinni(&ram[DJINN_FLAGS], djinni) && _give(core, ram, djinni)) {
		return 0;
	}
	int shards = _repeated(SLOT_DJINNI, height);
	_shower(ram, shards);
	return shards;
}

static void _prizeEvent(struct mCore* core, uint8_t* ram) {
	if (kept.event == EVENT_THIEVES) {
		if (!_hand(core, ram, _eventItem())) {
			_shower(ram, reward / 2);
			reward += reward / 2;
		}
	} else {
		reward += _wild(core, ram, kept.eventDjinni, kept.eventHeight);
	}
	kept.event = EVENT_NONE;
}

/* Tras ganar un piso, a veces aparece algo */
static void _happen(void) {
	unsigned dice = _dice(kept.luck + kept.wins * 977 + kept.losses * 31);
	unsigned which = _dice(dice + 1);
	unsigned like = _dice(dice + 2);
	int top = climbed < GS_TOWER_FLOORS ? climbed : GS_TOWER_FLOORS;
	int first = top > EVENT_NEAR ? top - EVENT_NEAR : 0;
	kept.event = EVENT_NONE;
	if (dice % 100 >= EVENT_CHANCE && kept.dry < EVENT_DRY) {
		++kept.dry;
		return;
	}
	kept.dry = 0;
	++kept.events;
	kept.eventHeight = climbed;
	kept.event = which % 100 < 65 || top < 10 ? EVENT_DJINNI : which % 100 < 85 ? EVENT_BOSS : EVENT_THIEVES;
	kept.eventLike = top;
	if (kept.event == EVENT_BOSS) {
		kept.eventLike = (first / 5 + 1 + like % (top / 5 - first / 5)) * 5;
		if (kept.eventLike % 100 == 0) {
			kept.eventLike -= 5; /* los dos dragones no salen de su sitio */
		}
	} else if (kept.event == EVENT_THIEVES) {
		kept.eventLike = first + 1 + like % (top - first);
		kept.eventLike -= kept.eventLike % 5 == 0;
	}
	kept.eventDjinni = _pickDjinni(_dice(dice + 3), climbed + FARMED < (int) kept.best ? 10 : kept.event == EVENT_BOSS ? 100 : 75);
	changed = true;
}

static int _week(void) {
	return (_day() + 3) / 7; /* cambia los lunes */
}

/* Por ciento, y en el orden en que estan puestos */
static const struct {
	uint8_t kind;
	uint8_t chance;
	uint8_t pay;
} slots[GS_TOWER_WHEEL] = {
	{ SLOT_SHARDS, 27, 3 }, { SLOT_ITEM, 12, 4 }, { SLOT_DJINNI, 9, 8 }, { SLOT_ITEM, 12, 4 },
	{ SLOT_SHARDS, 14, 9 }, { SLOT_ITEM, 10, 5 }, { SLOT_SUMMON, 4, 15 }, { SLOT_ITEM, 12, 0 },
};
enum { WHEEL_WEAPON = 1, WHEEL_ARMOR = 3, WHEEL_RING = 5, WHEEL_BOOST = 7 };

/* Una pieza de esa clase, de lo que se vendera mas arriba; mejor si aun no se ha tenido */
static int _wheelGear(int slot, int height, unsigned dice) {
	uint16_t items[GS_TOWER_STOCK], good[64], fresh[64];
	int part = height / GS_TOWER_PART + 2;
	int goods = 0, news = 0;
	int back, i;
	part = part < GS_STOCK_PARTS ? part : GS_STOCK_PARTS - 1;
	/* De anillos, botas y camisas hay pocos: se miran mas tramos */
	for (back = 0; back < (slot == WHEEL_RING ? 8 : 2) && part - back >= 0; ++back) {
		int count = gsGearStock(part - back, items);
		for (i = 0; i < count; ++i) {
			struct GsGearStats stats;
			gsGearStats(items[i], &stats);
			bool fits = slot == WHEEL_WEAPON ? stats.kind == 1 : slot == WHEEL_ARMOR ? stats.kind >= 2 && stats.kind <= 4 : stats.kind == 5 || stats.kind == 8 || stats.kind == 9;
			if (!fits || goods == 64) {
				continue;
			}
			good[goods++] = items[i];
			if (!(kept.found[items[i] >> 3] >> (items[i] & 7) & 1)) {
				fresh[news++] = items[i];
			}
		}
	}
	return news ? fresh[dice % news] : goods ? good[dice % goods] : GS_BOOST_FIRST;
}

/* Los premios de la semana, que ya no cambian hasta la siguiente */
static void _newWheel(void) {
	unsigned dice = _dice(kept.luck + _week() * 7919);
	int lack[GS_TOWER_SUMMONS];
	int i, count = 0;
	kept.week = _week();
	kept.weekHeight = kept.best ? kept.best : 1;
	for (i = 0; i < GS_TOWER_WHEEL; ++i) {
		dice = _dice(dice + i + 1);
		if (slots[i].kind == SLOT_DJINNI) {
			kept.wheel[i] = _pickDjinni(dice, 85);
		} else if (slots[i].kind == SLOT_SUMMON) {
			int id;
			for (id = GS_TOWER_BASICS; id < GS_TOWER_SUMMONS; ++id) {
				if (!(kept.known >> id & 1)) {
					lack[count++] = id;
				}
			}
			kept.wheel[i] = count ? lack[dice % count] : GS_TOWER_BASICS + (int) (dice % (GS_TOWER_SUMMONS - GS_TOWER_BASICS));
		} else if (slots[i].kind == SLOT_ITEM) {
			kept.wheel[i] = i == WHEEL_BOOST ? GS_BOOST_FIRST + (int) (dice % (GS_BOOST_LAST - GS_BOOST_FIRST + 1)) : _wheelGear(i, kept.weekHeight, dice);
		}
	}
	changed = true;
}

static bool _hasSlot(int slot) {
	int id = kept.wheel[slot];
	switch (slots[slot].kind) {
	case SLOT_DJINNI:
		return _hasDjinni(kept.djinn, id);
	case SLOT_SUMMON:
		return kept.known >> id & 1;
	case SLOT_ITEM:
		return slot != WHEEL_BOOST && kept.found[id >> 3] >> (id & 7) & 1;
	}
	return false;
}

static void _spinWheel(struct mCore* core, uint8_t* ram) {
	/* La de cada dia esta echada de antemano: no sirve de nada cerrar y volver a probar */
	int dice = _dice(kept.luck ^ (_day() * 2654435761u)) % 100;
	int had = lap.prizes;
	int told = gained;
	int at = 0;
	bool again;
	spin = false;
	if (kept.spun == _day() || kept.week != _week()) {
		return;
	}
	while (at < GS_TOWER_WHEEL - 1 && dice >= slots[at].chance) {
		dice -= slots[at++].chance;
	}
	again = _hasSlot(at);
	int id = kept.wheel[at];
	int shards = again || slots[at].kind == SLOT_SHARDS ? _pay(kept.weekHeight) * slots[at].pay : 0;
	gsCallBegin(core);
	if (!shards && slots[at].kind == SLOT_ITEM && !_hand(core, ram, id)) {
		gsCallEnd(core);
		_setNote(TOWER_NOTE_FULL); /* la tirada no se gasta */
		return;
	}
	if (!shards && slots[at].kind == SLOT_DJINNI && !_give(core, ram, id)) {
		shards = _pay(kept.weekHeight) * slots[at].pay;
		again = true;
	}
	if (!shards && slots[at].kind == SLOT_SUMMON) {
		kept.known |= 1u << id;
		_put32(&ram[SIDE], kept.known);
	}
	_refresh(core);
	_rest(core, ram, 0);
	gsCallEnd(core);
	lap.prizes = had;
	gained = told;
	_shower(ram, shards);
	hit = at;
	hitAgain = again;
	hitWon = shards;
	kept.spun = _day();
	++kept.spins;
	changed = true;
	_keep(ram);
}

static void _healBack(uint8_t* ram) {
	int i;
	for (i = 0; i < MEMBERS; ++i) {
		memcpy(&_unit(ram, i)[UNIT_OFF_NOW], wounds[i], sizeof(wounds[i]));
	}
}

static void _welcomeDaily(struct mCore* core, uint8_t* ram) {
	gsCallBegin(core);
	_wake(core, ram);
	_returnDjinn(core, ram);
	if (news == HUB_NEWS_DAILY_WON) {
		uint32_t coins = _u32(&ram[COINS]) + reward;
		_put32(&ram[COINS], coins > SHARDS_MAX ? SHARDS_MAX : coins);
		_teach(core, ram);
		if (trial == EVENT) {
			_prizeEvent(core, ram);
		} else if (kept.streak > 1) {
			_gain(HUB_GAIN_STREAK, 0, kept.streak);
		}
		if (trial == DAILY && kept.streak % GS_TOWER_WEEK == 0 && !_hand(core, ram, _dailyItem())) {
			/* Sin hueco para el objeto: que al menos se note en los fragmentos */
			coins = _u32(&ram[COINS]) + reward;
			_put32(&ram[COINS], coins > SHARDS_MAX ? SHARDS_MAX : coins);
			reward *= 2;
		}
		_collect(core, ram);
	}
	_refresh(core);
	_rest(core, ram, 100);
	_healBack(ram);
	_rest(core, ram, 0);
	gsCallEnd(core);
	daring = false;
}

/* De vuelta en el recibidor. La sala cura del todo al llegar; en la torre las heridas se quedan. */
static void _welcome(struct mCore* core, uint8_t* ram) {
	int step = climbed % GS_TOWER_PART;
	int i;
	travel = 0;
	if (daring) {
		_welcomeDaily(core, ram);
		gsHubTell(ram, news, gains, gained);
		core->rawWrite16(core, core->rawRead32(core, FIELD_POINTER, -1) + FIELD_OFF_CUE, -1, HUB_CUE);
		_keep(ram);
	} else if (news) {
		bool won = news != HUB_NEWS_LOST;
		gsCallBegin(core);
		_wake(core, ram);
		_returnDjinn(core, ram);
		if (won) {
			if (freshFloor && climbed <= GS_TOWER_FLOORS) {
				/* Lo que guardaba y ya se habia conseguido antes, en fragmentos */
				const struct Floor* f = &floors[climbed - 1];
				reward += f->djinni >= 0 && _hasDjinni(&ram[DJINN_FLAGS], f->djinni) ? _repeated(SLOT_DJINNI, climbed) : 0;
				reward += f->summon >= 0 && kept.known >> f->summon & 1 ? _repeated(SLOT_SUMMON, climbed) : 0;
			}
			freshFloor = false;
			_shower(ram, reward);
			lap.shards += reward;
			_teach(core, ram);
			if (step == 0) {
				_gain(HUB_GAIN_PLACE, 0, climbed + 1);
			}
			if (news == HUB_NEWS_TOP) {
				_gain(HUB_GAIN_ENDLESS, 0, 0);
			}
			if (chest) {
				_unlock(core, ram);
			}
			_collect(core, ram);
			if (medalled) {
				memcpy(kept.djinn, &ram[DJINN_FLAGS], sizeof(kept.djinn));
				reward += _wild(core, ram, _pickDjinni(_dice(kept.luck + kept.wins), 100), climbed);
			}
			medalled = false;
			if (!_isBoss(climbed)) {
				memcpy(kept.djinn, &ram[DJINN_FLAGS], sizeof(kept.djinn));
				_happen();
			}
			if (step == 0) {
				_closeLap(ram);
			}
			if (step == STOP_FOUNTAIN) {
				_gain(HUB_GAIN_FOUNTAIN, 0, 0);
			} else if (step == STOP_MERCHANT) {
				_gain(HUB_GAIN_MERCHANT, 0, 0);
			}
			if (kept.offer) {
				_gain(HUB_GAIN_CHOICE, 0, 0);
			}
		}
		_refresh(core);
		if (won && step && step != STOP_FOUNTAIN) {
			for (i = 0; i < MEMBERS; ++i) {
				uint8_t* unit = _unit(ram, i);
				int most = _u16(&unit[UNIT_OFF_MAX]);
				int left = (int16_t) before[i].left[0];
				/* Si peleaba sin Djinn sus PV eran menos: queda la misma parte */
				if (before[i].most && before[i].most < most) {
					left = left * most / before[i].most;
				}
				_put16(&unit[UNIT_OFF_NOW], left);
				_put16(&unit[UNIT_OFF_NOW + 2], before[i].left[1]);
			}
			_rest(core, ram, _isBoss(climbed) ? REST_BOSS : kept.blessing == BLESSING_REST ? REST_BLESSED : REST_FLOOR);
		} else {
			_rest(core, ram, 100);
		}
		gsCallEnd(core);
		_stock();
		gsHubTell(ram, news, gains, gained);
		core->rawWrite16(core, core->rawRead32(core, FIELD_POINTER, -1) + FIELD_OFF_CUE, -1, HUB_CUE);
		_keep(ram);
	}
	news = HUB_NEWS_NOTHING;
}

/* --- El archivo --- */

static uint32_t _sum(const struct Kept* k, size_t size) {
	const uint8_t* p = (const uint8_t*) &k->best;
	const uint8_t* end = (const uint8_t*) k + size;
	uint32_t sum = 0x57455941;
	for (; p < end; ++p) {
		sum = (sum << 5 | sum >> 27) ^ *p;
	}
	return sum;
}

/* De la primera version solo se sabe hasta donde se llego: lo demas se deduce */
static void _upgrade(void) {
	int floor, i;
	for (floor = 1; floor <= (int) kept.best && floor <= GS_TOWER_FLOORS; ++floor) {
		for (i = 0; i < KINDS; ++i) {
			if (floors[floor - 1].counts[i]) {
				int row = floors[floor - 1].rows[i];
				kept.beaten[row >> 3] |= 1 << (row & 7);
			}
		}
		kept.specials += _rule(floor) != RULE_NONE;
	}
	kept.wins = kept.best;
	_note(&kept);
}

/* Antes se sabian dieciseis invocaciones desde el principio: ahora, las que toquen por piso */
static void _relearn(void) {
	uint32_t known = (1u << GS_TOWER_BASICS) - 1;
	int floor;
	for (floor = 1; floor <= (int) kept.best && floor <= GS_TOWER_FLOORS; ++floor) {
		if (floors[floor - 1].summon >= 0) {
			known |= 1u << floors[floor - 1].summon;
		}
	}
	kept.known = known;
	kept.luck = _dice(GS_NOW);
	changed = true;
}

static size_t older; /* lo que mide el archivo leido, si es de una version anterior; 0: no hay que guardar copia */

static bool _readFile(const char* name) {
	static struct Kept now;
	FILE* f = fopen(name, "rb");
	if (!f) {
		return false;
	}
	memset(&now, 0, sizeof(now));
	size_t size = fread(&now, 1, sizeof(now), f);
	fclose(f);
	if ((size != sizeof(now) && size != KEPT_THIRD && size != KEPT_SECOND && size != KEPT_FIRST) || memcmp(now.magic, "WYTW", 4) || now.size != size || now.sum != _sum(&now, size)) {
		return false;
	}
	if (now.best > GS_TOWER_LAST || now.offer > now.best || now.blessing >= BLESSING_MAX) {
		return false;
	}
	kept = now;
	older = size == sizeof(now) ? 0 : size;
	if (size == KEPT_FIRST) {
		_upgrade();
	}
	if (older) {
		_relearn();
	}
	if (kept.event >= EVENT_MAX || kept.eventDjinni >= DJINN_ALL || !kept.eventLike || kept.eventLike > GS_TOWER_FLOORS) {
		kept.event = EVENT_NONE;
	}
	return true;
}

/* La version anterior no entiende el archivo nuevo: antes de cambiarlo se deja una copia del que habia,
 * con lo que mide en el nombre. Si no se puede, se vuelve a intentar la proxima vez. */
static void _keepOlder(void) {
	static uint8_t data[sizeof(struct Kept)];
	char copy[sizeof(file) + 16];
	const char* end = strrchr(file, '.');
	int stem = end ? (int) (end - file) : (int) strlen(file);
	FILE* f = fopen(file, "rb");
	if (!f) {
		return;
	}
	size_t size = fread(data, 1, sizeof(data), f);
	fclose(f);
	if (size != older) {
		return;
	}
	snprintf(copy, sizeof(copy), "%.*s-%u.sav", stem, file, (unsigned) size);
	f = fopen(copy, "wb");
	if (!f) {
		return;
	}
	bool ok = fwrite(data, 1, size, f) == size;
	ok = !fclose(f) && ok;
	if (ok) {
		older = 0;
	} else {
		remove(copy);
	}
}

/* Primero entero en otro archivo: si la consola se apaga a medias, queda uno de los dos */
static bool _writeFile(void) {
	char other[sizeof(file) + 4];
	bool ok;
	if (older) {
		_keepOlder();
	}
	snprintf(other, sizeof(other), "%s.new", file);
	memcpy(kept.magic, "WYTW", 4);
	kept.size = sizeof(kept);
	kept.sum = _sum(&kept, sizeof(kept));
	FILE* f = fopen(other, "wb");
	if (!f) {
		return false;
	}
	ok = fwrite(&kept, 1, sizeof(kept), f) == sizeof(kept);
	ok = !fclose(f) && ok;
	if (!ok) {
		remove(other);
		return false;
	}
	remove(file);
	return !rename(other, file);
}

void gsTowerLoad(const struct mCoreConfig* config) {
	char other[sizeof(file) + 4];
	(void) config;
	if (gsTowerInside()) {
		return;
	}
	mCoreConfigDirectory(file, sizeof(file) - 16);
	strcat(file, "/weyard-tower.sav");
	snprintf(other, sizeof(other), "%s.new", file);
	begun = _readFile(file) || _readFile(other);
	if (!begun) {
		memset(&kept, 0, sizeof(kept));
	}
	changed = older && begun;
	bestSaved = -1;
}

void gsTowerSave(struct mCoreConfig* config) {
	if (!alone || !changed || !begun) { /* la historia no toca lo de la torre */
		return;
	}
	changed = false;
	_writeFile();
	if (bestSaved != (int) kept.best) {
		bestSaved = kept.best;
		mCoreConfigSetIntValue(config, "towerFloor", bestSaved);
		mCoreConfigSave(config);
	}
}

/* --- Desde fuera --- */

static void _fillAlbum(void);

void gsTowerLoadGame(int game, uint8_t* rom, size_t romSize) {
	int region = rom ? gsRegion(rom) : -1;
	bool ready = alone && game == 2 && region >= 0 && romSize == ROM_SIZE;
	int i;
	for (i = 0; ready && i < CALL_MAX; ++i) {
		calls[i] = gsRegionCall(rom, romSize, game, routines[i].entry, routines[i].address);
		ready = calls[i];
	}
	if (ready) {
		formations = formationTables[region];
		enemies = gsRegionData(rom, game, ENEMIES);
		abilities = gsRegionData(rom, game, ABILITIES);
		characters = gsRegionData(rom, game, CHARACTERS);
		summonTable = gsRegionData(rom, game, SUMMONS);
		elementRows = gsRegionData(rom, game, ELEMENT_ROWS);
		/* El primer enemigo de verdad, el Djinni de nuestra formacion, y la lista del final */
		ready = rom[enemies + ENEMY_OFF_LEVEL + ENEMY_SIZE] == 12 && _u16(&rom[formations + FORMATIONS * FORMATION_SIZE]) == ENEMY_FIRST + 1;
	}
	if (ready && cart == rom && state != TOWER_NONE && gsTowerInside()) {
		return; /* de vuelta de la pausa */
	}
	cart = NULL;
	_forget();
	/* En el juego normal no se cambia nada de la ROM */
	ready = gsGearLoadGame(ready ? game : 0, rom, romSize) && ready && gsHubLoadGame(rom, romSize, region);
	playing = false;
	if (ready) {
		cart = rom;
		state = TOWER_OUT;
		_fillAlbum();
	}
}

bool gsTowerInside(void) {
	return inside;
}

static void _foes(int floor, uint16_t foes[GS_TOWER_FOES]) {
	const struct Floor* f = _floor(floor);
	int i, j, n = 0;
	for (i = 0; i < KINDS; ++i) {
		for (j = 0; j < f->counts[i] && n < GS_TOWER_FOES; ++j) {
			foes[n++] = f->rows[i] + 1;
		}
	}
}

uint32_t gsTowerSummons(void) {
	return kept.known;
}

int gsTowerTeacher(int summon) {
	int i;
	for (i = 0; i < GS_TOWER_FLOORS && floors[i].summon != summon; ++i) {}
	return i < GS_TOWER_FLOORS ? i + 1 : 0;
}

void gsTowerEvent(struct GsTowerEvent* event) {
	memset(event, 0, sizeof(*event));
	event->djinni = -1;
	event->serial = kept.events;
	if (!inside || !kept.event) {
		return;
	}
	event->kind = kept.event;
	event->level = _floorLevel(EVENT);
	event->shards = _eventShards();
	if (kept.event == EVENT_THIEVES) {
		event->item = _eventItem();
	} else {
		event->djinni = kept.eventDjinni;
		event->have = _hasDjinni(kept.djinn, kept.eventDjinni);
		event->shards += event->have ? _repeated(SLOT_DJINNI, kept.eventHeight) : 0;
	}
	_foes(EVENT, event->foes);
}

void gsTowerWheel(struct GsTowerWheel* wheel) {
	int i;
	memset(wheel, 0, sizeof(*wheel));
	wheel->hit = hit;
	wheel->again = hitAgain;
	wheel->won = hitWon;
	wheel->spins = kept.spins;
	wheel->open = inside && kept.week && kept.week == _week();
	if (!wheel->open) {
		return;
	}
	wheel->ready = kept.spun != _day();
	wheel->hours = (DAY_SECONDS - GS_NOW % DAY_SECONDS + 3599) / 3600;
	wheel->days = 7 - (_day() + 3) % 7;
	for (i = 0; i < GS_TOWER_WHEEL; ++i) {
		wheel->slots[i].kind = slots[i].kind;
		wheel->slots[i].id = slots[i].kind == SLOT_SUMMON ? _u16(&cart[summonTable + kept.wheel[i] * 8]) : kept.wheel[i];
		wheel->slots[i].shards = _pay(kept.weekHeight) * slots[i].pay;
		wheel->slots[i].chance = slots[i].chance;
		wheel->slots[i].have = _hasSlot(i);
	}
}

void gsTowerDaily(struct GsTowerDaily* daily) {
	memset(daily, 0, sizeof(*daily));
	if (!kept.height) {
		return;
	}
	daily->height = kept.height;
	daily->level = _floorLevel(DAILY);
	daily->boss = _isBoss(DAILY);
	daily->won = kept.dayWon == kept.day;
	daily->rule = _rule(DAILY);
	_foes(DAILY, daily->foes);
	daily->shards = _dailyShards();
	daily->item = _dailyItem();
	daily->streak = _dailyStreak();
	daily->hours = (DAY_SECONDS - GS_NOW % DAY_SECONDS + 3599) / 3600;
}

int gsTowerForges(int member, struct GsTowerForge out[GS_TOWER_FORGES]) {
	int i, count = 0;
	memset(out, 0, GS_TOWER_FORGES * sizeof(*out));
	for (i = 0; begun && member < MEMBERS && i < SLOTS && count < GS_TOWER_FORGES; ++i) {
		int slot = _u16(&kept.units[member][UNIT_OFF_ITEMS + i * 2]);
		int item = slot & ITEM_MASK;
		struct GsTowerForge* f = &out[count];
		if (!(slot & ITEM_WORN)) {
			continue;
		}
		f->item = item;
		f->level = gsGearForged(item);
		if (gsGearForgeNext(item, &f->more, &f->attack, &f->price) || f->level) {
			++count;
		}
	}
	if (count < GS_TOWER_FORGES) {
		memset(&out[count], 0, sizeof(*out));
	}
	return count;
}

void gsTowerForge(int item) {
	if (state == TOWER_LOBBY && !ask && !travel && !settling && !moved) {
		smith = item;
		patience = PATIENCE;
	}
}

void gsTowerDare(void) {
	if (state == TOWER_LOBBY && !ask && !travel && !settling && !moved && kept.height && kept.dayWon != kept.day) {
		dare = true;
		patience = PATIENCE;
	}
}

static bool _free(void) {
	return restless <= RESTLESS && state == TOWER_LOBBY && !ask && !travel && !settling && !moved && !rise && !cure && !buy && !dare && !smith && !fight && !spin && !walk;
}

void gsTowerFight(void) {
	if (_free() && kept.event) {
		fight = true;
		patience = PATIENCE;
	}
}

void gsTowerSpin(void) {
	if (_free() && kept.spun != _day()) {
		spin = true;
		patience = PATIENCE;
	}
}

void gsTowerWalk(int member) {
	if (_free() && member >= 0 && member < MEMBERS && member != _walker()) {
		walk = member + 1;
		patience = PATIENCE;
	}
}

void gsTowerName(int member, char* out, size_t size) {
	gsTextName(kept.units[member], 14, out, size);
}

void gsTowerClimb(void) {
	if (_free()) {
		rise = true;
		patience = PATIENCE;
	}
}

void gsTowerHeal(void) {
	if (_free() && wounded && _shards() >= _heal()) {
		cure = true;
		patience = PATIENCE;
	}
}

void gsTowerBuy(int item) {
	if (_free()) {
		buy = item;
		patience = PATIENCE;
	}
}

void gsTowerRead(struct GsTowerView* view) {
	memset(view, 0, sizeof(*view));
	view->state = state;
	view->busy = ask || travel || dare || smith || rise || cure || buy || fight || spin || walk || (state == TOWER_LOBBY && restless > RESTLESS);
	view->moving = travel || settling || moved;
	view->hurt = wounded;
	view->heal = _heal();
	view->walker = _walker();
	view->floor = climbed + 1;
	view->level = _floorLevel(view->floor);
	view->boss = _isBoss(view->floor);
	view->best = kept.best;
	view->shards = _shards();
	view->part = start / GS_TOWER_PART;
	view->parts = _lastPart() + 1;
	view->note = note;
	view->rule = _rule(view->floor);
	view->blessing = kept.blessing;
	_offer(&view->offer);
	view->picked = pick;
	int first = climbed / GS_TOWER_PART * GS_TOWER_PART + 1;
	int i;
	for (i = 0; i < GS_TOWER_PART; ++i) {
		view->way[i] = _rule(first + i);
		view->guards[i] = -1;
		if (first + i <= GS_TOWER_FLOORS) {
			const struct Floor* f = &floors[first + i - 1];
			view->teach[i] = f->summon >= 0 && !(kept.known >> f->summon & 1) ? _u16(&cart[summonTable + f->summon * 8]) : 0;
			view->guards[i] = f->djinni >= 0 && !_hasDjinni(kept.djinn, f->djinni) ? f->djinni / DJINN_EACH : -1;
		}
	}
	_foes(view->floor, view->foes);
	view->canHard = kept.best >= HARD_FLOOR;
	view->hard = kept.hard;
	view->met = view->boss && kept.times[_like(view->floor) / 5 - 1];
}

void gsTowerPick(enum GsTowerPick which) {
	if (state == TOWER_LOBBY && !ask && !travel && !settling && kept.offer) {
		pick = which;
	}
}

bool gsTowerCalls(void) {
	return state == TOWER_LOBBY && (lapOver || kept.offer);
}

bool gsTowerLap(struct GsTowerLap* out) {
	*out = lap;
	return lapOver && state == TOWER_LOBBY && !kept.offer;
}

/* --- El album --- */

#define ALBUM_SIZE 640
static struct {
	uint8_t album;
	struct GsTowerPiece piece;
} pieces[ALBUM_SIZE];
static int pieceCount = 0;

static int _byPlace(const void* a, const void* b) {
	const struct GsTowerPiece* one = &((const __typeof__(pieces[0])*) a)->piece;
	const struct GsTowerPiece* two = &((const __typeof__(pieces[0])*) b)->piece;
	int albums = ((const __typeof__(pieces[0])*) a)->album - ((const __typeof__(pieces[0])*) b)->album;
	if (albums) {
		return albums;
	}
	return ((const __typeof__(pieces[0])*) a)->album != ALBUM_DJINN && one->first != two->first ? one->first - two->first : one->id - two->id;
}

static void _addPiece(int album, struct GsTowerPiece piece) {
	static const uint8_t albums[] = { ALBUM_THINGS, ALBUM_WEAPONS, ALBUM_ARMOR, ALBUM_SHIELDS, ALBUM_HELMS, ALBUM_EXTRAS, ALBUM_THINGS, ALBUM_THINGS, ALBUM_EXTRAS, ALBUM_EXTRAS };
	struct GsGearStats stats;
	int i;
	if (album < 0) {
		gsGearStats(piece.id, &stats);
		album = stats.kind < (int) sizeof(albums) ? albums[stats.kind] : ALBUM_THINGS;
		for (i = 0; i < pieceCount; ++i) {
			if (pieces[i].album < ALBUM_SPELLS && pieces[i].piece.id == piece.id) {
				/* Sigue en venta en el tramo siguiente */
				if (piece.source == SOURCE_SHOP) {
					pieces[i].piece.last = piece.last;
				}
				return;
			}
		}
	}
	if (pieceCount < ALBUM_SIZE) {
		pieces[pieceCount].album = album;
		pieces[pieceCount++].piece = piece;
	}
}

static void _fillAlbum(void) {
	uint16_t items[GS_TOWER_STOCK];
	int i, j;
	pieceCount = 0;
	for (i = 0; i < GS_STOCK_PARTS; ++i) {
		int count = gsGearStock(i, items);
		for (j = 0; j < count; ++j) {
			_addPiece(-1, (struct GsTowerPiece) { .id = items[j], .source = SOURCE_SHOP, .first = i * GS_TOWER_PART + 1, .last = i + 1 < GS_STOCK_PARTS ? (i + 1) * GS_TOWER_PART : 0 });
		}
	}
	for (i = 0; i < GS_PRIZES; ++i) {
		_addPiece(-1, (struct GsTowerPiece) { .id = gsGearPiece(i), .source = SOURCE_BOSS, .first = gsGearFloor(i) });
	}
	for (i = GS_BOOST_FIRST; i <= GS_BOOST_LAST; ++i) {
		_addPiece(-1, (struct GsTowerPiece) { .id = i, .source = SOURCE_GIFT });
	}
	for (i = 0; i < GS_POWERS; ++i) {
		const struct GsPower* power = gsGearPower(i);
		if (power->who >= 0) {
			_addPiece(ALBUM_SPELLS, (struct GsTowerPiece) { .id = power->ability, .source = SOURCE_LEVEL, .who = power->who, .first = power->level });
		}
	}
	uint8_t guarded[DJINN_ALL] = { 0 };
	for (i = 0; i < GS_TOWER_FLOORS; ++i) {
		if (floors[i].djinni >= 0) {
			guarded[floors[i].djinni] = true;
			_addPiece(ALBUM_DJINN, (struct GsTowerPiece) { .id = floors[i].djinni, .source = SOURCE_FLOOR, .first = i + 1 });
		}
	}
	for (i = 0; i < DJINN_ALL; ++i) {
		if (!guarded[i]) {
			_addPiece(ALBUM_DJINN, (struct GsTowerPiece) { .id = i, .source = SOURCE_WILD });
		}
	}
	qsort(pieces, pieceCount, sizeof(*pieces), _byPlace);
}

static bool _owned(int album, const struct GsTowerPiece* piece) {
	if (album == ALBUM_SPELLS) {
		return begun && _knows(kept.units[piece->who], piece->id);
	}
	return (album == ALBUM_DJINN ? kept.djinn : kept.found)[piece->id >> 3] >> (piece->id & 7) & 1;
}

int gsTowerAlbum(enum GsTowerAlbum album, int from, struct GsTowerPiece* out, int count, int* have) {
	int i, total = 0;
	*have = 0;
	for (i = 0; i < pieceCount; ++i) {
		if (pieces[i].album != album) {
			continue;
		}
		bool owned = _owned(album, &pieces[i].piece);
		*have += owned;
		if (total >= from && total < from + count) {
			out[total - from] = pieces[i].piece;
			out[total - from].have = owned;
		}
		++total;
	}
	return total;
}

static int _bits(const uint8_t* p, int size) {
	int count = 0;
	while (size--) {
		count += __builtin_popcount(*p++);
	}
	return count;
}

void gsTowerDiary(struct GsTowerDiary* diary) {
	static const uint16_t heights[] = { 5, 50, 100, 200, 300 };
	int enemies = _bits(kept.beaten, sizeof(kept.beaten));
	unsigned i;
	memset(diary, 0, sizeof(*diary));
	diary->wins = kept.wins;
	diary->losses = kept.losses;
	diary->items = _bits(kept.found, sizeof(kept.found));
	diary->djinn = _bits(kept.djinn, sizeof(kept.djinn));
	diary->specials = kept.specials;
	diary->dailies = kept.dailies;
	diary->streak = kept.streakBest;
	for (i = 0; i < GS_TOWER_BOSSES; ++i) {
		diary->medal |= (uint64_t) (kept.medals[i >> 3] >> (i & 7) & 1) << i;
	}
	diary->medals = _bits(kept.medals, sizeof(kept.medals));
	memcpy(diary->times, kept.times, sizeof(diary->times));
	for (i = 0; i < 5; ++i) {
		diary->deeds |= (kept.best >= heights[i]) << i;
	}
	diary->deeds |= (enemies >= 100) << 5 | (enemies >= GS_TOWER_SPECIES) << 6 | (diary->djinn >= ELEMENTS * DJINN_EACH) << 7 | (diary->items >= 100) << 8;
	diary->deeds |= (kept.specials >= 10) << 9 | !!(kept.deeds & DEED_FAST) << 10 | !!(kept.deeds & DEED_WHOLE) << 11;
	bool all = true;
	for (i = 0; i < GS_TOWER_BOSSES; ++i) {
		all = all && kept.times[i];
	}
	diary->deeds |= (kept.best >= 500) << 12 | (kept.best >= GS_TOWER_LAST) << 13 | (kept.wins >= 500) << 14 | (kept.specials >= 50) << 15 | all << 16;
	/* Los objetos de la torre sin fin son los ultimos */
	all = true;
	for (i = GS_TOWER_BOSSES; i < GS_PRIZES; ++i) {
		all = all && kept.given[i >> 3] >> (i & 7) & 1;
	}
	diary->deeds |= all << 17 | (kept.dailies >= 10) << 18 | (kept.streakBest >= GS_TOWER_WEEK) << 19;
	diary->deeds |= (diary->medals >= 1) << 20 | (diary->medals >= 10) << 21 | (diary->medals >= 25) << 22 | (diary->medals >= GS_TOWER_BOSSES) << 23;
}

bool gsTowerBeaten(int row) {
	return row >= 0 && row < ENEMY_ROWS && kept.beaten[row >> 3] >> (row & 7) & 1;
}

bool gsTowerHas(int row) {
	int floor;
	for (floor = 1; floor <= GS_TOWER_FLOORS; ++floor) {
		if (_joinedBy(floor, row)) {
			return true;
		}
	}
	return false;
}

int gsTowerGuard(int floor) {
	return floors[_like(floor) - 1].rows[0];
}

int gsTowerBossRow(int boss) {
	return floors[boss * 5 + 4].rows[0];
}

void gsTowerOpen(bool tower) {
	alone = tower;
	left = false;
}

bool gsTowerOpened(void) {
	return alone;
}

bool gsTowerLeft(void) {
	return left;
}

void gsTowerLeave(void) {
	if (state == TOWER_LOBBY && !ask) {
		ask = true;
		patience = PATIENCE;
		note = TOWER_NOTE_NONE;
	}
}

void gsTowerQuiet(void) {
	note = TOWER_NOTE_NONE;
}

void gsTowerCancel(void) {
	ask = false;
	note = TOWER_NOTE_NONE;
}

void gsTowerStart(int part) {
	if (state == TOWER_LOBBY && !ask && !travel && !settling && part >= 0 && part <= _lastPart()) {
		start = part * GS_TOWER_PART;
		climbed = start;
		kept.blessing = BLESSING_NONE;
		changed = true;
		moved = true;
		_newLap();
		_stock();
	}
}

void gsTowerHard(bool on) {
	if (state != TOWER_LOBBY || ask || travel || settling || moved || kept.best < HARD_FLOOR) {
		return;
	}
	kept.hard = on;
	changed = true;
	if (climbed != start) {
		gsTowerStart(start / GS_TOWER_PART);
	}
}

/* Las piezas iguales comparten las mejoras: el juego solo guarda de cada una que objeto es */
static void _smith(struct mCore* core, uint8_t* ram) {
	int item = smith;
	int more, price;
	bool attack;
	smith = 0;
	if (!gsGearForgeNext(item, &more, &attack, &price) || _u32(&ram[COINS]) < (uint32_t) price) {
		return;
	}
	_put32(&ram[COINS], _u32(&ram[COINS]) - price);
	kept.forged[item >> 1] += 1 << (item & 1) * 4;
	gsGearForge(item, _forged(item));
	gsCallBegin(core);
	_refresh(core);
	gsCallEnd(core);
	changed = true;
	_keep(ram);
}

/* Curarse, como con el sanador */
static void _cure(struct mCore* core, uint8_t* ram) {
	if (_u32(&ram[COINS]) < (uint32_t) _heal()) {
		return;
	}
	_put32(&ram[COINS], _u32(&ram[COINS]) - _heal());
	gsCallBegin(core);
	_rest(core, ram, 100);
	gsCallEnd(core);
	wounded = false;
	_keep(ram);
}

/* Comprar, como con el tendero; se lo queda el primero que lo pueda usar */
static void _purchase(struct mCore* core, uint8_t* ram) {
	uint16_t items[GS_TOWER_SHELF];
	struct GsGearStats stats;
	int count = gsTowerStock(items);
	int item = buy;
	int i;
	buy = 0;
	for (i = 0; i < count && items[i] != item; ++i) {}
	gsGearStats(item, &stats);
	if (i == count || _u32(&ram[COINS]) < (uint32_t) stats.price) {
		return;
	}
	/* No es un premio: ni se anuncia ni sale en el resumen */
	int had = lap.prizes;
	int told = gained;
	gsCallBegin(core);
	bool room = _hand(core, ram, item);
	gsCallEnd(core);
	lap.prizes = had;
	gained = told;
	if (!room) {
		_setNote(TOWER_NOTE_FULL);
		return;
	}
	_put32(&ram[COINS], _u32(&ram[COINS]) - stats.price);
	_setNote(TOWER_NOTE_BOUGHT);
	_keep(ram);
}

/* En el recibidor, con el juego en calma */
static void _attend(struct mCore* core, uint8_t* ram) {
	if (_u16(&ram[STATE]) != GS_HUB_SCENE) {
		/* Se ha ido por su cuenta, con Teletransporte o algo asi */
		_goHome(core);
		return;
	}
	travel = 0;
	if (moved) {
		/* Para que el tablero de la reja marque el nuevo piso */
		moved = false;
		_keep(ram);
		_travel(core, ram, GS_HUB_GATE);
		return;
	}
	if (pick) {
		_choose(core, ram);
	}
	if (kept.day != _day() && kept.best >= GS_TOWER_DAILY) {
		kept.day = _day();
		kept.height = kept.best;
		changed = true;
		dare = false;
	}
	if (kept.week != _week()) {
		_newWheel();
		spin = false;
	}
	if (spin) {
		_spinWheel(core, ram);
	}
	if (walk) {
		/* La sala se vuelve a cargar con el */
		kept.walker = walk;
		changed = true;
		walk = 0;
		_keep(ram);
		_travel(core, ram, GS_HUB_DOOR);
		return;
	}
	if (smith) {
		_smith(core, ram);
	}
	if (fight) {
		fight = false;
		if (kept.event && !_climb(core, ram, EVENT)) {
			_setNote(TOWER_NOTE_BUSY);
		}
		return;
	}
	if (dare) {
		dare = false;
		if (!_climb(core, ram, DAILY)) {
			_setNote(TOWER_NOTE_BUSY);
		}
		return;
	}
	if (cure) {
		cure = false;
		_cure(core, ram);
		_setNote(TOWER_NOTE_HEALED);
	}
	if (buy) {
		_purchase(core, ram);
	}
	if (rise) {
		rise = false;
		if (!_climb(core, ram, 0)) {
			_setNote(TOWER_NOTE_BUSY);
		}
		return;
	}
	_put32(&ram[SHOP_CREDIT], 0);
	if (--check <= 0) {
		check = CHECK_FRAMES;
		_keep(ram);
	}
	switch (gsHubWant(ram)) {
	case HUB_WANT_CLIMB:
		if (!_climb(core, ram, 0)) {
			_travel(core, ram, GS_HUB_GATE);
			_setNote(TOWER_NOTE_FAILED);
		}
		break;
	case HUB_WANT_LEAVE:
		_goHome(core);
		left = true;
		break;
	case HUB_WANT_HEAL:
		_cure(core, ram);
		break;
	case HUB_WANT_NOTHING:
		break;
	}
}

/* Devuelve los botones, que mientras tanto los pone la torre */
static uint16_t _boot(struct mCore* core, uint8_t* ram) {
	int step = BOOT_STEP + bootTries * 3;
	int scene = _u16(&ram[STATE]);
	if (!booting) {
		/* Al abrirla, o si se ha reiniciado estando dentro */
		booting = true;
		bootFrames = 0;
		bootTries = 0;
		core->reset(core);
		return 0;
	}
	if (++bootFrames > BOOT_AGAIN) {
		core->reset(core);
		bootFrames = 0;
		bootTries = (bootTries + 1) % BOOT_TRIES;
		return 0;
	}
	if (playing && scene >= SCENE_FIRST && scene < GS_HUB_SCENE && gsCallCalm(core, ram)) {
		if (_enter(core, ram)) {
			booting = false;
		}
		return 0;
	}
	if (bootFrames >= BOOT_FIRST && bootFrames % step < BOOT_PRESS) {
		static const uint8_t turns[BOOT_KEYS] = { KEY_BIT_START, KEY_BIT_A, KEY_BIT_B, KEY_BIT_B, KEY_BIT_B };
		return turns[bootFrames / step % BOOT_KEYS];
	}
	return 0;
}

bool gsTowerBooting(void) {
	return alone && state == TOWER_OUT && booting;
}

uint16_t gsTowerRun(struct mCore* core, uint16_t keys) {
	uint8_t* ram;
	if (state == TOWER_NONE || !(ram = _ram(core))) {
		return keys;
	}
	if (note && --noteFrames <= 0) {
		note = TOWER_NOTE_NONE;
	}
	if (gsTowerInside() && (!_marked(ram) || _u32(&ram[MARK + 4]) != stamp)) {
		/* Se ha reiniciado o cargado otra cosa: la subida se acaba, y lo de ahora es lo que vale */
		_forget();
	}
	if (state == TOWER_BATTLE) {
		bool now = ram[GS_FLAGS] & FLAG_BATTLE;
		if (now) {
			uint32_t battle = core->rawRead32(core, BATTLE_POINTER, -1);
			fighting = true;
			++spent;
			/* El juego da por sabidas las que se pueden pagar con los Djinn que se tienen: aqui, solo las aprendidas */
			_put32(&ram[SIDE], _u32(&ram[SIDE]) & kept.known);
			if (_rule(daring ? trial : climbed + 1) == RULE_NO_PSYNERGY) {
				int m;
				for (m = 0; m < MEMBERS; ++m) {
					_put16(&_unit(ram, m)[UNIT_OFF_NOW + 2], 0);
				}
			}
			if (battle >> 24 == 2) {
				core->rawWrite8(core, battle + BATTLE_OFF_SHIELD, -1, 0);
			}
			/* El juego pone a los Djinn del lado del grupo, porque siempre pelean solos: al caer no se
			 * retirarian, y con otros enemigos al lado la batalla no se acabaria nunca */
			int i;
			for (i = 0; i < FOES_MAX; ++i) {
				uint8_t* foe = &ram[FOES + i * UNIT_SIZE];
				int who = _u16(&foe[UNIT_OFF_WHO]);
				if (_u16(&foe[UNIT_OFF_MAX]) && who >= FOE_DJINNI && who <= FOE_DJINNI_LAST) {
					foe[UNIT_OFF_SIDE] = SIDE_ENEMY;
				}
			}
		} else if (fighting) {
			_finish(ram);
		} else if (--waiting <= 0) {
			/* Que no empiece mas tarde, ya sin los enemigos de la torre */
			uint32_t field = core->rawRead32(core, FIELD_POINTER, -1);
			if (field >> 24 == 2 && core->rawRead16(core, field + FIELD_OFF_ENCOUNTER, -1) == FORMATION_OURS) {
				core->rawWrite16(core, field + FIELD_OFF_ENCOUNTER, -1, 0);
			}
			_unswap();
			gsCallBegin(core);
			_wake(core, ram);
			gsCallEnd(core);
			if (daring) {
				_healBack(ram);
				daring = false;
			}
			state = TOWER_LOBBY;
			_setNote(TOWER_NOTE_FAILED);
		}
		return now ? keys : 0;
	}
	bool calm = gsCallCalm(core, ram);
	restless = calm ? 0 : restless + 1;
	if (state == TOWER_OUT) {
		playing = _playing(ram);
		return left ? 0 : _boot(core, ram);
	}
	if (state == TOWER_LOBBY) {
		wounded = _hurt(ram);
		if (begun) {
			_put32(&ram[SIDE], kept.known);
		}
		bool enough = _u32(&ram[COINS]) >= (uint32_t) _heal();
		struct GsHubFacts facts = { climbed + 1, _floorLevel(climbed + 1), _heal(), kept.best, reward, start + 1, _rule(climbed + 1), _isBoss(climbed + 1), enough, wounded, kept.offer };
		_setFlag(ram, FLAG_BIT(FLAG_NO_ENCOUNTERS), true);
		_setFlag(ram, FLAG_BIT(FLAG_CANNOT_SAVE), true);
		_setFlag(ram, FLAG_BIT(FLAG_ARENA), false);
		if (!gsHubPrepare(ram, &facts) && travel) {
			calm = false; /* aun no se ha cargado la sala */
		}
		if (travel && --travel <= 0) {
			_goHome(core);
			_setNote(TOWER_NOTE_FAILED);
			return 0;
		}
	}
	if (ask && calm && !settling) {
		_goHome(core);
		left = true;
		return 0;
	}
	if ((ask || dare || rise || cure || buy || smith || fight || spin || walk) && !travel && --patience <= 0) {
		ask = dare = rise = cure = fight = spin = false;
		buy = smith = walk = 0;
		_setNote(TOWER_NOTE_BUSY);
	}
	if (settling) {
		/* Quien pasa los textos pulsando A no quiere abrir el menu al volver */
		settling = keys || !calm;
		if (!settling) {
			_welcome(core, ram);
		}
		return 0;
	}
	if (state == TOWER_LOBBY) {
		if (calm) {
			_attend(core, ram);
		}
		if (travel || gsHubWanted(ram)) {
			return 0;
		}
	}
	return keys;
}

void gsTowerClose(struct mCore* core) {
	if (gsTowerInside()) {
		_goHome(core);
	}
	booting = false;
}
