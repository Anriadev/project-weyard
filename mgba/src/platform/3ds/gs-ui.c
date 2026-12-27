/* Aspecto comun de la interfaz de GoldenSun3DS: ventanas, botones, iconos y textos.
 *
 * Todo sale de una sola textura, para no cambiar de una a otra al dibujar: un cuadro blanco para
 * los rectangulos, las piezas dibujadas aqui y lo que se lee de la ROM.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include "gs-ui.h"

#include "gs-lang.h"

#include "ctr-gpu.h"
#include "gs-faces.h"

#include <mgba-util/string.h>

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define SIDE 512

/* Reparto de la textura */
#define ICONS_ROW 32
#define SPELLS_AT 370 /* detras de los objetos del segundo juego */
#define ICONS_MAX 672
/* Los objetos inventados de la torre, en otra textura */
#define GEAR_SIDE 256
#define GEAR_ROW 16
#define GEAR_MAX 256
#define ICONS_ALL (ICONS_MAX + GEAR_MAX)
#define COMMANDS_Y 338
#define SMALL_Y 364
#define SMALL_H 12
#define SMALL_TOP 3 /* filas de encima para las tildes */
#define SMALL_COUNT 112
#define LARGE_Y 402
#define LARGE_COUNT 110
#define PIECES_Y 468
#define FACES_Y 480 /* 8 retratos de 32 x 32 desde aqui */

/* Los iconos de menu que ya no caben en su fila van junto a los retratos */
#define COMMANDS_FIT 13
#define COMMAND_U(I) ((I) < COMMANDS_FIT ? (I) * GS_COMMAND_SIDE : 256 + ((I) - COMMANDS_FIT) * GS_COMMAND_SIDE)
#define COMMAND_V(I) ((I) < COMMANDS_FIT ? COMMANDS_Y : FACES_Y)

/* Los enemigos, en otra textura: dos columnas de ocho */
#define ENEMIES_W 256
#define ENEMIES_H 512

/* Piezas propias */
#define WHITE_X 0
#define ORB_SIDE 10
#define ORB_X(E, K) (10 + ((K) == ORB_NONE ? 8 : (K) * 4 + (E)) * 11)
#define EQUIPPED_X 112
#define DRAWN_SIDE 17
#define HEAD_X(I) (313 + (I) * (GS_HEAD_SIDE + 1))
#define GEM_X HEAD_X(2)
#define ARROW_X(R) (150 + (R) * 10)

static C3D_Tex atlas;
static bool ready = false;
static bool skinned = false;
static bool gemKnown = false;
static C3D_Tex gear;
static bool gearReady = false;
static u32 iconKnown[(ICONS_ALL + 31) / 32];
static u8 faceKnown;
static C3D_Tex enemies;
static bool enemiesReady = false;
static struct {
	int enemy; /* -1: libre */
	unsigned used; /* cuando se dibujo por ultima vez */
	bool known;
	u8 left, top, w, h; /* lo que ocupa de verdad */
} slots[GS_UI_ENEMIES];
static unsigned ticks;
static u8 smallWidth[SMALL_COUNT];
static u8 largeWidth[LARGE_COUNT];

/* Letras que no estan en la pequeña: se componen con otra y una tilde */
static const struct {
	u16 code;
	u8 base;
	char mark; /* ' aguda, : dieresis, ~ de la ñ, r media vuelta */
} marked[SMALL_COUNT - GS_SMALL_COUNT] = {
	{ 0xE1, 'a', '\'' }, { 0xE9, 'e', '\'' }, { 0xED, 'i', '\'' }, { 0xF3, 'o', '\'' }, { 0xFA, 'u', '\'' },
	{ 0xF1, 'n', '~' }, { 0xFC, 'u', ':' }, { 0xC1, 'A', '\'' }, { 0xC9, 'E', '\'' }, { 0xCD, 'I', '\'' },
	{ 0xD3, 'O', '\'' }, { 0xDA, 'U', '\'' }, { 0xD1, 'N', '~' }, { 0xBF, '?', 'r' }, { 0xA1, '!', 'r' },
};

static const enum GsCommand commands[] = { CMD_STATUS, CMD_DJINN, CMD_ITEM, CMD_ROUTE, CMD_SAVE, CMD_CONTINUE, CMD_FAST, CMD_PSYNERGY, CMD_SCREEN,
	CMD_GUIDE, CMD_MONSTER, CMD_SUMMON, CMD_FIGHT,
	CMD_COINS, CMD_LEAVE };
#define COMMAND_COUNT (sizeof(commands) / sizeof(*commands))

void gsUiTexel(C3D_Tex* tex, int x, int y, u16 color) {
	/* Las texturas se guardan por cuadros de 8 x 8 y de abajo arriba */
	static const u8 morton[8] = { 0, 1, 4, 5, 16, 17, 20, 21 };
	y = tex->height - 1 - y;
	int at = ((y >> 3) * (tex->width >> 3) + (x >> 3)) * 64 + morton[x & 7] + morton[y & 7] * 2;
	((u16*) tex->data)[at] = color;
}

static u16 _rgb(int r, int g, int b) {
	return ((r >> 3) << 11) | ((g >> 3) << 6) | ((b >> 3) << 1) | 1;
}

/* Dibujos propios: . nada, # borde, a b c d de oscuro a claro */
static void _piece(int x, int y, const char* const* rows, int count, const u16 colors[5]) {
	int i, j;
	for (j = 0; j < count; ++j) {
		for (i = 0; rows[j][i]; ++i) {
			char c = rows[j][i];
			if (c != '.') {
				gsUiTexel(&atlas, x + i, PIECES_Y + y + j, colors[c == '#' ? 0 : c - 'a' + 1]);
			}
		}
	}
}

