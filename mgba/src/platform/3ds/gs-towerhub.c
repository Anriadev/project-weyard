/* El recibidor de la Torre de Weyard. Los guiones estan en tools/torre/guiones.c; aqui se ponen en
 * la ROM, se les dice donde estan las rutinas del juego y se cambia a quien habla cada uno.
 * Direcciones: ver docs/RAM_MAP.md.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include "gs-towerhub.h"

#include "gs-gear.h"
#include "gs-text.h"
#include "gs-towerscripts.h"

#include <stdlib.h>
#include <string.h>

#define ROM_BASE 0x08000000
#define TEXTS_AT 0xFA8000
#define TABLE 0xFB7E00

/* EWRAM */
#define CUES 0xA144 /* a que responde cada personaje de la sala, ya cargada */
#define CUE_SIZE 12
#define CUE_OFF_VALUE 8
#define MAIL 0x3A8
enum { MAIL_WANT = 0, MAIL_BOSS = 1, MAIL_FLOOR = 2, MAIL_LEVEL = 4, MAIL_PRICE = 6, MAIL_BEST = 8, MAIL_REWARD = 10, MAIL_NEWS = 12, MAIL_ENOUGH = 13, MAIL_START = 14, MAIL_GAINS = 16, MAIL_RULE = MAIL_GAINS + GS_HUB_GAINS * 4, MAIL_CHOICE };

#define SHOP_ROW 66
#define SHOP_RUN 0x2C4 /* desde el principio de las tiendas */
#define THUMB_PUSH 0xB5E0 /* push {r5, r6, r7, lr} */
#define THUMB_RETURN 0x4770

/* Las rutinas que usan los guiones, en su orden. Se llaman por la tabla de saltos de cada parte. */
static const struct {
	uint32_t address;
	enum { SAME, GAME, SHOP } part;
} routines[] = {
	{ 0x0000C0, SAME }, { 0x020198, SAME }, { 0x0201A0, SAME }, { 0x038118, SAME }, { 0x038120, SAME },
	{ 0x0C8018, GAME }, { 0x0C8020, GAME }, { 0x0C84E0, GAME }, { 0x0C8158, GAME }, { 0x0C8180, GAME }, { 0x0C8188, GAME },
	{ 0x0C8070, GAME }, { 0x0C8098, GAME }, { 0x0C80D0, GAME }, { 0x0C80F0, GAME }, { 0x0C8290, GAME }, { 0x0C8298, GAME },
	{ 0x0C8088, GAME }, { 0x0380F8, SAME }, { 0x038010, SAME }, { 0x038018, SAME }, { 0x0380C8, SAME },
	{ 0x0C81E8, GAME },
};
#define ROUTINES (int) (sizeof(routines) / sizeof(*routines))
/* da un billete de juego si se ha gastado bastante; desde el principio de las tiendas */
static const uint32_t shopTicket[2] = { 0x2490, 0x2494 };
static const uint32_t moved[2][3] = { { 0, 0, 0 }, { 0, 0x9000, 0x4000 } };
static const uint32_t shopRows[2] = { 0x10C3F4, 0x110408 }; /* la fila 0, que no es de ninguna tienda */
static const uint16_t cuesMoved[2] = { 0, 0x18 };
static const uint32_t attendants[2] = { 0x02008BB1, 0x02008BC9 };

enum { SCRIPT_ATTENDANT, SCRIPT_CLIMB, SCRIPT_REPORT, SCRIPT_LEAVE, SCRIPT_HEALER, SCRIPT_ELDER, SCRIPT_SHOP };
#define CUE_ATTENDANT 8

