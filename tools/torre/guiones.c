/* Lo que hacen los personajes del recibidor de la Torre de Weyard, para el procesador de la GBA.
 *
 * guiones.py lo compila y deja los bytes en gs-towerscripts.h. Todo se hace con las rutinas del propio
 * juego, por la tabla que rellena gs-towerhub.c segun el idioma (que no conservan r4: ver guiones.py). Lo que se pide sale por el buzon.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned u32;

/* Quien camina: Felix, pero hasta que se une al grupo es otra persona */
#define LEADER_SPRITE (*(volatile int*) (0x02000420 + 0x34))
#define ATTENDANT 8
#define MARK_X 216
#define GATE 5
#define YES 0
/* Lo que se puede nombrar en una frase, uno de cada clase */
enum { NAME = 1, ITEM = 2, ABILITY = 4, NUMBER = 5 };
#define GAINS 9
#define NOBODY_HURT 2

/* El mismo orden que en gs-towerhub.c */
struct Table {
	void (*wait)(int frames);
	void (*gateRun)(int animation);
	void (*gateStop)(int animation);
	void (*forget)(void);
	void (*number)(int value, int kind);
	void (*start)(void);
	void (*end)(void);
	void (*endPsynergy)(int);
	void (*face)(int who, int whom, int);
	void (*message)(int id);
	void (*say)(int who, int);
	int (*yesNo)(int who, int);
	void (*speed)(int who, int speed, int acceleration);
	void (*walk)(int who, int x, int z);
	void (*walked)(int who);
	void (*after)(int scene, int entrance);
	void (*fall)(int scene, int entrance);
	void* (*actor)(int who);
	void* (*portrait)(int who, int, int, int);
	void* (*window)(int x, int y, int w, int h, int flags);
	void (*closeWindow)(void* window, int);
	void* (*sprite)(int icon, u32 size, void* window, int x, int y, int);
	void (*closePortrait)(int who);
	int (*shopRun)(int row, int who);
	u16 texts; /* el primero de los nuestros */
	u16 more; /* y del segundo grupo */
};
#define T ((const struct Table*) 0x08FB7E00)

struct Mail {
	u8 want;
	u8 boss;
	u16 floor;
	u16 level;
	u16 price;
	u16 best;
	u16 reward;
	u8 news;
	u8 enough; /* para curarse */
	u16 start;
	struct Gain {
		u8 kind;
		u8 who;
		u16 value;
	} gains[GAINS];
	u8 rule;
	u8 choice; /* falta elegir la recompensa del jefe */
};
#define MAIL ((volatile struct Mail*) 0x020003A8)

enum { WANT_NOTHING, WANT_CLIMB, WANT_LEAVE, WANT_HEAL };
enum { GAIN_NOTHING, GAIN_ITEM, GAIN_DJINNI, GAIN_SUMMON, GAIN_POWER, GAIN_PLACE, GAIN_CHEST };
enum { NEWS_NOTHING, NEWS_WON, NEWS_LOST, NEWS_TOP, NEWS_AGAIN, NEWS_DAILY_WON, NEWS_DAILY_LOST };
enum {
	TEXT_WELCOME, TEXT_FLOOR, TEXT_BOSS, TEXT_LUCK, TEXT_WON, TEXT_LOST, TEXT_TOP, TEXT_LEAVE, TEXT_HEAL, TEXT_POOR, TEXT_HEALED,
	TEXT_BEST,
	TEXT_LEVEL = 18, TEXT_SHARDS, TEXT_GAINS,
};
/* Los del segundo grupo: primero lo que se cuenta desde GAIN_CHEST */
enum { MORE_CHOICE = 4, MORE_RULES, MORE_STREAK = 15, MORE_DAILY };

static void _begin(void) {
	T->start();
	T->endPsynergy(0);
}

static void _sayMore(int who, int text) {
	T->message(T->more + text);
	T->say(who, 0);
}

static void _say(int who, int text) {
	T->message(T->texts + text);
	T->say(who, 0);
}

/* Cada frase admite un solo numero */
static void _number(int value) {
	T->forget();
	T->number(value, NUMBER);
}

static int _ask(int who, int text) {
	_say(who, text);
	return T->yesNo(LEADER_SPRITE, 0) == YES;
}

static void _look(void) {
	T->face(ATTENDANT, LEADER_SPRITE, 0);
}