static void _pieces(void) {
	static const char* const full[ORB_SIDE] = {
		"..######..", ".#abbbba#.", "#abccccba#", "#bcddccbb#", "#bcddccbb#",
		"#bcccccbb#", "#bbcccbba#", "#abbbbbaa#", ".#aabbaa#.", "..######..",
	};
	static const char* const ring[ORB_SIDE] = {
		"..######..", ".#bccccb#.", "#bc####cb#", "#c##..##c#", "#c#....#c#",
		"#c#....#c#", "#b##..##b#", "#ab####ba#", ".#abbbba#.", "..######..",
	};
	static const char* const none[ORB_SIDE] = {
		"..........", "..........", "..........", "....##....", "...#aa#...",
		"...#aa#...", "....##....", "..........", "..........", "..........",
	};
	static const char* const equipped[8] = {
		"#######", "#ddddd#", "#d#####", "#dddd#.", "#d#####", "#ddddd#", "#######", ".......",
	};
	/* Isaac y Felix para el mapa, por si la ROM no es una conocida y no se puede usar su muñeco: # borde, y h l pelo, d s piel, e ojos */
	static const char* const heads[2][DRAWN_SIDE] = {
		{
			".....#..#..#.....",
			"....#l##l##l#....",
			".##.#lllhlll#.##.",
			".#l##lllllll##h#.",
			"..#lllllllllhh#..",
			".##lllhlllhlhh##.",
			"#lllllhlllhlhhhh#",
			".#hllhhlhlhhhhy#.",
			"..#hlhshhhshhy#..",
			".#hhhsshshssyyy#.",
			".#yhsssssssssyy#.",
			"..#ysesssssesy#..",
			"..#ysesssssesy#..",
			"...#sssssssss#...",
			"....#dsssssd#....",
			".....#######.....",
			".................",
		},
		{
			"......#..#.#.....",
			"...##h#hh#h##....",
			"..#hhlhhlhhhh#...",
			".#hhllhllhhhhh#..",
			".#hllhhlhhlhhhy#.",
			"#hhlhhllhhhlhhy#.",
			"#hhlhhlhhyhhhhyy#",
			"#hhhyhhysyhyhhhy#",
			".#hhshysssyshhy#.",
			".#hyshssssssyhy#.",
			"#hhysyysssyysyhy#",
			"#hhysesssssesyhy#",
			".#hysesssssesyy#.",
			".#hhssssssssdhy#.",
			"#hhy#dsssssd#yhy#",
			"#hy#.#######.#hy#",
			".##...........##.",
		},
	};
	static const char* const left[9] = {
		"....##.", "...#d#.", "..#dd#.", ".#dcc#.", "#dccc#.", ".#bcc#.", "..#bb#.", "...#b#.", "....##.",
	};
	static const char* const right[9] = {
		".##....", ".#d#...", ".#dd#..", ".#ccd#.", ".#cccd#", ".#ccb#.", ".#bb#..", ".#b#...", ".##....",
	};
	/* Venus, Mercurio, Marte y Jupiter */
	const u16 orbs[4][5] = {
		{ _rgb(64, 24, 0), _rgb(184, 96, 0), _rgb(240, 160, 16), _rgb(255, 208, 64), _rgb(255, 255, 208) },
		{ _rgb(0, 16, 80), _rgb(16, 72, 192), _rgb(40, 128, 248), _rgb(104, 192, 255), _rgb(240, 255, 255) },
		{ _rgb(72, 0, 0), _rgb(168, 16, 8), _rgb(232, 48, 24), _rgb(255, 120, 72), _rgb(255, 240, 216) },
		{ _rgb(48, 0, 80), _rgb(120, 32, 176), _rgb(176, 72, 232), _rgb(216, 144, 255), _rgb(255, 240, 255) },
	};
	const u16 dark[5] = { _rgb(0, 56, 72), _rgb(0, 40, 56), 0, 0, 0 };
	const u16 green[5] = { _rgb(0, 24, 0), 0, 0, 0, _rgb(96, 255, 64) };
	static const char inks[] = "#yhldse";
	const u16 tones[2][7] = {
		{ _rgb(40, 16, 0), _rgb(200, 128, 16), _rgb(240, 184, 40), _rgb(255, 232, 96), _rgb(224, 160, 112), _rgb(255, 216, 168), _rgb(32, 56, 120) },
		{ _rgb(40, 16, 8), _rgb(88, 48, 24), _rgb(136, 80, 40), _rgb(184, 120, 64), _rgb(224, 160, 112), _rgb(255, 216, 168), _rgb(56, 32, 16) },
	};
	const u16 white[5] = { _rgb(0, 24, 40), 0, _rgb(168, 176, 184), _rgb(224, 232, 240), _rgb(255, 255, 255) };
	int i, j;
	for (i = 0; i < 64; ++i) {
		gsUiTexel(&atlas, WHITE_X + (i & 7), PIECES_Y + (i >> 3), 0xFFFF);
	}
	for (i = 0; i < 4; ++i) {
		_piece(ORB_X(i, ORB_FULL), 0, full, ORB_SIDE, orbs[i]);
		_piece(ORB_X(i, ORB_RING), 0, ring, ORB_SIDE, orbs[i]);
	}
	_piece(ORB_X(0, ORB_NONE), 0, none, ORB_SIDE, dark);
	_piece(EQUIPPED_X, 0, equipped, 8, green);
	for (i = 0; i < 2; ++i) {
		/* Son mas altas que las demas piezas: van en el hueco de los iconos de menu */
		for (j = 0; j < DRAWN_SIDE; ++j) {
			int x;
			for (x = 0; x < DRAWN_SIDE; ++x) {
				char c = heads[i][j][x];
				if (c != '.') {
					gsUiTexel(&atlas, HEAD_X(i) + x + 1, COMMANDS_Y + j + 1, tones[i][strchr(inks, c) - inks]);
				}
			}
		}
	}
	_piece(ARROW_X(0), 0, left, 9, white);
	_piece(ARROW_X(1), 0, right, 9, white);
}

