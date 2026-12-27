/* Ranuras de guardado rapido, con imagen (proyecto GoldenSun3DS).
 *
 * Son estados normales de mGBA, .ss10 a .ss15, para no pisar los diez de su menu. La imagen y los
 * datos van detras, donde mGBA ya no lee.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include "gs-slots.h"

#include "ctr-gpu.h"
#include "gs-panel.h"
#include "gs-lang.h"
#include "gs-map.h"
#include "gs-text.h"
#include "gs-ui.h"

#include <mgba/core/core.h>
#include <mgba/core/serialize.h>
#include <mgba/internal/gba/gba.h>
#include <mgba-util/vfs.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SLOTS 6
#define FIRST_SLOT 10

#define SHRINK 4
#define IMAGE_W (GBA_VIDEO_HORIZONTAL_PIXELS / SHRINK)
#define IMAGE_H (GBA_VIDEO_VERTICAL_PIXELS / SHRINK)
#define IMAGE_X(I) ((I) % 3 * 64)
#define IMAGE_Y(I) ((I) / 3 * 64)
#define TEX_W 256
#define TEX_H 128

#define MEMBER_STRIDE 0x14C
#define NAME_LEN 14
#define OFF_LEVEL 0x0F
#define JOINED_FLAGS 0x40
#define FLAGS 0x60
#define FLAG_BATTLE 0x08

#define STRIP_Y 179
#define STRIP_H 27
#define BACK_W 67
#define CELL_W 160
#define CELL_Y(I) ((I) / 2 * 60)

#define PLACE_IN_BATTLE -100

static const char magic[8] = "GS3DSr1";

/* Al final del archivo, detras de la imagen */
struct Info {
	char magic[8];
	u32 time;
	s16 place; /* gsMapPlace, para que salga en el idioma de la ROM */
	u8 level;
	char name[NAME_LEN * 2 + 1];
	u8 spare[20];
};

static struct Slot {
	bool used;
	bool pictured;
	struct Info info;
} slots[SLOTS];
static int version = 0;
static bool scanned = false;
static int newest = -1;

static C3D_Tex tex;
static bool texReady = false;
static u32 membersBase;
static bool second;

static enum GsSlotsMode shown = SLOTS_CLOSED;
static enum GsSlotsMode wanted = SLOTS_CLOSED;
static int wantedSlot;
static int confirm = -1;

void gsSlotsDeinit(void) {
	if (texReady) {
		C3D_TexDelete(&tex);
		texReady = false;
	}
}

void gsSlotsLoadGame(struct mCore* core, int game) {
	int i;
	memset(slots, 0, sizeof(slots));
	scanned = false;
	newest = -1;
	wanted = SLOTS_CLOSED;
	confirm = -1;
	++version;
	if (!game) {
		return;
	}
	second = game == 2;
	membersBase = second ? 0x520 : 0x500;
	/* Aqui solo si las hay; lo demas se lee al abrir la pagina */
	for (i = 0; i < SLOTS; ++i) {
		struct VFile* vf = mCoreGetState(core, FIRST_SLOT + i, false);
		if (vf) {
			slots[i].used = vf->size(vf) > 0;
			vf->close(vf);
		}
	}
}

bool gsSlotsAny(void) {
	int i;
	for (i = 0; i < SLOTS && !slots[i].used; ++i) {}
	return i < SLOTS;
}

static bool _prepare(void) {
	if (!texReady && C3D_TexInit(&tex, TEX_W, TEX_H, GPU_RGB565)) {
		C3D_TexSetFilter(&tex, GPU_NEAREST, GPU_NEAREST);
		memset(tex.data, 0, tex.size);
		texReady = true;
	}
	return texReady;
}