static void _go(int z) {
	T->speed(LEADER_SPRITE, 0x10000, 0x8000);
	T->walk(LEADER_SPRITE, MARK_X, z);
	T->walked(LEADER_SPRITE);
}

int attendant(int who) {
	_begin();
	_look();
	_number(MAIL->floor);
	_say(who, TEXT_WELCOME);
	_number(MAIL->level);
	_say(who, TEXT_LEVEL);
	T->end();
	return 0;
}

/* Al pisar el circulo de delante de la reja */
int climb(void) {
	_begin();
	_look();
	if (MAIL->choice) {
		_sayMore(ATTENDANT, MORE_CHOICE);
		_go(284);
		T->end();
		return 0;
	}
	if (MAIL->rule) {
		_sayMore(ATTENDANT, MORE_RULES - 1 + MAIL->rule);
	}
	_number(MAIL->floor);
	if (_ask(ATTENDANT, MAIL->boss ? TEXT_BOSS : TEXT_FLOOR)) {
		_say(ATTENDANT, TEXT_LUCK);
		/* Desde aqui la torre ya no deja pasar los botones: si no, un A de mas abriria el menu */
		MAIL->want = WANT_CLIMB;
		T->gateRun(GATE);
		T->wait(8);
		T->gateStop(GATE);
		_go(184);
		_go(168);
		T->after(312, 0);
		T->fall(312, 0);
	}
	T->end();
	return 0;
}

/* Cuentan como ha ido, al volver de un piso */
int report(void) {
	int news = MAIL->news;
	*(volatile u16*) (*(u32*) 0x0300006C + 362) = 0;
	if (!news) {
		return 0;
	}
	MAIL->news = NEWS_NOTHING;
	_begin();
	_look();
	int i;
	if (news >= NEWS_DAILY_WON) {
		_sayMore(ATTENDANT, MORE_DAILY + news - NEWS_DAILY_WON);
	} else {
		_number(news == NEWS_WON ? MAIL->floor - 1 : news == NEWS_AGAIN ? 999 : MAIL->floor);
		_say(ATTENDANT, news == NEWS_WON || news == NEWS_AGAIN ? TEXT_WON : news == NEWS_LOST ? TEXT_LOST : TEXT_TOP);
	}
	if (news != NEWS_LOST && news != NEWS_DAILY_LOST) {
		_number(MAIL->reward);
		_say(ATTENDANT, TEXT_SHARDS);
	}
	for (i = 0; i < GAINS && MAIL->gains[i].kind; ++i) {
		int kind = MAIL->gains[i].kind;
		T->forget();
		if (kind >= GAIN_CHEST) {
			T->number(MAIL->gains[i].value, NUMBER);
			_sayMore(ATTENDANT, kind - GAIN_CHEST);
			continue;
		}
		if (kind != GAIN_SUMMON && kind != GAIN_PLACE) {
			T->number(MAIL->gains[i].who, NAME);
		}
		T->number(MAIL->gains[i].value, kind == GAIN_ITEM ? ITEM : kind == GAIN_PLACE ? NUMBER : ABILITY);
		_say(ATTENDANT, TEXT_GAINS - 1 + kind);
	}
	T->end();
	return 0;
}

int leave(void) {
	_begin();
	_look();
	_number(MAIL->start);
	if (_ask(ATTENDANT, TEXT_LEAVE)) {
		MAIL->want = WANT_LEAVE;
	} else {
		_go(284);
	}
	T->end();
	return 0;
}

int healer(int who) {
	_begin();
	_number(MAIL->price);
	if (MAIL->enough == NOBODY_HURT) {
		_say(who, TEXT_LUCK);
	} else if (!MAIL->enough) {
		_say(who, TEXT_POOR);
	} else if (_ask(who, TEXT_HEAL)) {
		_say(who, TEXT_HEALED);
		MAIL->want = WANT_HEAL;
	}
	T->closePortrait(who);
	T->end();
	return 0;
}

int elder(int who) {
	_begin();
	_number(MAIL->best);
	_say(who, TEXT_BEST);
	T->end();
	return 0;
}

/* La del juego, entera: la fila 0 la rellena la torre con lo de cada tramo */
int shop(int who) {
	_begin();
	T->shopRun(0, who);
	T->end();
	return 0;
}

__attribute__((section(".first"), used)) int (*const entries[])() = {
	(int (*)()) attendant, (int (*)()) climb, (int (*)()) report, (int (*)()) leave, (int (*)()) healer, (int (*)()) elder, (int (*)()) shop,
};