static void _forgetEnemies(void) {
	int i;
	for (i = 0; i < GS_UI_ENEMIES; ++i) {
		slots[i].enemy = -1;
		slots[i].used = 0;
	}
}

bool gsUiInit(void) {
	if (!C3D_TexInit(&atlas, SIDE, SIDE, GPU_RGBA5551)) {
		return false;
	}
	/* Solo se mezclan los puntos de lo que se encoge: los retratos pequeños */
	C3D_TexSetFilter(&atlas, GPU_NEAREST, GPU_LINEAR);
	memset(atlas.data, 0, atlas.size);
	_pieces();
	C3D_TexFlush(&atlas);
	skinned = false;
	faceKnown = 0;
	_forgetEnemies();
	ready = true;
	return true;
}

void gsUiDeinit(void) {
	if (ready) {
		C3D_TexDelete(&atlas);
		if (gearReady) {
			C3D_TexDelete(&gear);
			gearReady = false;
		}
		if (enemiesReady) {
			C3D_TexDelete(&enemies);
			enemiesReady = false;
		}
		ready = false;
		skinned = false;
	}
}

struct Corner {
	int x, y;
};

static void _put(void* context, int x, int y, uint16_t color) {
	const struct Corner* corner = context;
	gsUiTexel(&atlas, corner->x + x, corner->y + y, color);
}

static void _wipe(int x, int y, int w, int h) {
	int i, j;
	for (j = y; j < y + h; ++j) {
		for (i = x; i < x + w; ++i) {
			gsUiTexel(&atlas, i, j, 0);
		}
	}
}

/* Letra blanca y su sombra un punto mas abajo y a la derecha */
static void _glyph(int x, int y, const u16* rows, int count, int w) {
	const u16 shadow = _rgb(0, 24, 40);
	int i, j;
	for (j = 0; j < count; ++j) {
		for (i = 0; i < w; ++i) {
			bool on = rows[j] & (1 << i);
			bool under = j && i && (rows[j - 1] & (1 << (i - 1)));
			gsUiTexel(&atlas, x + i, y + j, on ? 0xFFFF : under ? shadow : 0);
		}
	}
}

static void _loadSmall(const u8* rom, int game) {
	int i, j, x;
	for (i = 0; i < SMALL_COUNT; ++i) {
		u8 tile[8];
		u16 rows[SMALL_H] = { 0 };
		char mark = i < GS_SMALL_COUNT ? 0 : marked[i - GS_SMALL_COUNT].mark;
		int code = i < GS_SMALL_COUNT ? ' ' + i : marked[i - GS_SMALL_COUNT].base;
		if (!code) {
			continue;
		}
		gsSkinSmall(rom, game, code - ' ', tile);
		if (code == 0x7F) {
			memset(tile, 0, sizeof(tile));
		}
		int all = 0;
		for (j = 0; j < 8; ++j) {
			all |= tile[j];
		}
		/* Sin margen a la izquierda, para que cada letra ocupe solo lo suyo */
		int first = 0;
		while (all && !(all & (1 << first))) {
			++first;
		}
		int w = 0;
		while (all >> (first + w)) {
			++w;
		}
		for (j = 0; j < 8; ++j) {
			rows[SMALL_TOP + j] = tile[j] >> first;
		}
		if (mark == 'r') {
			u16 turned[SMALL_H] = { 0 };
			for (j = 0; j < 7; ++j) {
				for (x = 0; x < w; ++x) {
					if (rows[SMALL_TOP + j] & (1 << x)) {
						/* Baja un punto, como en la letra de los dialogos */
						turned[SMALL_TOP + 7 - j] |= 1 << (w - 1 - x);
					}
				}
			}
			memcpy(rows, turned, sizeof(rows));
		} else if (mark) {
			int top = SMALL_TOP;
			if (code == 'i') {
				rows[SMALL_TOP] = rows[SMALL_TOP + 1] = 0;
			}
			while (!rows[top]) {
				++top;
			}
			int middle = (w - 1) / 2;
			if (mark == '\'') {
				rows[top - 3] |= 2 << middle;
				rows[top - 2] |= 1 << middle;
				if (w < middle + 2) {
					w = middle + 2;
				}
			} else if (mark == ':') {
				rows[top - 2] |= 1 | (1 << (w - 1));
			} else {
				rows[top - 3] |= (2 | 16) & ((1 << w) - 1);
				rows[top - 2] |= (1 | 4 | 8) & ((1 << w) - 1);
			}
		}
		smallWidth[i] = code == ' ' ? 4 : w + 1;
		if (code >= '0' && code <= '9') {
			/* Las cifras, todas iguales, para que las columnas queden rectas */
			smallWidth[i] = 7;
			for (j = 0; j < SMALL_H; ++j) {
				rows[j] <<= (6 - w) / 2;
			}
		}
		_glyph((i & 63) * 8, SMALL_Y + (i >> 6) * SMALL_H, rows, SMALL_H, 8);
	}
}