/* Quien dice que: fila de la sala, y guion o texto */
static const struct {
	uint8_t row;
	int8_t script;
	uint8_t text;
} cast[] = {
	{ CUE_ATTENDANT, SCRIPT_ATTENDANT, 0 },
	{ 9, SCRIPT_SHOP, 0 },
	{ 10, SCRIPT_HEALER, 0 },
	{ 22, SCRIPT_ELDER, 0 },
	{ 26, SCRIPT_CLIMB, 0 },
	{ 27, SCRIPT_LEAVE, 0 },
	{ 28, SCRIPT_REPORT, 0 },
	{ 11, -1, 12 },
	{ 20, -1, 13 },
	{ 14, -1, 14 },
	{ 13, -1, 15 },
	{ 16, -1, 16 },
	{ 17, -1, 17 },
};

/* Los dialogos, con los codigos del juego: 3 salto de linea, 1 otra pagina, 2 fin, 1e pregunta y 16 un numero */
#define LINES 25
static const uint16_t firstLine[2] = { 5094, 5565 }; /* todos del mismo grupo de 256 */
static const char* const lines[2][LINES] = {
	{
		"Welcome to the<3>Tower of Weyard!<1>Next is floor <16>.<2>",
		"This is floor <16>.<3>Do you want to fight?<1e>",
		"A powerful foe waits<3>on floor <16>.<1>Do you want to fight?<1e>",
		"Good luck!<2>",
		"You won! You have cleared<3>floor <16>.<2>",
		"You lost...<1>You can start again<3>from floor <16>.<2>",
		"Unbelievable!!!<3>You have reached the top<3>of the tower!<2>",
		"Do you want to leave the tower?<3>You will start again<3>from floor <16>.<1e>",
		"I can heal everyone<3>for <16> shards.<3>What do you say?<1e>",
		"I need <16> shards<3>to heal everyone.<2>",
		"There you go!<3>Good luck!<2>",
		"The highest floor you have<3>ever cleared is floor <16>.<2>",
		"Win fights to earn shards.<3>The man at the counter has<3>new goods every ten floors.<2>",
		"Your wounds do not heal<3>between fights. Talk to the<3>healer if you need help.<2>",
		"A powerful foe waits on<3>every fifth floor. I hope<3>you are ready!<2>",
		"Every ten floors your progress<3>is saved. If you lose, you<3>start again from there.<2>",
		"The first four in your party<3>will fight, but everyone<3>learns from it.<2>",
		"There is no running away<3>in the tower!<2>",
		"Your foes are level <16>.<1>Step into the circle<3>when you are ready.<2>",
		"Here are <16> shards!<2>",
		"<12><1> got<3><14><2>!<2>",
		"<12><1> found the<3>Djinni <15>!<2>",
		"You can now<3>summon <15>!<2>",
		"<12><1> learned<3><15>!<2>",
		"Well done! From now on<3>you will start from<3>floor <16>.<2>",
	}, {
		"¡Bienvenido a la<3>Torre de Weyard!<1>Ahora toca el piso <16>.<2>",
		"Este es el piso <16>.<3>¿Quieres luchar?<1e>",
		"Un enemigo muy poderoso<3>espera en el piso <16>.<1>¿Quieres luchar?<1e>",
		"¡Buena suerte!<2>",
		"¡Has ganado! Has superado<3>el piso <16>.<2>",
		"Has perdido...<1>Puedes empezar otra vez<3>desde el piso <16>.<2>",
		"¡Increíble! ¡Has llegado<3>a lo más alto de la torre!<2>",
		"¿Quieres salir de la torre?<3>Cuando vuelvas empezarás<3>desde el piso <16>.<1e>",
		"Puedo curaros a todos<3>por <16> fragmentos.<3>¿Qué me dices?<1e>",
		"Necesito <16> fragmentos<3>para curaros a todos.<2>",
		"¡Listo!<3>¡Buena suerte!<2>",
		"El piso más alto que has<3>superado es el <16>.<2>",
		"Gana combates y te daremos<3>fragmentos. La tienda cambia<3>cada diez pisos.<2>",
		"Tus heridas no se curan<3>entre combates. Habla con el<3>sanador si necesitas ayuda.<2>",
		"Cada cinco pisos espera un<3>enemigo muy poderoso.<3>¡Espero que estés listo!<2>",
		"Cada diez pisos se guarda<3>tu aventura. Si pierdes,<3>empiezas desde ahí.<2>",
		"Luchan los cuatro primeros<3>del grupo, pero todos<3>aprenden del combate.<2>",
		"¡En la torre no se puede<3>huir de un combate!<2>",
		"Tus enemigos son<3>de nivel <16>.<1>Entra en el círculo<3>cuando estés listo.<2>",
		"¡Aquí tienes<3><16> fragmentos!<2>",
		"¡<12><1> recibe<3><14><2>!<2>",
		"¡El Djinn <15> se<3>une a <12><1>!<2>",
		"¡Ahora puedes<3>invocar a <15>!<2>",
		"¡<12><1> aprende<3><15>!<2>",
		"¡Muy bien! Desde ahora<3>empezarás en el piso <16>.<2>",
	},
};
/* Los que no caben ahi van con los de la tienda, en el sitio de los del templo */
#define MORE 18
static const uint16_t firstMore[2] = { 4820, 5287 };
static const char* const more[2][MORE] = {
	{
		"There was a chest<3>behind the gate!<3>It held <16> shards.<2>",
		"You found a fountain<3>on the way. Everyone<3>is healed!<2>",
		"A merchant is here today.<3>Look in the shop for<3>some rare goods!<2>",
		"But the tower does not<3>end here! The foes above<3>are stronger every time.<2>",
		"Choose your reward<3>on the bottom screen.<2>",
		"The Djinn are asleep<3>on this floor. You must<3>fight without them.<2>",
		"There is no Psynergy<3>on this floor!<2>",
		"These foes are hard<3>as steel. Weapons will not<3>hurt them.<2>",
		"These foes are very fast.<3>Be careful!<2>",
		"There is poison in the air.<3>You will all be poisoned!<2>",
		"These foes carry a lot<3>of shards, but they<3>are strong.<2>",
		"These foes only fear<3>the power of Venus.<2>",
		"These foes only fear<3>the power of Mercury.<2>",
		"These foes only fear<3>the power of Mars.<2>",
		"These foes only fear<3>the power of Jupiter.<2>",
		"You have now won<3><16> days in a row!<2>",
		"You won the<3>challenge!<2>",
		"You lost the challenge...<3>But you can try again<3>as often as you like!<2>",
	}, {
		"¡Tras la reja había<3>un cofre con<3><16> fragmentos!<2>",
		"Habéis encontrado una<3>fuente en el camino.<3>¡Todos estáis curados!<2>",
		"Hoy ha venido un mercader.<3>¡Mira en la tienda, tiene<3>objetos raros!<2>",
		"¡Pero la torre no acaba<3>aquí! Los enemigos de arriba<3>son cada vez más fuertes.<2>",
		"Elige tu recompensa<3>en la pantalla de abajo.<2>",
		"Los Djinn duermen en este<3>piso. Tendrás que luchar<3>sin ellos.<2>",
		"¡En este piso no hay<3>Psinergia!<2>",
		"Estos enemigos son duros<3>como el acero. Las armas<3>no les hacen nada.<2>",
		"Estos enemigos son muy<3>rápidos. ¡Ten cuidado!<2>",
		"Hay veneno en el aire.<3>¡Todos acabaréis<3>envenenados!<2>",
		"Estos enemigos llevan<3>muchos fragmentos, pero<3>son fuertes.<2>",
		"Estos enemigos solo temen<3>el poder de Venus.<2>",
		"Estos enemigos solo temen<3>el poder de Mercurio.<2>",
		"Estos enemigos solo temen<3>el poder de Marte.<2>",
		"Estos enemigos solo temen<3>el poder de Júpiter.<2>",
		"¡Ya son <16> días seguidos<3>superando el reto!<2>",
		"¡Has superado<3>el reto!<2>",
		"Has perdido el reto...<3>¡Pero puedes repetirlo<3>las veces que quieras!<2>",
	},
};
#define PRICES 10
#define BANKS 3
static const struct {
	uint16_t message;
	const char* text;
} prices[2][PRICES] = {
	{ { 4661, "Shards" }, { 4663, "Your Shards:" },
		{ 4789, "How about <16> shards<3>for this <14><1>?<1e>" }, { 4790, "What rare stuff! How<3>about <16> shards?<1e>" },
		{ 4791, "That comes to <16> shards.<3>Does that sound good?<1e>" }, { 4792, "Your <14><1><3>is damaged,<1>so how about<3><16> shards?<1e>" },
		{ 4793, "How about <16> shards<3>for this <14><1>?<1e>" }, { 4794, "Good! Here are your<3>shards.<1>" },
		{ 4796, "Here are your shards.<1>" }, { 4805, "It's <16> shards to repair<3>this <14><1>, OK?<1e>" } },
	{ { 5128, "Frag." }, { 5130, "Tus fragm.:" },
		{ 5256, "¿Quieres <16> fragmento<d><3>por <14><2>?<1e>" }, { 5257, "¡Qué objeto tan raro! ¿Te<3>parece bien <16> fragmento<d>?<1e>" },
		{ 5258, "Eso vale <16> fragmento<d>.<3>¿Te parece justo?<1e>" }, { 5259, "<14><2><3>con desperfectos...<1>¿Te parece bien<3><16> fragmento<d>?<1e>" },
		{ 5260, "¿Quieres <16> fragmento<d><3>por <14><2>?<1e>" }, { 5261, "De acuerdo, aquí<3>tienes tus fragmentos.<1>" },
		{ 5263, "Toma estos fragmentos.<1>" }, { 5272, "Reparar <14><2><3>te costará <16> fragmento<d>.<1>¿Estás de acuerdo?<1e>" } },
};

