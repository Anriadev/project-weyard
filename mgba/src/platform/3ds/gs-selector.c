/* Pantalla inicial para elegir entre Golden Sun 1 y 2.
 * Busca en la SD las ROMs de quien usa la consola; no incluye ninguna.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include "gs-selector.h"

#include "feature/gui/gui-runner.h"
#include <mgba-util/gui.h>
#include <mgba-util/gui/font.h>

#include "ctr-gpu.h"
#include "gs-cover.h"
#include "gs-lang.h"
#include "gs-tower.h"
#include "gs-ui.h"

#include <dirent.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

enum {
	ITEM_GS1,
	ITEM_GS2,
	ITEM_TOWER, /* el segundo juego, directo a la Torre de Weyard */
	ITEM_BROWSE,
	ITEM_LANGUAGE, /* solo si hay donde elegir */
	ITEM_COUNT
};

static const struct {
	const char* code;
	const char* title;
	const char* subtitle;
} games[2] = {
	{ "AGS", "Golden Sun", "Primera parte" },
	{ "AGF", "Golden Sun 2", "The Lost Age" },
};

static const struct {
	int x, y, w, h;
} items[ITEM_COUNT] = {
	{ 0, 0, 320, 74 },
	{ 0, 75, 320, 74 },
	{ 0, 150, 320, 38 },
	{ 0, 189, 320, 29 },
	{ 180, 189, 140, 29 },
};
#define BROWSE_W 180 /* con el boton del idioma al lado */

static char found[2][2][PATH_MAX]; /* las ROMs de la SD: en español y en otro idioma */
static char* paths[2]; /* la elegida de cada juego */
static bool choice; /* hay algun juego en los dos idiomas */
static bool spanish = true;
static C3D_Tex titles[2];
static bool titleKnown[2];
static int lastTitle = 0;
static bool cover = false;

/* Las portadas originales, recortadas por el rotulo */
#define ART_X 6
#define ART_Y 6
#define ART_W 130
#define ART_H 62
#define ART_FROM 5
#define ART_LINES 107
#define SIDE_X (ART_X + ART_W + 12)

/* Donde se carga el juego; mientras se elige esta libre */
extern uint32_t* romBuffer;
extern size_t romBufferSize;

static void _scan(const char* dir) {
	DIR* d = opendir(dir);
	if (!d) {
		return;
	}
	struct dirent* entry;
	while ((entry = readdir(d))) {
		size_t len = strlen(entry->d_name);
		if (len < 4 || strcasecmp(&entry->d_name[len - 4], ".gba")) {
			continue;
		}
		char path[PATH_MAX];
		int n = snprintf(path, sizeof(path), "%s%s%s", dir, dir[strlen(dir) - 1] == '/' ? "" : "/", entry->d_name);
		if (n < 0 || (size_t) n >= sizeof(path)) {
			continue;
		}
		FILE* f = fopen(path, "rb");
		if (!f) {
			continue;
		}
		char code[5] = { 0 };
		if (!fseek(f, 0xAC, SEEK_SET) && fread(code, 1, 4, f) == 4) {
			int language = code[3] == 'S' ? 0 : 1;
			code[3] = '\0';
			int i;
			for (i = 0; i < 2; ++i) {
				if (!found[i][language][0] && !strcmp(code, games[i].code)) {
					strcpy(found[i][language], path);
				}
			}
		}
		fclose(f);
	}
	closedir(d);
}

/* La del idioma elegido; si falta, la otra */
static void _choose(void) {
	int i;
	choice = false;
	for (i = 0; i < 2; ++i) {
		int wanted = spanish ? 0 : 1;
		paths[i] = found[i][wanted][0] ? found[i][wanted] : found[i][!wanted];
		choice = choice || (found[i][0][0] && found[i][1][0]);
	}
}

static void _scanAll(struct mGUIRunner* runner) {
	memset(found, 0, sizeof(found));
	const char* last = mCoreConfigGetValue(&runner->config, "lastDirectory");
	_scan("/mGBA");
	if (last && last[0] == '/') {
		_scan(last);
	}
	_scan("/roms/gba");
	_scan("/roms");
	_scan("/");
	_choose();
}

const char* gsSelectorPath(int game, bool spanish) {
	return found[game - 1][!spanish];
}

static void _putTitle(void* context, int x, int y, uint16_t color) {
	gsUiTexel(context, x, y, (color & 0xFFC0) | ((color >> 1) & 0x1F));
}