static int _largeIndex(u32 code) {
	if (code >= ' ' && code < 0x7F) {
		return code - ' ';
	}
	int i;
	for (i = 0; i < LARGE_COUNT - 95 && i < SMALL_COUNT - GS_SMALL_COUNT; ++i) {
		if (marked[i].code == code) {
			return 95 + i;
		}
	}
	return -1;
}

static void _loadLarge(const u8* rom, int game) {
	int i, j, x;
	for (i = 0; i < LARGE_COUNT; ++i) {
		int code = i < 95 ? ' ' + i : marked[i - 95].code;
		u16 wide[GS_LARGE_ROWS];
		u16 rows[16] = { 0 };
		int w = gsSkinLarge(rom, game, code, wide);
		for (j = 0; j < GS_LARGE_ROWS; ++j) {
			for (x = 0; x < 16; ++x) {
				if (wide[j] & (0x8000 >> x)) {
					rows[j] |= 1 << x;
				}
			}
		}
		largeWidth[i] = w;
		_glyph((i & 31) * 16, LARGE_Y + (i >> 5) * 16, rows, 16, 16);
	}
}

static void _putGear(void* context, int x, int y, u16 color) {
	const struct Corner* corner = context;
	gsUiTexel(&gear, corner->x + x, corner->y + y, color);
}

static void _loadGear(const u8* rom, size_t size, int game, int count) {
	struct Corner corner;
	int i, x, y;
	if (count <= 0) {
		return;
	}
	if (!gearReady) {
		if (!C3D_TexInit(&gear, GEAR_SIDE, GEAR_SIDE, GPU_RGBA5551)) {
			return;
		}
		C3D_TexSetFilter(&gear, GPU_NEAREST, GPU_NEAREST);
		gearReady = true;
	}
	for (y = 0; y < GEAR_SIDE; ++y) {
		for (x = 0; x < GEAR_SIDE; ++x) {
			gsUiTexel(&gear, x, y, 0);
		}
	}
	for (i = 0; i < count && i < GEAR_MAX; ++i) {
		unsigned known = ICONS_MAX + i;
		corner.x = i % GEAR_ROW * GS_ICON_SIDE;
		corner.y = i / GEAR_ROW * GS_ICON_SIDE;
		if (gsSkinItem(rom, size, game, SPELLS_AT + i, _putGear, &corner)) {
			iconKnown[known >> 5] |= 1u << (known & 31);
		}
	}
	C3D_TexFlush(&gear);
}

void gsUiLoadGame(int game, const u8* rom, size_t size, bool menus) {
	static u16 pixels[GS_FACE_SIDE * GS_FACE_SIDE];
	struct Corner corner;
	unsigned i, j;
	if (!ready) {
		return;
	}
	if (!menus) {
		/* La pantalla inicial no los toca, para que sigan ahi al reabrir el mismo juego */
		memset(iconKnown, 0, sizeof(iconKnown));
		faceKnown = 0;
		_forgetEnemies();
	}
	skinned = gsSkinCheck(rom, size, game);
	gemKnown = false;
	if (skinned) {
		_loadSmall(rom, game);
		_loadLarge(rom, game);
		for (i = 0; i < COMMAND_COUNT; ++i) {
			corner.x = COMMAND_U(i);
			corner.y = COMMAND_V(i);
			_wipe(corner.x, corner.y, GS_COMMAND_SIDE, GS_COMMAND_SIDE);
			gsSkinCommand(rom, size, game, commands[i], _put, &corner);
		}
	}
	if (skinned && !menus) {
		corner.x = HEAD_X(game - 1);
		corner.y = COMMANDS_Y;
		_wipe(corner.x, corner.y, GS_HEAD_SIDE, GS_HEAD_SIDE);
		gsSkinHead(rom, size, game, _put, &corner);
		corner.x = GEM_X;
		_wipe(corner.x, corner.y, GS_GEM_SIDE, GS_GEM_SIDE);
		gemKnown = gsSkinGem(rom, size, game, _put, &corner);
		int items = gsSkinItems(game);
		int spells = gsSkinSpells(game);
		_wipe(0, 0, SIDE, ICONS_MAX / ICONS_ROW * GS_ICON_SIDE);
		for (i = 0; i < ICONS_MAX; ++i) {
			corner.x = (i % ICONS_ROW) * GS_ICON_SIDE;
			corner.y = i / ICONS_ROW * GS_ICON_SIDE;
			bool ok = false;
			if (i < (unsigned) items && i < SPELLS_AT) {
				ok = gsSkinItem(rom, size, game, i, _put, &corner);
			} else if (i >= SPELLS_AT && i < (unsigned) (SPELLS_AT + spells)) {
				ok = gsSkinSpell(rom, size, game, i - SPELLS_AT, _put, &corner);
			}
			if (ok) {
				iconKnown[i >> 5] |= 1u << (i & 31);
			}
		}
		_loadGear(rom, size, game, items - SPELLS_AT);
	}
	for (i = 0; i < GS_FACE_COUNT; ++i) {
		if (!gsFaceRead(rom, size, game, i, pixels)) {
			continue;
		}
		for (j = 0; j < GS_FACE_SIDE * GS_FACE_SIDE; ++j) {
			gsUiTexel(&atlas, i * GS_FACE_SIDE + j % GS_FACE_SIDE, FACES_Y + j / GS_FACE_SIDE, ((pixels[j] & 0xFFC0)) | ((pixels[j] & 0x1F) << 1) | 1);
		}
		faceKnown |= 1 << i;
	}
	C3D_TexFlush(&atlas);
}

bool gsUiSkinned(void) {
	return skinned;
}