/* El nombre de la sala: «Link Lobby» y «Vestíbulo» */
static const struct GsTextChange signs[2] = { { 3756, "Tower of Weyard" }, { 4217, "Torre de Weyard" } };

static uint8_t* cart = NULL;
static int region;
static struct {
	uint32_t at;
	uint8_t theirs[8];
	uint8_t ours[8];
} banks[BANKS];
static bool opened = false;

/* Al entrar en una sala, quien camina se pone en la pose 9. El juego solo la hizo para Isaac, Felix y Jenna:
 * Garet e Ivan la tienen vacia, Mia pide un dibujo que no existe y lo cuelga, Sheba esta tumbada y Piers
 * asiente sin parar. Aqui se les pone la 1, de pie y parpadeando. Igual en los dos idiomas. */
#define POSE_IDLE 1
#define POSE_ENTER 9
static const struct {
	uint32_t table;
	uint32_t enter; /* la suya */
} poses[] = {
	{ 0x303894, 0x08311F92 }, /* Garet */
	{ 0x303910, 0x0831205C }, /* Ivan */
	{ 0x303994, 0x083120F8 }, /* Mia */
	{ 0x303B58, 0x083124B2 }, /* Sheba */
	{ 0x303BD4, 0x0831255A }, /* Piers */
};
#define POSES (int) (sizeof(poses) / sizeof(*poses))

