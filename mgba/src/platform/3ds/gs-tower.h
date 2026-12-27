/* La Torre de Weyard: doscientos pisos de combates en Golden Sun: The Lost Age.
 *
 * Los combates son los del propio juego. El grupo de la torre es aparte: empieza desde cero, y sus
 * niveles, objetos y Djinn se guardan en un archivo propio. Al entrar se guarda en la memoria como
 * estaba la partida y al salir se deja igual.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#ifndef GS_TOWER_H
#define GS_TOWER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "gs-gear.h"

struct mCore;
struct mCoreConfig;

#define GS_TOWER_PART 10 /* pisos de cada tramo, con un punto de guardado al final */
#define GS_TOWER_LAST 999 /* pasados los doscientos se vuelve a empezar, cada vez mas dificil */
#define GS_TOWER_BOSSES 40
#define GS_TOWER_DEEDS 24
#define GS_TOWER_DAILY 10 /* piso que hay que superar para tener retos */
#define GS_TOWER_WEEK 7 /* cada tantos dias seguidos, un objeto */
#define GS_TOWER_FOES 6
#define GS_TOWER_SHELF (GS_TOWER_STOCK + 6) /* lo de la tienda y lo que trae el mercader */

enum GsTowerState {
	TOWER_NONE, /* no se puede con este juego */
	TOWER_OUT,
	TOWER_LOBBY, /* en el recibidor */
	TOWER_BATTLE,
};

enum GsTowerNote {
	TOWER_NOTE_NONE,
	TOWER_NOTE_BUSY, /* hay un menu, un dialogo o una escena a medias */
	TOWER_NOTE_NO_ROOM, /* nadie tiene hueco para un premio: lo tendra en cuanto lo haya */
	TOWER_NOTE_FAILED,
	TOWER_NOTE_BOUGHT,
	TOWER_NOTE_FULL, /* nadie tiene hueco para lo que se quiere comprar */
	TOWER_NOTE_HEALED,
};

/* Lo que cambia en algunos pisos */
enum GsTowerRule {
	RULE_NONE,
	RULE_NO_DJINN,
	RULE_NO_PSYNERGY,
	RULE_STEEL,
	RULE_FAST,
	RULE_POISON,
	RULE_GOLD,
	RULE_VENUS, /* y los otros tres elementos, en su orden */
	RULE_JUPITER = RULE_VENUS + 3,
	RULE_MAX,
};

/* La ayuda que se puede elegir tras un jefe */
enum GsTowerBlessing {
	BLESSING_NONE,
	BLESSING_STRENGTH,
	BLESSING_SHIELD,
	BLESSING_FORTUNE,
	BLESSING_WISDOM,
	BLESSING_REST,
	BLESSING_WIND,
	BLESSING_MAX,
};

/* Lo que se ofrece tras un jefe; floor 0: nada */
struct GsTowerOffer {
	int floor;
	int item;
	int shards;
	enum GsTowerBlessing blessing;
	bool medal; /* es la primera vez que cae en el modo dificil */
};

enum GsTowerPick { PICK_ITEM = 1, PICK_SHARDS, PICK_BLESSING };

struct GsTowerDiary {
	int wins;
	int losses;
	int items; /* distintos que se han tenido */
	int djinn;
	int specials; /* pisos con regla superados */
	int dailies; /* retos superados */
	int medals; /* jefes vencidos en el modo dificil */
	uint64_t medal; /* un bit por jefe */
	int streak; /* la racha mas larga */
	unsigned deeds; /* un bit por logro */
	uint16_t times[GS_TOWER_BOSSES]; /* segundos del mejor combate contra cada jefe; 0: sin vencer */
};

/* Lo que lleva puesto alguien y se puede mejorar */
#define GS_TOWER_FORGES 8
struct GsTowerForge {
	uint16_t item;
	bool attack; /* o defensa */
	int level;
	int more; /* lo que suma la siguiente mejora */
	int price; /* 0: ya no admite mas */
};

/* El album: todo lo que se puede conseguir en la torre, por clases */
enum GsTowerAlbum { ALBUM_WEAPONS, ALBUM_ARMOR, ALBUM_SHIELDS, ALBUM_HELMS, ALBUM_EXTRAS, ALBUM_THINGS, ALBUM_SPELLS, ALBUM_DJINN, ALBUM_MAX };