static void _part(u32 color, int x, int y, int w, int h, int u, int v) {
	if (ready) {
		ctrActivateTexture(&atlas);
		ctrAddRectEx(color, x, y, w, h, u, v, w, h, 0);
	}
}

void gsRect(int x, int y, int w, int h, u32 color) {
	if (!ready || w <= 0 || h <= 0) {
		return;
	}
	ctrActivateTexture(&atlas);
	ctrAddRectEx(color, x, y, w, h, WHITE_X + 2, PIECES_Y + 2, 4, 4, 0);
}

void gsUiClear(int w) {
	gsRect(0, 0, w, 240, COL_BLACK);
}

static void _ring(int x, int y, int w, int h, u32 light, u32 dark) {
	gsRect(x, y, w, 1, light);
	gsRect(x, y + 1, 1, h - 2, light);
	gsRect(x, y + h - 1, w, 1, dark);
	gsRect(x + w - 1, y + 1, 1, h - 2, dark);
}

/* El marco de los juegos: gris, blanco, gris y negro, con las esquinas recortadas */
static void _frame(int x, int y, int w, int h, u32 edge, u32 bright, u32 soft) {
	gsRect(x + 1, y, w - 2, 1, edge);
	gsRect(x + 1, y + h - 1, w - 2, 1, edge);
	gsRect(x, y + 1, 1, h - 2, edge);
	gsRect(x + w - 1, y + 1, 1, h - 2, edge);
	_ring(x + 1, y + 1, w - 2, h - 2, bright, soft);
	_ring(x + 2, y + 2, w - 4, h - 4, soft, bright);
}

void gsUiWindow(int x, int y, int w, int h) {
	_frame(x, y, w, h, 0xFF525052, 0xFFFFFAFF, 0xFFA4A1A4);
	x += 3;
	y += 3;
	w -= 6;
	h -= 6;
	/* Hundida: oscura arriba y a la izquierda, clara abajo */
	gsRect(x, y, w, h, COL_BLACK);
	gsRect(x + 1, y + 1, w - 1, h - 1, 0xFF524800);
	gsRect(x + 2, y + 2, w - 2, h - 2, 0xFF625000);
	gsRect(x + 3, y + 3, w - 3, h - 3, 0xFF735900);
	gsRect(x + 4, y + 4, w - 4, h - 4, 0xFF8B6100);
	gsRect(x + 4, y + h - 3, w - 4, 1, 0xFF9C6908);
	gsRect(x + 3, y + h - 2, w - 3, 1, 0xFFAC7108);
	gsRect(x + 2, y + h - 1, w - 2, 1, 0xFFBD8108);
}

void gsUiSelected(int x, int y, int w, int h) {
	_frame(x, y, w, h, 0xFF004A73, 0xFF7BFFFF, 0xFF00C3F7);
}

void gsUiGroove(int x, int y, int h) {
	gsRect(x, y, 1, h, 0xFF524800);
	gsRect(x + 1, y, 1, h, 0xFFAC7108);
}

void gsUiLine(int x, int y, int w) {
	gsRect(x, y, w, 1, 0xFF524800);
	gsRect(x, y + 1, w, 1, 0xFFAC7108);
}

void gsUiPanel(int x, int y, int w, int h, enum GsButton state) {
	/* Al reves que las ventanas: en relieve, porque se puede tocar */
	static const struct {
		u32 edge, bright, soft, light, fill, dark;
	} looks[] = {
		[BTN_ON] = { 0xFF525052, 0xFFFFFAFF, 0xFFA4A1A4, 0xFFEFC34A, 0xFFBD8108, 0xFF6B4900 },
		[BTN_OFF] = { 0xFF393839, 0xFF9C999C, 0xFF6B696B, 0xFF8C7142, 0xFF735121, 0xFF4A3000 },
		[BTN_LIT] = { 0xFF004A73, 0xFF7BFFFF, 0xFF00C3F7, 0xFFFFE394, 0xFFE7A629, 0xFF7B5100 },
		[BTN_RED] = { 0xFF18184A, 0xFFFFFAFF, 0xFFA4A1C4, 0xFF8484FF, 0xFF3131BD, 0xFF101063 },
		[BTN_GREEN] = { 0xFF184A18, 0xFFFFFAFF, 0xFFA4C4A4, 0xFF84E794, 0xFF318C31, 0xFF104A10 },
		[BTN_GOLD] = { 0xFF00395A, 0xFFFFFAFF, 0xFF94D6E7, 0xFF84EFFF, 0xFF1894CE, 0xFF08426B },
	};
	_frame(x, y, w, h, looks[state].edge, looks[state].bright, looks[state].soft);
	x += 3;
	y += 3;
	w -= 6;
	h -= 6;
	gsRect(x, y, w, h, looks[state].dark);
	gsRect(x, y, w - 1, h - 1, looks[state].light);
	gsRect(x + 1, y + 1, w - 2, h - 2, looks[state].fill);
}

void gsUiButton(struct GUIFont* font, int x, int y, int w, int h, enum GsButton state, const char* text) {
	gsUiPanel(x, y, w, h, state);
	gsUiText(font, x + w / 2, y + h / 2 + 5, GUI_ALIGN_HCENTER, state == BTN_OFF ? COL_OFF : COL_TEXT, "%s", text);
}

void gsUiNote(struct GUIFont* font, int y, int w, u32 color, const char* text) {
	gsUiWindow(0, y, w, 27);
	gsUiText(font, 10, y + 17, GUI_ALIGN_LEFT, color, "%s", text);
}