/* La recepcionista usa los dibujos del que va delante en la lista, si esta: solo pasa si camina Piers,
 * y saldrian los dos iguales. Es el «movs r3, #1» con el que se mira si lo pide. */
static const uint32_t sharing[2] = { 0x0CA82A, 0x0D382A };
#define THUMB_SHARE 0x2301
#define THUMB_ALONE 0x2300

static uint16_t _u16(const uint8_t* p) {
	return p[0] | (p[1] << 8);
}

static uint32_t _u32(const uint8_t* p) {
	return _u16(p) | ((uint32_t) _u16(p + 2) << 16);
}

static void _put16(uint8_t* p, int value) {
	p[0] = value;
	p[1] = value >> 8;
}

static void _put32(uint8_t* p, uint32_t value) {
	_put16(p, value);
	_put16(p + 2, value >> 16);
}

/* De UTF-8 y <codigos> a los bytes del juego */
static void _spell(const char* from, char* to, size_t size) {
	char* end = to + size - 1;
	while (*from && to < end) {
		if (*from == '<') {
			char* next;
			*to++ = strtol(from + 1, &next, 16);
			from = next + 1;
		} else if ((*from & 0xE0) == 0xC0) {
			*to++ = (from[0] & 3) << 6 | (from[1] & 0x3F);
			from += 2;
		} else {
			*to++ = *from++;
		}
	}
	*to = '\0';
}