enum GsTowerSource {
	SOURCE_SHOP, /* en la tienda, del piso first al last; last 0: desde ahi hasta el final */
	SOURCE_BOSS, /* el jefe del piso first */
	SOURCE_FLOOR, /* al superar el piso first */
	SOURCE_LEVEL, /* la aprende who en el nivel first */
	SOURCE_WILD, /* eventos, modo dificil y ruleta */
	SOURCE_GIFT, /* cofres, retos y jefes repetidos */
};

struct GsTowerPiece {
	uint16_t id; /* objeto, Psinergia, o elemento x 20 + numero */
	uint8_t source;
	uint8_t who;
	uint16_t first, last;
	bool have;
};

/* El reto de hoy: un combate aparte, que no cuenta para la subida */
struct GsTowerDaily {
	int height; /* piso al que equivale; 0: aun no hay retos */
	int level;
	bool boss;
	bool won;
	enum GsTowerRule rule;
	uint16_t foes[GS_TOWER_FOES]; /* fila + 1 */
	int shards;
	int item; /* el del septimo dia */
	int streak; /* dias seguidos, con el de hoy si ya se ha superado */
	int hours; /* las que faltan para el siguiente */
};

/* Lo que puede aparecer tras ganar un piso: un combate aparte, que se va al subir otro */
enum GsTowerEventKind {
	EVENT_NONE,
	EVENT_DJINNI, /* un Djinni salvaje */
	EVENT_BOSS, /* un jefe errante, mas duro, que guarda un Djinni */
	EVENT_THIEVES, /* ladrones cargados de fragmentos, y un objeto */
	EVENT_MAX,
};

struct GsTowerEvent {
	enum GsTowerEventKind kind;
	int serial; /* cambia con cada uno */
	int level;
	int djinni; /* elemento x 20 + numero, o -1 */
	bool have; /* ya se tiene */
	int shards; /* con lo que se da de mas si ya se tiene */
	int item;
	uint16_t foes[GS_TOWER_FOES]; /* fila + 1 */
};

/* La ruleta: una tirada al dia, y otros premios cada lunes */
#define GS_TOWER_WHEEL 8
enum GsTowerSlot { SLOT_SHARDS, SLOT_ITEM, SLOT_DJINNI, SLOT_SUMMON };
struct GsTowerWheel {
	struct {
		enum GsTowerSlot kind;
		int id; /* objeto, elemento x 20 + numero, o la Psinergia de la invocacion */
		int shards; /* lo que da; en los demas, si ya se tiene */
		int chance; /* por ciento */
		bool have;
	} slots[GS_TOWER_WHEEL];
	bool open; /* ya hay premios */
	bool ready; /* queda la tirada de hoy */
	int hours; /* para la siguiente */
	int days; /* para que cambien los premios */
	int spins; /* cambia con cada tirada */
	int hit; /* donde ha caido la ultima, o -1 */
	bool again; /* ya se tenia: ha dado fragmentos */
	int won; /* cuantos */
};

/* Lo hecho en un tramo, de un punto de guardado al siguiente */
#define GS_TOWER_PRIZES 16
struct GsTowerLap {
	int first, last; /* pisos */
	int seconds; /* solo de combate */
	int bestSeconds; /* lo que se tardo la vez mas rapida, sin contar esta; 0: es la primera */
	int foes;
	int shards;
	uint32_t experience;
	int levels[2]; /* antes y despues */
	int boss; /* fila del ultimo jefe */
	int prizes;
	struct {
		uint8_t kind; /* enum GsTowerPrize */
		uint16_t id;
	} prize[GS_TOWER_PRIZES];
};

enum GsTowerPrize { PRIZE_ITEM, PRIZE_DJINNI, PRIZE_SPELL }; /* objeto, elemento o Psinergia (tambien las invocaciones) */

struct GsTowerView {
	enum GsTowerState state;
	bool moving; /* se esta cargando la sala */
	bool busy; /* hay algo pedido que aun no se ha hecho */
	int floor; /* el que toca, o en el que se esta: 1 es el primero */
	int level; /* de sus enemigos */
	bool boss;
	int best;
	int shards;
	int part; /* tramo en el que se empieza, y hasta cual se puede elegir */
	int parts;
	enum GsTowerNote note;
	enum GsTowerRule rule; /* del piso que toca */
	enum GsTowerBlessing blessing;
	struct GsTowerOffer offer;
	bool picked; /* ya elegida: se da en cuanto el juego deja el dialogo o el menu */
	uint16_t teach[GS_TOWER_PART]; /* invocacion que guarda el jefe de cada piso del tramo, si aun no se sabe */
	int8_t guards[GS_TOWER_PART]; /* elemento del Djinni que guarda, o -1 */
	enum GsTowerRule way[GS_TOWER_PART]; /* la regla de cada piso del tramo del que toca */
	uint16_t foes[GS_TOWER_FOES]; /* quien espera en ese piso: fila + 1; 0: nadie mas */
	bool met; /* a ese jefe ya se le ha vencido */
	bool hurt; /* alguien necesita curarse */
	int heal; /* lo que cuesta */
	int walker; /* quien camina por la sala */
	bool canHard; /* ya se puede elegir el modo dificil */
	bool hard;
};