/* Azul lo que queda y rojo lo perdido, como la de los juegos */
void gsUiBar(int x, int y, int w, int value, int max) {
	int fill = 0;
	if (max > 0 && value > 0) {
		fill = value >= max ? w - 2 : (w - 2) * value / max;
		if (!fill) {
			fill = 1;
		}
	}
	gsRect(x, y, w, 4, 0xFF281800);
	gsRect(x + 1 + fill, y + 1, w - 2 - fill, 2, 0xFF1818D6);
	gsRect(x + 1, y + 1, fill, 1, 0xFFFFAA5A);
	gsRect(x + 1, y + 2, fill, 1, 0xFFF74110);
}

void gsUiCommand(enum GsCommand command, int x, int y, bool bright) {
	unsigned i;
	for (i = 0; skinned && i < COMMAND_COUNT; ++i) {
		if (commands[i] == command) {
			_part(bright ? 0xFFFFFFFF : 0xFF9C9C9C, x, y, GS_COMMAND_SIDE, GS_COMMAND_SIDE, COMMAND_U(i), COMMAND_V(i));
		}
	}
}

void gsUiCommandBig(enum GsCommand command, int x, int y, bool bright) {
	unsigned i;
	for (i = 0; skinned && ready && i < COMMAND_COUNT; ++i) {
		if (commands[i] == command) {
			ctrActivateTexture(&atlas);
			ctrAddRectEx(bright ? 0xFFFFFFFF : 0xFF9C9C9C, x, y, GS_COMMAND_SIDE * 2, GS_COMMAND_SIDE * 2, COMMAND_U(i), COMMAND_V(i), GS_COMMAND_SIDE, GS_COMMAND_SIDE, 0);
		}
	}
}

void gsUiBadge(int x, int y) {
	gsRect(x - 4, y - 5, 9, 11, COL_TEXT);
	gsRect(x - 5, y - 4, 11, 9, COL_TEXT);
	gsRect(x - 3, y - 4, 7, 9, 0xFF2121D6);
	gsRect(x - 4, y - 3, 9, 7, 0xFF2121D6);
	gsRect(x, y - 3, 1, 4, COL_TEXT);
	gsRect(x, y + 2, 1, 1, COL_TEXT);
}

void gsUiCheck(int x, int y) {
	int i;
	for (i = 0; i < 8; ++i) {
		int down = i < 3 ? 3 + i : 7 - i;
		gsRect(x + i - 1, y + down - 1, 3, 4, COL_BLACK);
	}
	for (i = 0; i < 8; ++i) {
		int down = i < 3 ? 3 + i : 7 - i;
		gsRect(x + i, y + down, 1, 2, COL_GOOD);
	}
}

void gsUiScene(int x, int y, int w, int h) {
	int i, j;
	_frame(x, y, w, h, 0xFF525052, 0xFFFFFAFF, 0xFFA4A1A4);
	x += 3;
	y += 3;
	w -= 6;
	h -= 6;
	int wall = h * 7 / 10;
	/* La pared, mas clara abajo, con sus ladrillos */
	for (i = 0; i < wall; i += 8) {
		int tall = wall - i < 8 ? wall - i : 8;
		int light = i * 40 / wall;
		gsRect(x, y + i, w, tall, 0xFF000000 | (66 + light) << 16 | (28 + light * 3 / 4) << 8 | (34 + light * 3 / 4));
		gsRect(x, y + i + tall - 1, w, 1, 0x50000000);
		for (j = i & 8 ? 9 : 21; j < w; j += 24) {
			gsRect(x + j, y + i, 1, tall - 1, 0x50000000);
			if ((i / 8 * 5 + j / 24 * 3) % 7 < 2) {
				gsRect(x + j + 1, y + i, j + 24 > w ? w - j - 1 : 23, tall - 1, 0x14FFFFFF);
			}
		}
	}
	/* El suelo: las juntas se separan al acercarse */
	gsRect(x, y + wall, w, h - wall, 0xFF7B5A63);
	gsRect(x, y + wall, w, 1, 0xFFB5949C);
	gsRect(x, y + wall + 1, w, 3, 0x50000000);
	for (i = 4, j = 0; wall + i < h; ++j, i += 3 + j * 2) {
		gsRect(x, y + wall + i, w, 1, 0x40000000);
		gsRect(x, y + wall + i + 1, w, h - wall - i - 1, 0x0CFFFFFF);
	}
}

void gsUiBack(struct GUIFont* font, int x, int y, int w, int h) {
	const char* text = gsT("Volver");
	int wide = gsUiWidth(font, text, strlen(text)) + 12;
	gsUiPanel(x, y, w, h, BTN_ON);
	gsUiArrow(x + (w - wide) / 2, y + h / 2 - 4, false);
	gsUiText(font, x + (w - wide) / 2 + 12, y + h / 2 + 5, GUI_ALIGN_LEFT, COL_TEXT, "%s", text);
}

void gsUiIconButton(struct GUIFont* font, int x, int y, int w, int h, enum GsButton state, enum GsCommand icon, const char* text) {
	int room = w - GS_COMMAND_SIDE - 16;
	gsUiPanel(x, y, w, h, state);
	gsUiCommand(icon, x + 6, y + (h - GS_COMMAND_SIDE) / 2, state != BTN_OFF);
	gsUiText(font, x + 11 + GS_COMMAND_SIDE + room / 2, y + h / 2 + 5, GUI_ALIGN_HCENTER, state == BTN_OFF ? COL_OFF : COL_TEXT, "%s", text);
}