/* Portada, letra y retratos de las ROMs encontradas: solo se leen los trozos necesarios */
static void _loadArt(void) {
	int i, j;
	cover = gsCoverLoad();
	for (i = 0; i < 2; ++i) {
		titleKnown[i] = false;
		FILE* f = romBuffer && paths[i][0] ? fopen(paths[i], "rb") : NULL;
		if (!f) {
			continue;
		}
		u8* rom = (u8*) romBuffer;
		u32 at, length;
		size_t size = 0;
		if (!fseek(f, 0, SEEK_END)) {
			size = ftell(f);
		}
		if (size > romBufferSize) {
			size = romBufferSize;
		}
		/* La cabecera dice el idioma, y con el, donde esta lo demas */
		bool ok = size >= 0x800000 && !fseek(f, 0, SEEK_SET) && fread(rom, 1, 0xC0, f) == 0xC0;
		for (j = 0; ok && gsSkinChunk(rom, i + 1, j, &at, &length); ++j) {
			ok = at + length <= size && !fseek(f, at, SEEK_SET) && fread(rom + at, 1, length, f) == length;
			if (ok && j == 2) {
				/* Ya esta la letra: si no es la esperada, es otra version */
				ok = gsSkinCheck(rom, size, i + 1);
			}
		}
		fclose(f);
		if (!ok || j < GS_SKIN_CHUNKS) {
			continue;
		}
		gsUiLoadGame(i + 1, rom, size, true);
		if (!titles[i].data) {
			if (!C3D_TexInit(&titles[i], 256, 256, GPU_RGB565)) {
				titles[i].data = NULL;
				continue;
			}
			C3D_TexSetFilter(&titles[i], GPU_LINEAR, GPU_LINEAR);
			memset(titles[i].data, 0, titles[i].size);
		}
		titleKnown[i] = gsSkinTitle(rom, size, i + 1, _putTitle, &titles[i]);
		C3D_TexFlush(&titles[i]);
	}
}

static void _freeArt(void) {
	int i;
	gsCoverFree();
	for (i = 0; i < 2; ++i) {
		if (titles[i].data) {
			C3D_TexDelete(&titles[i]);
			titles[i].data = NULL;
		}
		titleKnown[i] = false;
	}
}

/* El juego que abre cada una de las tres primeras */
static int _game(int item) {
	return item == ITEM_TOWER ? ITEM_GS2 : item;
}

static const char* _subtitle(int game) {
	return game == 1 && paths[1] == found[1][0] ? "La Edad Perdida" : games[game].subtitle;
}

static void _drawTower(struct GUIFont* font, bool selected, int best) {
	int y = items[ITEM_TOWER].y;
	int h = items[ITEM_TOWER].h;
	bool ready = paths[ITEM_GS2][0];
	gsUiPanel(0, y, 320, h, !ready ? BTN_OFF : selected ? BTN_LIT : BTN_ON);
	gsUiCommand(CMD_FIGHT, 14, y + (h - GS_COMMAND_SIDE) / 2, ready);
	gsUiTitle(font, 50, y + 17, GUI_ALIGN_LEFT, ready ? COL_TEXT : COL_OFF, "Torre de Weyard");
	gsUiText(font, 50, y + 31, GUI_ALIGN_LEFT, ready ? COL_TEXT : COL_OFF, "%s", gsT(ready ? "Doscientos pisos y algo más" : "Para esto hace falta Golden Sun 2"));
	if (ready && best > 0) {
		/* Pasados los doscientos la torre sigue sin fin */
		gsUiText(font, 292, y + h / 2 + 4, GUI_ALIGN_RIGHT, best >= GS_TOWER_FLOORS ? COL_GOOD : COL_GOLD, best > GS_TOWER_FLOORS ? "%i" : "%i/%i", best, GS_TOWER_FLOORS);
	}
	if (ready) {
		gsUiArrow(301, y + h / 2 - 4, true);
	}
}

