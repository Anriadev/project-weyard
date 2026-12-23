/* Copias de seguridad de las partidas (proyecto GoldenSun3DS).
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include "gs-backups.h"

#include "gs-lang.h"
#include "gs-text.h"
#include "gs-ui.h"

#include <mgba/core/core.h>
#include <mgba/internal/gba/gba.h>
#include <mgba-util/vfs.h>

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#define FOLDER "/mGBA/copias"
#define SAVE_SIZE 0x10000
#define SECTOR 0x1000
#define SECTOR_HEADER 16

/* Resumen de la partida, detras de la cabecera del sector */
#define INFO_LEVEL 12
#define INFO_TIME 16 /* en fotogramas */
#define INFO_DJINN 24
#define INFO_NAME_LEN 12

#define KEEP 5
#define DATE_LEN 19 /* 2026-12-22 13.48.21 */

#define STRIP_Y 179
#define STRIP_H 27
#define BACK_W 67
#define ROW_Y(I) ((I) * STRIP_Y / KEEP)
#define ACTION_W 90
#define ACTION_X 220

static struct Backup {
	char date[DATE_LEN + 1];
	char name[INFO_NAME_LEN * 2 + 1];
	int level;
	int djinn;
	u32 minutes;
} list[KEEP]; /* la mas nueva, primero */
static int count = 0;
static int version = 0;
static char base[PATH_MAX]; /* nombre de la ROM, sin terminacion */
static bool replaced = false;

static bool shown = false;
static bool failed = false;
static int confirm = -1;
static int wanted = -1;

static void _path(const char* date, char* out, size_t size) {
	snprintf(out, size, "%s/%s %s.sav", FOLDER, base, date);
}

static bool _load(const char* date, u8* save) {
	char path[PATH_MAX];
	_path(date, path, sizeof(path));
	FILE* f = fopen(path, "rb");
	if (!f) {
		return false;
	}
	bool ok = fread(save, 1, SAVE_SIZE, f) == SAVE_SIZE;
	fclose(f);
	return ok;
}

static u32 _u32(const u8* p) {
	return p[0] | (p[1] << 8) | (p[2] << 16) | ((u32) p[3] << 24);
}

/* De las tres partidas que caben, la mas jugada. NULL si no hay ninguna. */
static const u8* _info(const u8* save) {
	const u8* best = NULL;
	int i;
	for (i = 0; i < SAVE_SIZE / SECTOR; ++i) {
		const u8* sector = &save[i * SECTOR];
		if (memcmp(sector, "CAMELOT", 7) || sector[7] > 2) {
			continue;
		}
		sector += SECTOR_HEADER;
		if (!best || _u32(&sector[INFO_TIME]) > _u32(&best[INFO_TIME])) {
			best = sector;
		}
	}
	return best;
}

static void _describe(struct Backup* backup, const u8* save) {
	const u8* info = _info(save);
	if (!info) {
		return;
	}
	gsTextName(info, INFO_NAME_LEN, backup->name, sizeof(backup->name));
	backup->level = info[INFO_LEVEL];
	backup->djinn = info[INFO_DJINN] + info[INFO_DJINN + 1] + info[INFO_DJINN + 2] + info[INFO_DJINN + 3];
	backup->minutes = _u32(&info[INFO_TIME]) / 3600;
	if (backup->minutes > 59999) {
		backup->minutes = 59999; /* 999:59, como en el juego */
	}
}

static int _newest(const void* a, const void* b) {
	return strcmp(((const struct Backup*) b)->date, ((const struct Backup*) a)->date);
}

/* Lee la lista. Si sobran, borra las mas viejas, pero nunca la recien hecha. */
static void _scan(const char* fresh, u8* buffer) {
	static struct Backup all[64];
	int found = 0;
	int i;
	size_t length = strlen(base);
	count = 0;
	++version;
	DIR* dir = opendir(FOLDER);
	if (!dir) {
		return;
	}
	struct dirent* entry;
	while ((entry = readdir(dir)) && found < (int) (sizeof(all) / sizeof(*all))) {
		const char* name = entry->d_name;
		if (strlen(name) != length + 1 + DATE_LEN + 4 || strncmp(name, base, length) || name[length] != ' ' || strcmp(&name[length + 1 + DATE_LEN], ".sav")) {
			continue;
		}
		memset(&all[found], 0, sizeof(*all));
		memcpy(all[found].date, &name[length + 1], DATE_LEN);
		++found;
	}
	closedir(dir);
	qsort(all, found, sizeof(*all), _newest);
	while (found > KEEP) {
		int last = found - 1;
		if (fresh && !strcmp(all[last].date, fresh)) {
			/* El reloj de la consola va atrasado */
			struct Backup swap = all[last];
			all[last] = all[last - 1];
			all[last - 1] = swap;
		}
		char path[PATH_MAX];
		_path(all[last].date, path, sizeof(path));
		remove(path);
		--found;
	}
	for (i = 0; i < found; ++i) {
		list[i] = all[i];
		if (_load(list[i].date, buffer)) {
			_describe(&list[i], buffer);
		}
	}
	count = found;
}