static void _iconIn(unsigned i, int x, int y, int scale, u32 color) {
	if (ready && i < ICONS_ALL && (iconKnown[i >> 5] & (1u << (i & 31)))) {
		if (i >= ICONS_MAX) {
			i -= ICONS_MAX;
			ctrActivateTexture(&gear);
			ctrAddRectEx(color, x, y, GS_ICON_SIDE * scale, GS_ICON_SIDE * scale, i % GEAR_ROW * GS_ICON_SIDE, i / GEAR_ROW * GS_ICON_SIDE, GS_ICON_SIDE, GS_ICON_SIDE, 0);
			return;
		}
		ctrActivateTexture(&atlas);
		ctrAddRectEx(color, x, y, GS_ICON_SIDE * scale, GS_ICON_SIDE * scale, (i % ICONS_ROW) * GS_ICON_SIDE, i / ICONS_ROW * GS_ICON_SIDE, GS_ICON_SIDE, GS_ICON_SIDE, 0);
	}
}

static void _icon(unsigned i, int x, int y, int scale, bool bright) {
	_iconIn(i, x, y, scale, bright ? 0xFFFFFFFF : 0xFF8C8C8C);
}

/* Donde esta el icono de un objeto: los inventados, en su textura */
static unsigned _item(unsigned icon) {
	return icon < SPELLS_AT ? icon : icon - SPELLS_AT + ICONS_MAX;
}

void gsUiItemShadow(unsigned icon, int x, int y) {
	_iconIn(_item(icon), x, y, 1, 0xFF281800);
}

void gsUiSpellShadow(unsigned icon, int x, int y) {
	_iconIn(SPELLS_AT + icon, x, y, 1, 0xFF281800);
}

void gsUiItemDim(unsigned icon, int x, int y, bool bright) {
	_icon(_item(icon), x, y, 1, bright);
}

void gsUiItem(unsigned icon, int x, int y) {
	gsUiItemDim(icon, x, y, true);
}

void gsUiItemBig(unsigned icon, int x, int y) {
	_icon(_item(icon), x, y, 2, true);
}

void gsUiSpell(unsigned icon, int x, int y, bool bright) {
	_icon(SPELLS_AT + icon, x, y, 1, bright);
}

void gsUiSpellBig(unsigned icon, int x, int y) {
	_icon(SPELLS_AT + icon, x, y, 2, true);
}

void gsUiOrb(int element, enum GsOrb kind, int x, int y) {
	_part(0xFFFFFFFF, x, y, ORB_SIDE, ORB_SIDE, ORB_X(element, kind), PIECES_Y);
}

void gsUiEquipped(int x, int y) {
	_part(0xFFFFFFFF, x, y, 7, 7, EQUIPPED_X, PIECES_Y);
}

void gsUiHead(int hero, int x, int y, bool strong) {
	_part(strong ? 0xFFFFFFFF : 0xFF909090, x - GS_HEAD_SIDE / 2, y - GS_HEAD_SIDE / 2, GS_HEAD_SIDE, GS_HEAD_SIDE, HEAD_X(hero), COMMANDS_Y);
}

void gsUiGem(int x, int y) {
	if (gemKnown) {
		_part(0xFFFFFFFF, x - GS_GEM_SIDE / 2, y - GS_GEM_SIDE / 2, GS_GEM_SIDE, GS_GEM_SIDE, GEM_X, COMMANDS_Y);
	} else {
		gsRect(x - 3, y - 3, 6, 6, COL_BLACK);
		gsRect(x - 2, y - 2, 4, 4, COL_GOLD);
	}
}

struct Extent {
	int x, y; /* donde empieza su sitio en la textura */
	int left, top, right, bottom;
};

static void _putEnemy(void* context, int x, int y, uint16_t color) {
	struct Extent* e = context;
	gsUiTexel(&enemies, e->x + x, e->y + y, color);
	e->left = x < e->left ? x : e->left;
	e->right = x > e->right ? x : e->right;
	e->top = y < e->top ? y : e->top;
	e->bottom = y > e->bottom ? y : e->bottom;
}

/* El sitio donde esta, o el que mas lleva sin usarse */
static int _enemySlot(const u8* rom, size_t size, int game, int enemy) {
	int i, x, y;
	int at = 0;
	for (i = 0; i < GS_UI_ENEMIES; ++i) {
		if (slots[i].enemy == enemy) {
			return i;
		}
		if (slots[i].used < slots[at].used) {
			at = i;
		}
	}
	struct Extent e = { at % 2 * GS_ENEMY_W, at / 2 * GS_ENEMY_H, GS_ENEMY_W, GS_ENEMY_H, -1, -1 };
	for (y = 0; y < GS_ENEMY_H; ++y) {
		for (x = 0; x < GS_ENEMY_W; ++x) {
			gsUiTexel(&enemies, e.x + x, e.y + y, 0);
		}
	}
	slots[at].enemy = enemy;
	slots[at].known = gsSkinEnemy(rom, size, game, enemy, _putEnemy, &e) && e.right >= 0;
	slots[at].left = e.left;
	slots[at].top = e.top;
	slots[at].w = e.right - e.left + 1;
	slots[at].h = e.bottom - e.top + 1;
	C3D_TexFlush(&enemies);
	return at;
}