static void _readSlot(struct mCore* core, int i) {
	static u16 pixels[IMAGE_W * IMAGE_H];
	struct Slot* slot = &slots[i];
	memset(slot, 0, sizeof(*slot));
	struct VFile* vf = mCoreGetState(core, FIRST_SLOT + i, false);
	if (!vf) {
		return;
	}
	ssize_t size = vf->size(vf);
	ssize_t tail = sizeof(pixels) + sizeof(slot->info);
	slot->used = size > 0;
	if (size > tail && vf->seek(vf, size - tail, SEEK_SET) >= 0 && vf->read(vf, pixels, sizeof(pixels)) == sizeof(pixels) &&
		vf->read(vf, &slot->info, sizeof(slot->info)) == sizeof(slot->info) && !memcmp(slot->info.magic, magic, sizeof(magic))) {
		slot->info.name[sizeof(slot->info.name) - 1] = '\0';
		if (_prepare()) {
			int x, y;
			for (y = 0; y < IMAGE_H; ++y) {
				for (x = 0; x < IMAGE_W; ++x) {
					gsUiTexel(&tex, IMAGE_X(i) + x, IMAGE_Y(i) + y, pixels[y * IMAGE_W + x]);
				}
			}
			C3D_TexFlush(&tex);
			slot->pictured = true;
		}
	} else {
		memset(&slot->info, 0, sizeof(slot->info));
		if (slot->used) {
			/* Guardada antes de que hubiera imagenes, o con otro mGBA: al menos, la fecha */
			struct mStateExtdata extdata;
			struct mStateExtdataItem item;
			mStateExtdataInit(&extdata);
			if (mCoreExtractExtdata(core, vf, &extdata) && mStateExtdataGet(&extdata, EXTDATA_META_TIME, &item) && item.data && item.size == sizeof(u64)) {
				u64 usec;
				memcpy(&usec, item.data, sizeof(usec));
				slot->info.time = usec / 1000000;
			}
			mStateExtdataDeinit(&extdata);
		}
	}
	vf->close(vf);
}

static void _findNewest(void) {
	int i;
	newest = -1;
	for (i = 0; i < SLOTS; ++i) {
		if (slots[i].used && (newest < 0 || slots[i].info.time > slots[newest].info.time)) {
			newest = i;
		}
	}
	++version;
}

static void _describe(struct mCore* core, struct Info* info) {
	size_t size = 0;
	const u8* ram = core->getMemoryBlock(core, GBA_REGION_EWRAM, &size);
	int i;
	memset(info, 0, sizeof(*info));
	memcpy(info->magic, magic, sizeof(magic));
	info->time = time(0);
	if (!ram || size < membersBase + 8 * MEMBER_STRIDE) {
		return;
	}
	info->place = ram[FLAGS] & FLAG_BATTLE ? PLACE_IN_BATTLE : gsMapPlace(core);
	for (i = 0; i < 8; ++i) {
		/* En el segundo manda Felix, que es el numero 4 */
		int member = second ? i ^ 4 : i;
		const u8* p = &ram[membersBase + member * MEMBER_STRIDE];
		if (ram[JOINED_FLAGS] >> member & 1 && p[0]) {
			gsTextName(p, NAME_LEN, info->name, sizeof(info->name));
			info->level = p[OFF_LEVEL];
			break;
		}
	}
}

/* Cada punto es la media de un cuadro de la pantalla del juego */
static void _shrink(const u16* from, size_t stride, u16* to) {
	int x, y, i, j;
	for (y = 0; y < IMAGE_H; ++y) {
		for (x = 0; x < IMAGE_W; ++x) {
			unsigned r = 0, g = 0, b = 0;
			for (j = 0; j < SHRINK; ++j) {
				const u16* p = &from[(y * SHRINK + j) * stride + x * SHRINK];
				for (i = 0; i < SHRINK; ++i) {
					r += p[i] >> 11;
					g += p[i] >> 5 & 0x3F;
					b += p[i] & 0x1F;
				}
			}
			const int n = SHRINK * SHRINK;
			to[y * IMAGE_W + x] = (r / n) << 11 | (g / n) << 5 | b / n;
		}
	}
}

bool gsSlotsSave(struct mCore* core, int slot) {
	static u16 pixels[IMAGE_W * IMAGE_H];
	struct Info info;
	const void* screen = NULL;
	size_t stride = 0;
	_describe(core, &info);
	core->getPixels(core, &screen, &stride);
	if (screen) {
		_shrink(screen, stride, pixels);
	}
	struct VFile* vf = mCoreGetState(core, FIRST_SLOT + slot, true);
	if (!vf) {
		return false;
	}
	bool ok = mCoreSaveStateNamed(core, vf, SAVESTATE_SAVEDATA | SAVESTATE_RTC | SAVESTATE_METADATA);
	ok = ok && vf->seek(vf, 0, SEEK_END) >= 0;
	ok = ok && vf->write(vf, pixels, sizeof(pixels)) == sizeof(pixels);
	ok = ok && vf->write(vf, &info, sizeof(info)) == sizeof(info);
	ok = vf->close(vf) && ok;
	/* Lo ultimo del archivo tiene que haber llegado a la tarjeta */
	_readSlot(core, slot);
	_findNewest();
	return ok && slots[slot].info.time == info.time;
}

bool gsSlotsLoad(struct mCore* core, int slot) {
	gsPanelJumped();
	return mCoreLoadState(core, FIRST_SLOT + slot, SAVESTATE_RTC);
}