/* Si ya hay una igual no hace falta otra */
static bool _store(const u8* save, u8* buffer) {
	int i;
	if (!_info(save)) {
		return true;
	}
	for (i = 0; i < count; ++i) {
		if (_load(list[i].date, buffer) && !memcmp(save, buffer, SAVE_SIZE)) {
			return true;
		}
	}
	mkdir("/mGBA", 0777);
	mkdir(FOLDER, 0777);
	char date[DATE_LEN + 1];
	char path[PATH_MAX];
	struct stat info;
	time_t now = time(0);
	do {
		struct tm tm;
		localtime_r(&now, &tm);
		strftime(date, sizeof(date), "%Y-%m-%d %H.%M.%S", &tm);
		_path(date, path, sizeof(path));
		++now;
	} while (!stat(path, &info));
	FILE* f = fopen(path, "wb");
	if (!f) {
		return false;
	}
	bool ok = fwrite(save, 1, SAVE_SIZE, f) == SAVE_SIZE;
	ok = !fclose(f) && ok;
	if (!ok || !_load(date, buffer) || memcmp(save, buffer, SAVE_SIZE)) {
		remove(path);
		return false;
	}
	_scan(date, buffer);
	return true;
}

/* La partida de la tarjeta, aunque el juego este usando la de un estado */
static bool _readCard(struct GBASavedata* savedata, u8* save) {
	struct VFile* vf = savedata->realVf;
	if (!vf || vf->size(vf) < SAVE_SIZE) {
		return false;
	}
	vf->seek(vf, 0, SEEK_SET);
	bool ok = vf->read(vf, save, SAVE_SIZE) == SAVE_SIZE;
	vf->seek(vf, 0, SEEK_SET);
	return ok;
}

void gsBackupsOpenGame(struct mCore* core) {
	count = 0;
	++version;
	replaced = false;
	shown = false;
	failed = false;
	confirm = -1;
	wanted = -1;
	base[0] = '\0';
	if (core->platform(core) != mPLATFORM_GBA) {
		return;
	}
	char code[3];
	int i;
	for (i = 0; i < 3; ++i) {
		code[i] = core->rawRead8(core, 0x080000AC + i, -1);
	}
	if (memcmp(code, "AGS", 3) && memcmp(code, "AGF", 3)) {
		return;
	}
	struct GBASavedata* savedata = &((struct GBA*) core->board)->memory.savedata;
	snprintf(base, sizeof(base), "%s", core->dirs.baseName);
	u8* save = malloc(SAVE_SIZE);
	u8* buffer = malloc(SAVE_SIZE);
	if (save && buffer) {
		_scan(NULL, buffer);
		if (_readCard(savedata, save)) {
			replaced = _info(save) && savedata->vf != savedata->realVf && savedata->data && GBASavedataSize(savedata) == SAVE_SIZE && memcmp(savedata->data, save, SAVE_SIZE);
			_store(save, buffer);
		}
	}
	free(save);
	free(buffer);
}

int gsBackupsCount(void) {
	return count;
}

bool gsBackupsReplaced(void) {
	return replaced;
}

void gsBackupsShow(bool open) {
	shown = open;
	failed = false;
	confirm = -1;
}

void gsBackupsRead(struct GsBackupsView* view) {
	view->open = shown;
	view->failed = failed;
	view->count = count;
	view->confirm = confirm;
	view->version = version;
}

void gsBackupsTouch(int x, int y) {
	if (y >= STRIP_Y + STRIP_H) {
		return;
	}
	if (y >= STRIP_Y) {
		if (x >= 320 - BACK_W) {
			gsBackupsShow(false);
		}
		return;
	}
	int row = 0;
	while (row < KEEP - 1 && y >= ROW_Y(row + 1)) {
		++row;
	}
	failed = false;
	if (row >= count || x < ACTION_X) {
		confirm = -1;
	} else if (confirm == row) {
		wanted = row;
		confirm = -1;
	} else {
		confirm = row;
	}
}