void gsUiEnemy(const u8* rom, size_t size, int game, int enemy, int x, int y, int w, int h, bool dark) {
	if (!ready || !skinned) {
		return;
	}
	if (!enemiesReady) {
		if (!C3D_TexInit(&enemies, ENEMIES_W, ENEMIES_H, GPU_RGBA5551)) {
			return;
		}
		/* Al encogerlos se mezclan los puntos; a su tamaño quedan como en el juego */
		C3D_TexSetFilter(&enemies, GPU_NEAREST, GPU_LINEAR);
		memset(enemies.data, 0, enemies.size);
		_forgetEnemies();
		enemiesReady = true;
	}
	int at = _enemySlot(rom, size, game, enemy);
	slots[at].used = ++ticks;
	if (!slots[at].known) {
		return;
	}
	int wide = slots[at].w;
	int high = slots[at].h;
	if (wide > w) {
		high = high * w / wide;
		wide = w;
	}
	if (high > h) {
		wide = wide * h / high;
		high = h;
	}
	ctrActivateTexture(&enemies);
	ctrAddRectEx(dark ? 0xFF281800 : 0xFFFFFFFF, x + (w - wide) / 2, y + h - high, wide, high,
		at % 2 * GS_ENEMY_W + slots[at].left, at / 2 * GS_ENEMY_H + slots[at].top, slots[at].w, slots[at].h, 0);
}

void gsUiArrow(int x, int y, bool right) {
	_part(0xFFFFFFFF, x, y, 7, 9, ARROW_X(right), PIECES_Y);
}

void gsUiFace(struct GUIFont* font, int id, int x, int y, int side) {
	if (faceKnown & (1 << id)) {
		int crop = (GS_FACE_SIDE - side) / 2;
		_part(0xFFFFFFFF, x, y, side, side, id * GS_FACE_SIDE + crop, FACES_Y + crop);
	} else {
		static const char initials[GS_FACE_COUNT + 1] = "IGIMFJSP";
		gsUiText(font, x + side / 2, y + side / 2 + 5, GUI_ALIGN_HCENTER, COL_TEXT, "%c", initials[id]);
	}
}

void gsUiFaceSmall(struct GUIFont* font, int id, int x, int y, int side) {
	if (ready && faceKnown & (1 << id)) {
		ctrActivateTexture(&atlas);
		ctrAddRectEx(0xFFFFFFFF, x, y, side, side, id * GS_FACE_SIDE, FACES_Y, GS_FACE_SIDE, GS_FACE_SIDE, 0);
	} else {
		gsUiFace(font, id, x, y, side);
	}
}

static int _smallIndex(u32 code) {
	if (code >= ' ' && code < 0x7F) {
		return code - ' ';
	}
	int i;
	for (i = 0; i < SMALL_COUNT - GS_SMALL_COUNT; ++i) {
		if (marked[i].code == code) {
			return GS_SMALL_COUNT + i;
		}
	}
	return '?' - ' ';
}

int gsUiWidth(struct GUIFont* font, const char* text, size_t length) {
	if (!skinned) {
		return GUIFontSpanCountWidth(font, text, length);
	}
	int w = 0;
	while (length && *text) {
		w += smallWidth[_smallIndex(utf8Char(&text, &length))];
	}
	return w;
}

int gsUiFit(struct GUIFont* font, const char* text, int room) {
	size_t length = strlen(text);
	while (length && gsUiWidth(font, text, length) > room) {
		--length;
	}
	/* Sin partir una letra con tilde */
	while (length && (text[length] & 0xC0) == 0x80) {
		--length;
	}
	return length;
}

static int _aligned(int x, int w, enum GUIAlignment align) {
	switch (align & GUI_ALIGN_HCENTER) {
	case GUI_ALIGN_HCENTER:
		return x - w / 2;
	case GUI_ALIGN_RIGHT:
		return x - w;
	default:
		return x;
	}
}

void gsUiText(struct GUIFont* font, int x, int y, enum GUIAlignment align, u32 color, const char* format, ...) {
	char buffer[96];
	va_list args;
	va_start(args, format);
	vsnprintf(buffer, sizeof(buffer), gsT(format), args);
	va_end(args);
	const char* text = gsT(buffer);
	if (!skinned) {
		GUIFontPrint(font, x + 1, y + 1, align, 0xFF281800, text);
		GUIFontPrint(font, x, y, align, color, text);
		return;
	}
	size_t length = strlen(text);
	x = _aligned(x, gsUiWidth(font, text, length) - 1, align);
	while (length && *text) {
		int i = _smallIndex(utf8Char(&text, &length));
		if (i) {
			_part(color, x, y - 8 - SMALL_TOP, 8, SMALL_H, (i & 63) * 8, SMALL_Y + (i >> 6) * SMALL_H);
		}
		x += smallWidth[i];
	}
}

/* El rabo de la j pasa por debajo de la letra anterior */
static int _kern(int i, int before) {
	return i == 'j' - ' ' && before ? -3 : 0;
}

static int _advance(int i, int before) {
	return i < 0 ? 0 : largeWidth[i] + _kern(i, before);
}

void gsUiTitle(struct GUIFont* font, int x, int y, enum GUIAlignment align, u32 color, const char* text) {
	if (!skinned) {
		gsUiText(font, x, y, align, color, "%s", text);
		return;
	}
	text = gsT(text);
	const char* start = text;
	size_t all = strlen(text);
	size_t length = all;
	int w = 0;
	int i;
	while (length && *text) {
		i = _largeIndex(utf8Char(&text, &length));
		w += _advance(i, w);
	}
	x = _aligned(x, w, align);
	int left = x;
	text = start;
	length = all;
	while (length && *text) {
		i = _largeIndex(utf8Char(&text, &length));
		x += _kern(i, x - left);
		if (i > 0) {
			_part(color, x, y - 12, 16, 16, (i & 31) * 16, LARGE_Y + (i >> 5) * 16);
		}
		x += i < 0 ? 0 : largeWidth[i];
	}
}