static uint32_t _writeBank(int which, uint32_t to, const struct GsTextChange* changes, int count) {
	banks[which].at = gsTextBank(changes[0].message);
	memcpy(banks[which].theirs, &cart[banks[which].at], 8);
	size_t used = gsTextReplace(cart, to, TABLE - to, changes, count);
	memcpy(banks[which].ours, &cart[banks[which].at], 8);
	memcpy(&cart[banks[which].at], banks[which].theirs, 8);
	return used ? to + ((used + 3) & ~3) : 0;
}

static bool _writeTexts(void) {
	static char spelled[PRICES + MORE][256];
	struct GsTextChange changes[PRICES + MORE];
	int i, j;
	_Static_assert(LINES <= PRICES + MORE, "no caben los dialogos");
	for (i = 0; i < LINES; ++i) {
		_spell(lines[region][i], spelled[i], sizeof(spelled[i]));
		changes[i] = (struct GsTextChange) { firstLine[region] + i, spelled[i] };
	}
	uint32_t at = _writeBank(0, TEXTS_AT, changes, LINES);
	for (i = 0; i < PRICES && prices[region][i].text; ++i) {
		_spell(prices[region][i].text, spelled[i], sizeof(spelled[i]));
		changes[i] = (struct GsTextChange) { prices[region][i].message, spelled[i] };
	}
	for (j = 0; j < MORE; ++j, ++i) {
		_spell(more[region][j], spelled[i], sizeof(spelled[i]));
		changes[i] = (struct GsTextChange) { firstMore[region] + j, spelled[i] };
	}
	at = at ? _writeBank(1, at, changes, i) : 0;
	return at && _writeBank(2, at, &signs[region], 1);
}

static bool _writeTable(void) {
	uint32_t shop = 0x108000 + moved[region][SHOP] + SHOP_RUN; /* la tienda entera del juego */
	uint8_t* to = &cart[TABLE];
	int i;
	for (i = 0; i < ROUTINES; ++i, to += 4) {
		uint32_t at = routines[i].address + moved[region][routines[i].part];
		/* ldr r4, [pc]; bx r4 */
		if (_u32(&cart[at]) != 0x47204C00) {
			return false;
		}
		_put32(to, ROM_BASE + at + 1);
	}
	_put32(to, ROM_BASE + shop + 1);
	_put16(to + 4, firstLine[region]);
	_put16(to + 6, firstMore[region]);
	return true;
}

bool gsHubLoadGame(uint8_t* rom, size_t romSize, int where) {
	if (cart == rom && romSize > SCRIPTS + sizeof(scripts) && !memcmp(&rom[SCRIPTS], scripts, sizeof(scripts))) {
		return true; /* de vuelta de la pausa */
	}
	opened = false;
	region = where;
	cart = rom;
	if (_u16(&rom[shopRows[region]]) || _u16(&rom[shopRows[region] + SHOP_ROW]) != 1 || _u16(&rom[0x108000 + moved[region][SHOP] + SHOP_RUN]) >> 8 != 0xB5 || _u16(&rom[0x108000 + moved[region][SHOP] + shopTicket[region]]) != THUMB_PUSH || !_writeTexts() || !_writeTable()) {
		cart = NULL;
		return false;
	}
	memcpy(&rom[SCRIPTS], scripts, sizeof(scripts));
	return true;
}