static bool _restore(struct mCore* core, int row, u8* save, u8* buffer) {
	struct GBASavedata* savedata = &((struct GBA*) core->board)->memory.savedata;
	/* Lo primero, porque guardar otra puede borrar esta de la lista */
	if (!savedata->realVf || !_load(list[row].date, save)) {
		return false;
	}
	u8* now = malloc(SAVE_SIZE);
	bool safe = false;
	if (now) {
		/* La de la tarjeta y la que esta usando el juego, por si no son la misma */
		safe = _readCard(savedata, now) && _store(now, buffer);
		if (safe && savedata->data && GBASavedataSize(savedata) == SAVE_SIZE) {
			memcpy(now, savedata->data, SAVE_SIZE);
			safe = _store(now, buffer);
		}
		free(now);
	}
	if (!safe) {
		return false;
	}
	if (savedata->vf != savedata->realVf) {
		savedata->maskWriteback = false;
		GBASavedataUnmask(savedata);
	}
	if (!savedata->data || GBASavedataSize(savedata) != SAVE_SIZE) {
		return false;
	}
	memcpy(savedata->data, save, SAVE_SIZE);
	savedata->dirty = 0;
	savedata->realVf->sync(savedata->realVf, savedata->data, SAVE_SIZE);
	bool ok = _readCard(savedata, buffer) && !memcmp(save, buffer, SAVE_SIZE);
	replaced = false;
	core->reset(core);
	return ok;
}

bool gsBackupsRun(struct mCore* core) {
	if (wanted < 0) {
		return false;
	}
	int row = wanted;
	wanted = -1;
	u8* save = malloc(SAVE_SIZE);
	u8* buffer = malloc(SAVE_SIZE);
	bool ok = save && buffer && row < count && _restore(core, row, save, buffer);
	free(save);
	free(buffer);
	failed = !ok;
	if (ok) {
		shown = false;
	}
	return ok;
}

void gsBackupsDraw(struct GUIFont* font, const struct GsBackupsView* view) {
	int i;
	if (!view->count) {
		gsUiWindow(0, 0, 320, STRIP_Y);
		gsUiTitle(font, 160, 84, GUI_ALIGN_HCENTER, COL_TEXT, "Aún no hay copias");
		gsUiText(font, 160, 106, GUI_ALIGN_HCENTER, COL_LABEL, "Se hacen solas al abrir el juego");
	}
	for (i = 0; i < view->count; ++i) {
		const struct Backup* b = &list[i];
		int y = ROW_Y(i);
		int h = ROW_Y(i + 1) - y;
		int year = 0, month = 0, day = 0, hour = 0, minute = 0;
		char text[64];
		sscanf(b->date, "%d-%d-%d %d.%d", &year, &month, &day, &hour, &minute);
		if (gsLangSpanish()) {
			snprintf(text, sizeof(text), "%02i/%02i/%04i  %02i:%02i", day, month, year, hour, minute);
		} else {
			snprintf(text, sizeof(text), "%04i-%02i-%02i  %02i:%02i", year, month, day, hour, minute);
		}
		gsUiWindow(0, y, 320, h);
		gsUiTitle(font, 12, y + h / 2 - 2, GUI_ALIGN_LEFT, COL_TEXT, text);
		if (b->level) {
			gsUiText(font, 12, y + h / 2 + 12, GUI_ALIGN_LEFT, COL_LABEL, "%s, nivel %i, %i Djinn, %lu:%02lu", b->name, b->level, b->djinn, (unsigned long) b->minutes / 60, (unsigned long) b->minutes % 60);
		}
		gsUiButton(font, ACTION_X, y + (h - 27) / 2, ACTION_W, 27, view->confirm == i ? BTN_LIT : BTN_ON, view->confirm == i ? "¿Seguro?" : "Recuperar");
	}
	gsUiNote(font, STRIP_Y, 320 - BACK_W, view->failed || view->confirm >= 0 ? COL_GOLD : COL_TEXT, view->failed ? "No se pudo recuperar" : view->confirm >= 0 ? "El juego se reiniciará. Toca otra vez" : view->count ? "Antes se copia la partida actual" : "");
	gsUiButton(font, 320 - BACK_W, STRIP_Y, BACK_W, STRIP_H, BTN_ON, "Volver");
}