static void _draw(struct mGUIRunner* runner, int selected) {
	struct GUIFont* font = runner->params.font;
	int best = 0;
	int i, j;
	mCoreConfigGetIntValue(&runner->config, "towerFloor", &best);
	if (selected < ITEM_BROWSE) {
		lastTitle = _game(selected);
	}
	/* Todo en el idioma de la ROM señalada */
	if (paths[lastTitle][0]) {
		gsLangSet(paths[lastTitle] == found[lastTitle][0] ? 'S' : 'E');
	}

	gsCoverPrepare();
	/* drawStart deja la pantalla superior como destino */
	runner->params.drawStart();
	ctrSetViewportSize(400, 240, true);
	gsUiClear(400);
	if (cover) {
		gsCoverDraw();
	} else {
		gsUiWindow(60, 85, 280, 70);
		gsUiTitle(font, 200, 117, GUI_ALIGN_HCENTER, COL_TEXT, "Project Weyard");
		gsUiText(font, 200, 138, GUI_ALIGN_HCENTER, COL_LABEL, "Golden Sun 1 + 2");
	}
	ctrFlushBatch();

	runner->params.guiPrepare();
	gsUiClear(320);
	for (i = 0; i < 2; ++i) {
		bool found = paths[i][0];
		int y = items[i].y;
		u32 color = found ? COL_TEXT : COL_OFF;
		gsUiWindow(items[i].x, y, items[i].w, items[i].h);
		if (i == selected) {
			gsUiSelected(items[i].x, y, items[i].w, items[i].h);
		}
		if (titleKnown[i]) {
			gsRect(ART_X, y + ART_Y, ART_W, ART_H, COL_BLACK);
			ctrActivateTexture(&titles[i]);
			ctrAddRectEx(0xFFFFFFFF, ART_X + 1, y + ART_Y + 1, ART_W - 2, ART_H - 2, 0, ART_FROM, GS_TITLE_W, ART_LINES, 0);
		}
		int x = titleKnown[i] ? SIDE_X : 14;
		gsUiTitle(font, x, y + 20, GUI_ALIGN_LEFT, color, games[i].title);
		gsUiText(font, x, y + 34, GUI_ALIGN_LEFT, found ? COL_LABEL : COL_OFF, "%s", _subtitle(i));
		for (j = 0; titleKnown[i] && j < 4; ++j) {
			gsRect(x + j * 34, y + 39, 30, 30, COL_BLACK);
			gsUiFace(font, i * 4 + j, x + 1 + j * 34, y + 40, 28);
		}
		if (!found) {
			gsUiText(font, 14, y + 56, GUI_ALIGN_LEFT, COL_TEXT, "No encontrado: copia la ROM a /mGBA/");
		}
	}
	_drawTower(font, selected == ITEM_TOWER, best);
	gsUiButton(font, items[ITEM_BROWSE].x, items[ITEM_BROWSE].y, choice ? BROWSE_W : items[ITEM_BROWSE].w, items[ITEM_BROWSE].h, selected == ITEM_BROWSE ? BTN_LIT : BTN_ON, "Buscar en la tarjeta SD");
	if (choice) {
		gsUiButton(font, items[ITEM_LANGUAGE].x, items[ITEM_LANGUAGE].y, items[ITEM_LANGUAGE].w, items[ITEM_LANGUAGE].h, selected == ITEM_LANGUAGE ? BTN_LIT : BTN_ON, spanish ? "Juego: español" : "Juego: inglés");
	}
	gsUiText(font, 8, 233, GUI_ALIGN_LEFT, COL_LABEL, "A: abrir");
	gsUiText(font, 312, 233, GUI_ALIGN_RIGHT, COL_LABEL, "START: salir");
	runner->params.guiFinish();
	runner->params.drawEnd();
}

void gsSelectorRun(struct mGUIRunner* runner) {
	int selected = ITEM_GS1;
	int wanted;
	mGUILoadInputMaps(runner);
	if (mCoreConfigGetIntValue(&runner->config, "gsSpanish", &wanted)) {
		spanish = wanted;
	}
	_scanAll(runner);
	_loadArt();
	const char* last = mCoreConfigGetValue(&runner->config, "lastGame");
	if (last && paths[ITEM_GS2][0] && !strcmp(last, paths[ITEM_GS2])) {
		selected = ITEM_GS2;
	}

	/* Las teclas con las que se salio de otro menu no deben contar aqui */
	hidScanInput();
	while (runner->running(runner)) {
		hidScanInput();
		u32 down = hidKeysDown();
		bool open = down & KEY_A;
		int count = choice ? ITEM_COUNT : ITEM_LANGUAGE;
		if (down & KEY_START) {
			_freeArt();
			return;
		}
		if (down & KEY_UP) {
			selected = (selected + count - 1) % count;
		}
		if (down & KEY_DOWN) {
			selected = (selected + 1) % count;
		}
		if (down & KEY_TOUCH) {
			touchPosition pos;
			hidTouchRead(&pos);
			int i;
			for (i = 0; i < count; ++i) {
				if (pos.px >= items[i].x && pos.px < items[i].x + items[i].w && pos.py >= items[i].y && pos.py < items[i].y + items[i].h) {
					/* El boton del idioma tapa parte del de buscar: gana el ultimo */
					selected = i;
					open = true;
				}
			}
		}

#ifdef GS_PRUEBA
		FILE* test = fopen("/mGBA/prueba.txt", "r");
		if (test) {
			int which = fgetc(test);
			selected = which == '3' ? ITEM_TOWER : which == '2' ? ITEM_GS2 : ITEM_GS1;
			open = true;
			fclose(test);
		}
#endif
		if (open && selected == ITEM_BROWSE) {
			_freeArt();
			mGUIRunloop(runner);
		} else if (open && selected == ITEM_LANGUAGE) {
			spanish = !spanish;
			mCoreConfigSetIntValue(&runner->config, "gsSpanish", spanish);
			mCoreConfigSave(&runner->config);
			_choose();
			_freeArt();
			_loadArt();
			continue;
		} else if (open && paths[_game(selected)][0]) {
			const char* path = paths[_game(selected)];
			bool tower = selected == ITEM_TOWER;
			if (!tower) {
				mCoreConfigSetValue(&runner->config, "lastGame", path);
				mCoreConfigSave(&runner->config);
			}
			_freeArt();
			/* La torre es otro juego: solo aprovecha la ROM */
			gsTowerOpen(tower);
			runner->alone = tower;
			mGUIRun(runner, path);
			runner->alone = false;
			gsTowerOpen(false);
		} else {
			_draw(runner, selected);
			continue;
		}
		if (aptShouldClose()) {
			break;
		}
		_scanAll(runner);
		_loadArt();
		hidScanInput();
	}
	_freeArt();
}