enum GsSlotsMode gsSlotsRun(struct mCore* core, int* slot) {
	int i;
	enum GsSlotsMode mode = wanted;
	if (shown && !scanned) {
		for (i = 0; i < SLOTS; ++i) {
			_readSlot(core, i);
		}
		_findNewest();
		scanned = true;
	}
	*slot = wantedSlot;
	wanted = SLOTS_CLOSED;
	return mode;
}

void gsSlotsShow(enum GsSlotsMode mode) {
	shown = mode;
	confirm = -1;
}

void gsSlotsRead(struct GsSlotsView* view) {
	view->mode = shown;
	view->confirm = confirm;
	view->version = version;
}

void gsSlotsTouch(const struct GsSlotsView* view, int x, int y) {
	if (y >= STRIP_Y) {
		if (x >= 320 - BACK_W) {
			gsSlotsShow(SLOTS_CLOSED);
		}
		return;
	}
	int slot = y / 60 * 2 + (x >= CELL_W);
	if (!scanned || slot >= SLOTS || (view->mode == SLOTS_LOAD && !slots[slot].used)) {
		confirm = -1;
	} else if (confirm == slot || !slots[slot].used) {
		wanted = view->mode;
		wantedSlot = slot;
		confirm = -1;
	} else {
		confirm = slot;
	}
}

static void _drawSlot(struct GUIFont* font, const struct GsSlotsView* view, int i) {
	const struct Slot* slot = &slots[i];
	int x = (i & 1) * CELL_W;
	int y = CELL_Y(i);
	int h = i / 2 == 2 ? STRIP_Y - y : 60;
	char text[32];
	gsUiWindow(x, y, CELL_W, h);
	if (!slot->used) {
		gsUiText(font, x + CELL_W / 2, y + 34, GUI_ALIGN_HCENTER, view->mode == SLOTS_SAVE ? COL_TEXT : COL_OFF, "Vacía");
		return;
	}
	gsRect(x + 8, y + 9, IMAGE_W + 2, IMAGE_H + 2, COL_BLACK);
	if (slot->pictured) {
		ctrActivateTexture(&tex);
		ctrAddRectEx(0xFFFFFFFF, x + 9, y + 10, IMAGE_W, IMAGE_H, IMAGE_X(i), IMAGE_Y(i), IMAGE_W, IMAGE_H, 0);
		if (slot->info.place == PLACE_IN_BATTLE) {
			snprintf(text, sizeof(text), "%s", gsT("Combate"));
		} else {
			gsMapPlaceText(slot->info.place, text, sizeof(text));
		}
		gsUiText(font, x + 76, y + 19, GUI_ALIGN_LEFT, COL_TEXT, "%.*s", gsUiFit(font, text, 77), text);
		if (slot->info.level) {
			snprintf(text, sizeof(text), gsT("Nv %u"), slot->info.level);
			gsUiText(font, x + 76, y + 33, GUI_ALIGN_LEFT, COL_LABEL, "%s", slot->info.name);
			gsUiText(font, x + 152, y + 33, GUI_ALIGN_RIGHT, COL_LABEL, "%s", text);
		}
	} else {
		gsUiText(font, x + 76, y + 19, GUI_ALIGN_LEFT, COL_LABEL, "Sin imagen");
	}
	if (view->confirm == i) {
		gsUiText(font, x + 76, y + 47, GUI_ALIGN_LEFT, COL_GOLD, "¿Seguro?");
		gsUiSelected(x, y, CELL_W, h);
	} else if (slot->info.time) {
		time_t when = slot->info.time;
		struct tm tm;
		localtime_r(&when, &tm);
		strftime(text, sizeof(text), gsLangSpanish() ? "%d/%m  %H:%M" : "%m-%d  %H:%M", &tm);
		/* Dorada, la ultima que se guardo */
		gsUiText(font, x + 76, y + 47, GUI_ALIGN_LEFT, i == newest ? COL_GOLD : COL_TEXT, "%s", text);
	}
}

void gsSlotsDraw(struct GUIFont* font, const struct GsSlotsView* view, const char* note) {
	bool saving = view->mode == SLOTS_SAVE;
	int i;
	for (i = 0; i < SLOTS; ++i) {
		_drawSlot(font, view, i);
	}
	bool asking = view->confirm >= 0;
	gsUiNote(font, STRIP_Y, 320 - BACK_W, note || asking ? COL_GOLD : COL_TEXT, asking ? saving ? "Se cambiará por esta. Toca otra vez" : "Perderás lo no guardado. Toca otra vez" :
		note ? note : saving ? "Elige dónde guardar" : "Elige cuál cargar");
	gsUiBack(font, 320 - BACK_W, STRIP_Y, BACK_W, STRIP_H);
}