void gsHubOpen(bool open) {
	int i;
	if (!cart || open == opened) {
		return;
	}
	opened = open;
	for (i = 0; i < BANKS; ++i) {
		memcpy(&cart[banks[i].at], open ? banks[i].ours : banks[i].theirs, 8);
	}
	for (i = 0; i < POSES; ++i) {
		uint8_t* enter = &cart[poses[i].table + POSE_ENTER * 4];
		uint32_t idle = _u32(&cart[poses[i].table + POSE_IDLE * 4]);
		if (_u32(enter) == (open ? poses[i].enter : idle)) {
			_put32(enter, open ? idle : poses[i].enter);
		}
	}
	if (_u16(&cart[sharing[region]]) == (open ? THUMB_SHARE : THUMB_ALONE)) {
		_put16(&cart[sharing[region]], open ? THUMB_ALONE : THUMB_SHARE);
	}
	/* Los billetes de juego que regala el tendero aqui no sirven */
	_put16(&cart[0x108000 + moved[region][SHOP] + shopTicket[region]], open ? THUMB_RETURN : THUMB_PUSH);
	if (!open) {
		gsHubStock(NULL, 0);
	}
}

void gsHubStock(const uint16_t* items, int count) {
	uint8_t* row = &cart[shopRows[region]];
	int i;
	memset(row, 0, SHOP_ROW);
	for (i = 0; i < count && i < SHOP_ROW / 2; ++i) {
		_put16(&row[i * 2], items[i]);
	}
}

bool gsHubPrepare(uint8_t* ram, const struct GsHubFacts* facts) {
	uint8_t* rows = &ram[CUES + cuesMoved[region]];
	uint8_t* mail = &ram[MAIL];
	uint32_t first = _u32(&rows[CUE_ATTENDANT * CUE_SIZE + CUE_OFF_VALUE]);
	uint32_t ours = _u32(&cart[SCRIPTS + SCRIPT_ATTENDANT * 4]);
	int i;
	mail[MAIL_BOSS] = facts->boss;
	mail[MAIL_ENOUGH] = facts->hurt ? facts->enough : 2;
	_put16(&mail[MAIL_FLOOR], facts->floor);
	_put16(&mail[MAIL_LEVEL], facts->level);
	_put16(&mail[MAIL_PRICE], facts->price);
	_put16(&mail[MAIL_BEST], facts->best);
	_put16(&mail[MAIL_REWARD], facts->reward);
	_put16(&mail[MAIL_START], facts->start);
	mail[MAIL_RULE] = facts->rule;
	mail[MAIL_CHOICE] = facts->choice;
	if (first == ours) {
		return true;
	}
	if (first != attendants[region]) {
		return false;
	}
	for (i = 0; i < (int) (sizeof(cast) / sizeof(*cast)); ++i) {
		_put32(&rows[cast[i].row * CUE_SIZE + CUE_OFF_VALUE], cast[i].script < 0 ? firstLine[region] + cast[i].text : _u32(&cart[SCRIPTS + cast[i].script * 4]));
	}
	return true;
}

bool gsHubWanted(const uint8_t* ram) {
	return ram[MAIL + MAIL_WANT];
}

enum GsHubWant gsHubWant(uint8_t* ram) {
	enum GsHubWant want = ram[MAIL + MAIL_WANT];
	ram[MAIL + MAIL_WANT] = HUB_WANT_NOTHING;
	return want;
}

void gsHubTell(uint8_t* ram, enum GsHubNews news, const struct GsHubGain* gains, int count) {
	uint8_t* mail = &ram[MAIL];
	int i;
	mail[MAIL_NEWS] = news;
	memset(&mail[MAIL_GAINS], 0, GS_HUB_GAINS * 4);
	for (i = 0; i < count && i < GS_HUB_GAINS; ++i) {
		mail[MAIL_GAINS + i * 4] = gains[i].kind;
		mail[MAIL_GAINS + i * 4 + 1] = gains[i].who;
		_put16(&mail[MAIL_GAINS + i * 4 + 2], gains[i].value);
	}
}