/* game: 1 o 2; 0 si no es un juego compatible. Tambien al volver de la pausa: no corta la subida. */
void gsTowerLoadGame(int game, uint8_t* rom, size_t romSize);
/* Lo de la torre va en su archivo, junto a la configuracion; el record, tambien en ella */
void gsTowerLoad(const struct mCoreConfig* config);
void gsTowerSave(struct mCoreConfig* config); /* solo si ha cambiado */

/* La torre es un juego aparte: usa la ROM del segundo, pero ni lee ni toca sus partidas. Se decide antes de
 * abrir la ROM; con false, la torre no existe. */
void gsTowerOpen(bool alone);
bool gsTowerOpened(void);
bool gsTowerLeft(void); /* han pedido salir: hay que cerrar el juego */
bool gsTowerInside(void); /* ya se esta en ella */
void gsTowerRead(struct GsTowerView* view);

/* Piden algo; se hace en gsTowerRun, en cuanto el juego este en calma. Subir, comprar y curarse se
 * puede tambien andando por el recibidor. */
void gsTowerClimb(void);
void gsTowerFight(void); /* el combate del evento */
void gsTowerSpin(void);
void gsTowerWalk(int member); /* quien camina por la sala; no cambia quien lucha */
void gsTowerName(int member, char* out, size_t size);
void gsTowerEvent(struct GsTowerEvent* event);
void gsTowerWheel(struct GsTowerWheel* wheel);
uint32_t gsTowerSummons(void); /* un bit por cada una aprendida */
int gsTowerTeacher(int summon); /* piso del jefe que la guarda, o 0 si se sabe desde el principio */
void gsTowerHeal(void);
void gsTowerBuy(int item);
bool gsTowerBooting(void); /* se esta abriendo: va deprisa y sin hacer caso a los botones */
void gsTowerLeave(void);
void gsTowerCancel(void);
void gsTowerQuiet(void); /* el aviso ya se ha visto */
void gsTowerStart(int part); /* empezar en otro tramo ya superado */
/* El modo dificil. A medio tramo hay que repetirlo; el reto de hoy no cambia. */
void gsTowerHard(bool on);
void gsTowerPick(enum GsTowerPick pick); /* la recompensa del jefe */

/* El tramo que se acaba de superar, hasta que se vuelve a subir. false: no hay, o falta elegir la recompensa. */
bool gsTowerCalls(void); /* hay una recompensa por elegir o un resumen que ver */
bool gsTowerLap(struct GsTowerLap* lap);
/* Copia las de una clase desde la numero from. Devuelve cuantas hay en total, y en have las que se tienen. */
int gsTowerAlbum(enum GsTowerAlbum album, int from, struct GsTowerPiece* out, int count, int* have);
int gsTowerForges(int member, struct GsTowerForge out[GS_TOWER_FORGES]);
void gsTowerForge(int item); /* mejorarlo una vez */
void gsTowerDaily(struct GsTowerDaily* daily);
void gsTowerDare(void); /* luchar en el reto de hoy, sin pasar por el circulo */
void gsTowerDiary(struct GsTowerDiary* diary);
/* row: fila del enemigo en el juego */
bool gsTowerBeaten(int row);
bool gsTowerHas(int row); /* sale en algun piso */
/* El jefe de un piso: su fila */
int gsTowerBossRow(int boss);
int gsTowerGuard(int floor); /* fila del primer enemigo de ese piso */
/* Lo que vende ahora la tienda. Devuelve cuantos. */
int gsTowerStock(uint16_t items[GS_TOWER_SHELF]);

/* Una vez por vuelta, entre dos fotogramas del juego. Recibe las teclas y devuelve las que le llegan. */
uint16_t gsTowerRun(struct mCore* core, uint16_t keys);
/* Antes de cerrar el juego: si se esta dentro, devuelve la partida */
void gsTowerClose(struct mCore* core);

#endif
