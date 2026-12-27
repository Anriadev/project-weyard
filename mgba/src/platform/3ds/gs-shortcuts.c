/* Psinergias de cada personaje y pestaña Partida: guardar, cargar y avance rapido (proyecto GoldenSun3DS).
 *
 * Para lanzar una Psinergia se usa el atajo L del propio juego: se apunta en el la Psinergia
 * elegida, se pulsa L por quien juega y se devuelve el atajo que hubiera. Asi es el juego quien
 * comprueba los PP, el lugar y el objetivo, igual que si se hubiera asignado desde su menu.
 * Direcciones: ver docs/RAM_MAP.md.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include "gs-shortcuts.h"
#include "gs-backups.h"
#include "gs-djinn.h"
#include "gs-heal.h"
#include "gs-items.h"
#include "gs-transfer.h"

#include <mgba/core/config.h>
#include <mgba/core/core.h>
#include <mgba/core/serialize.h>
#include <mgba/internal/gba/gba.h>
#include <mgba-util/gui/font.h>
#include <mgba-util/vfs.h>

#include "gs-lang.h"
#include "gs-region.h"
#include "gs-text.h"
#include "gs-tower.h"
#include "gs-ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define EWRAM 0x02000000
#define MEMBERS 8
#define MEMBER_STRIDE 0x14C
#define OFF_HP 0x38
#define OFF_PP 0x3A
#define OFF_PSYNERGY 0x58
#define PSYNERGY_SLOTS 32
#define FLAGS 0x60
#define JOINED_FLAGS 0x40
#define FLAG_BATTLE 0x08
#define FLAG_SCENE 0x10
#define FLAG_MENU 0x40

/* Desde el bloque de estado */
#define STATE_MAP 0x1A
#define STATE_KEYS 0x58
#define STATE_SHORTCUT 0x60
#define MAP_WORLD 1

#define SPELL_IDS 734 /* las del segundo juego; el primero tiene 519 */
#define SPELL_MOVE 140

#define FAST_EXTRA 1

/* Fotogramas: soltar todo, mantener L y esperar antes de devolver el atajo */
#define CAST_RELEASE 4
#define CAST_HOLD 8
#define CAST_TAIL 8
#define NOTICE_MS 2500

#define PER_PAGE 6
#define SPELL_W 156
#define SPELL_H 28
#define SPELL_X(I) (4 + ((I) & 1) * 156)
#define SPELL_Y(I) (93 + ((I) >> 1) * 28)
#define STRIP_Y 179
#define STRIP_H 27
#define SHORT_W 67
#define PAGE_X 186 /* "Mas"; a su derecha, "Volver" */
#define STAR_W 32

/* Filas de la pestaña Partida */
#define QUICK_ROWS 5 /* la ultima, solo en el segundo juego */
#define BACKUPS_W 128 /* boton de las copias, en la franja de abajo; lo tapan los avisos */
#define ACTION_W 102
#define ACTION_X 208

enum { PLACE_FIELD, PLACE_WORLD, PLACE_BATTLE, PLACE_BUSY };

enum {
	NOTE_NONE,
	NOTE_CAST,
	NOTE_NO_PP,
	NOTE_NO_FIELD,
	NOTE_FULL,
	NOTE_SAVED,
	NOTE_SAVE_FAILED,
	NOTE_LOADED,
	NOTE_LOAD_FAILED,
	NOTE_NO_SAVE,
	NOTE_TRANSFER_CONFIRM,
	NOTE_TRANSFERRED,
	NOTE_TRANSFER_FAILED,
};

static const char* const notes[] = {
	[NOTE_CAST] = "Lanzando...",
	[NOTE_NO_PP] = "Sin PP o sin PV",
	[NOTE_NO_FIELD] = "No se lanza desde aquí",
	[NOTE_FULL] = "Ya hay seis favoritas",
	[NOTE_SAVED] = "Partida guardada",
	[NOTE_SAVE_FAILED] = "No se pudo guardar",
	[NOTE_LOADED] = "Partida cargada",
	[NOTE_LOAD_FAILED] = "No se pudo cargar",
	[NOTE_NO_SAVE] = "Aún no has guardado",
	[NOTE_TRANSFER_CONFIRM] = "Guarda antes, por si acaso. Toca otra vez",
	[NOTE_TRANSFERRED] = "Hecho. Guarda la partida en el juego",
	[NOTE_TRANSFER_FAILED] = "Ahora no se puede. Prueba caminando",
};

static bool enabled = false;
static bool known = false; /* se conocen las tablas de Psinergia de esta version */
static u32 membersBase;
static u32 stateBase;
static u32 nameBase;
static unsigned spellIds;
static u8 spellField[SPELL_IDS];
static u8 spellCost[SPELL_IDS];
static u8 spellElement[SPELL_IDS];
static u16 spellIcon[SPELL_IDS];
static char names[SPELL_IDS][20];

static int page = 0;
static bool fast = false;
static int screen = 0;
static bool wantScreen = false;
static int notice = NOTE_NONE;
static u64 noticeEnd = 0;

static struct {
	u8 member;
	u16 spell;
} favorites[GS_FAVORITES];
static int favoriteCount = 0;
static bool favoritesChanged = false;
static int forgotten = -1; /* una que ahora nadie puede usar: es la que deja sitio */
static bool marking = false;

static u16 wantCast = 0;
static int castFrame = 0; /* 0: no se esta lanzando nada */
static u16 castKey;
static u16 oldShortcut;

static unsigned _u16(const u8* p) {
	return p[0] | (p[1] << 8);
}

static void _notice(int note) {
	notice = note;
	noticeEnd = osGetTime() + NOTICE_MS;
}

static void _readSpells(int game, const u8* rom, size_t romSize) {
	u32 table = gsRegionData(rom, game, game == 2 ? 0xB7C14 : 0x7EE58);
	u32 size = game == 2 ? 12 : 16;
	u32 field = game == 2 ? 6 : 12;
	unsigned i;
	known = false;
	spellIds = game == 2 ? SPELL_IDS : 519;
	if (!rom || romSize < table + size * spellIds) {
		return;
	}
	for (i = 0; i < spellIds; ++i) {
		const u8* p = &rom[table + i * size];
		spellElement[i] = p[2] & 3;
		spellIcon[i] = _u16(p + 4);
		spellCost[i] = p[9];
		spellField[i] = p[field];
	}
	/* Mover es la numero 1 de campo y cuesta 2 PP; si no, esta ROM tiene otra tabla */
	known = spellField[SPELL_MOVE] == 1 && spellCost[SPELL_MOVE] == 2;
}

void gsShortcutsLoadGame(struct mCore* core, int game, unsigned spellNames, const u8* rom, size_t romSize, bool keep) {
	enabled = game != 0;
	fast = false;
	wantCast = 0;
	castFrame = 0;
	gsSlotsLoadGame(core, game);
	if (!enabled) {
		return;
	}
	membersBase = game == 2 ? 0x520 : 0x500;
	stateBase = game == 2 ? 0x420 : 0x400;
	nameBase = spellNames;
	if (keep) {
		return;
	}
	page = 0;
	marking = false;
	notice = NOTE_NONE;
	memset(names, 0, sizeof(names));
	known = false;
	if (spellNames) {
		_readSpells(game, rom, romSize);
	}
}

void gsSpellsReload(int game, const u8* rom, size_t romSize) {
	if (enabled && nameBase) {
		_readSpells(game, rom, romSize);
	}
}

static void _endCast(struct mCore* core) {
	if (castFrame) {
		core->rawWrite16(core, EWRAM + stateBase + STATE_SHORTCUT, -1, oldShortcut);
		castFrame = 0;
	}
}

void gsShortcutsPause(struct mCore* core) {
	if (enabled) {
		_endCast(core);
	}
	fast = false;
	wantCast = 0;
}

static int _place(const u8* ram) {
	if (ram[FLAGS] & FLAG_BATTLE) {
		return PLACE_BATTLE;
	}
	if (ram[FLAGS] & (FLAG_SCENE | FLAG_MENU)) {
		return PLACE_BUSY;
	}
	/* En el mapa del mundo el juego usa L y R para otra cosa */
	return _u16(&ram[stateBase + STATE_MAP]) == MAP_WORLD ? PLACE_WORLD : PLACE_FIELD;
}

static void _startCast(struct mCore* core, const u8* ram) {
	castKey = _u16(&ram[stateBase + STATE_KEYS]);
	/* Tiene que ser una sola tecla de las diez de la consola */
	if (_place(ram) != PLACE_FIELD || !castKey || castKey > 0x200 || (castKey & (castKey - 1))) {
		return;
	}
	oldShortcut = _u16(&ram[stateBase + STATE_SHORTCUT]);
	core->rawWrite16(core, EWRAM + stateBase + STATE_SHORTCUT, -1, wantCast);
	castFrame = 1;
	_notice(NOTE_CAST);
}

uint16_t gsShortcutsInput(struct mCore* core, uint16_t keys) {
	if (!enabled) {
		return keys;
	}
	if (notice && osGetTime() >= noticeEnd) {
		notice = NOTE_NONE;
	}

	int slot;
	enum GsSlotsMode asked = gsSlotsRun(core, &slot);
	if (asked) {
		/* Nada a medias dentro de lo que se guarda, ni sobre lo que se carga */
		_endCast(core);
		wantCast = 0;
	}
	if (asked == SLOTS_SAVE) {
		_notice(gsSlotsSave(core, slot) ? NOTE_SAVED : NOTE_SAVE_FAILED);
	}
	if (asked == SLOTS_LOAD) {
		gsDjinnCancel();
		gsItemsCancel();
		gsHealCancel();
		gsTransferCancel();
		gsTowerCancel();
		bool done = gsSlotsLoad(core, slot);
		if (done) {
			gsSlotsShow(SLOTS_CLOSED);
		}
		_notice(done ? NOTE_LOADED : NOTE_LOAD_FAILED);
	}

	if (gsBackupsRun(core)) {
		/* El juego empieza de cero: nada de lo que estuviera a medias vale */
		castFrame = 0;
		wantCast = 0;
		fast = false;
		notice = NOTE_NONE;
		gsDjinnCancel();
		gsItemsCancel();
		gsHealCancel();
		gsTransferCancel();
		gsTowerCancel();
	}

	if (!castFrame && !wantCast) {
		int done = gsTransferRun(core);
		if (done) {
			_notice(done > 0 ? NOTE_TRANSFERRED : NOTE_TRANSFER_FAILED);
		}
	}
	if (gsTowerInside()) {
		wantCast = 0;
	}
	if (wantCast && !castFrame) {
		size_t size = 0;
		const u8* ram = core->getMemoryBlock(core, GBA_REGION_EWRAM, &size);
		if (ram && size > stateBase + STATE_SHORTCUT + 2) {
			_startCast(core, ram);
		}
		wantCast = 0;
	}
	if (castFrame) {
		if (castFrame <= CAST_RELEASE) {
			keys = 0;
		} else if (castFrame <= CAST_RELEASE + CAST_HOLD) {
			keys = castKey;
		} else {
			keys = 0;
		}
		if (++castFrame > CAST_RELEASE + CAST_HOLD + CAST_TAIL) {
			_endCast(core);
		}
	}

	if (gsShortcutsFast()) {
		/* Fotogramas de mas sin dibujar; el siguiente se dibuja como siempre */
		struct GBA* gba = core->board;
		int i;
		core->setKeys(core, keys);
		for (i = 0; i < FAST_EXTRA; ++i) {
			gba->video.frameskipCounter = 1;
			core->runFrame(core);
		}
		gba->video.frameskipCounter = 0;
	}
	return keys;
}

int gsShortcutsScreen(int current) {
	screen = wantScreen ? (current + 1) % 3 : current;
	wantScreen = false;
	return screen;
}

bool gsShortcutsFast(void) {
	return fast || gsTowerBooting();
}

bool gsShortcutsCasting(void) {
	return castFrame || wantCast;
}

void gsSpellsReset(void) {
	page = 0;
	marking = false;
}

static struct GsSpell _spell(const u8* p, int member, unsigned id) {
	int hp = (s16) _u16(p + OFF_HP);
	int pp = (s16) _u16(p + OFF_PP);
	return (struct GsSpell) {
		.id = id,
		.member = member,
		.element = spellElement[id],
		.cost = spellCost[id],
		.icon = spellIcon[id],
		.field = spellField[id],
		.heal = gsHealSpell(id),
		.usable = hp > 0 && pp >= spellCost[id],
	};
}

static int _favorite(int member, unsigned spell) {
	int i;
	for (i = 0; i < favoriteCount; ++i) {
		if (favorites[i].member == member && favorites[i].spell == spell) {
			return i;
		}
	}
	return -1;
}

static void _dropFavorite(int at) {
	--favoriteCount;
	memmove(&favorites[at], &favorites[at + 1], (favoriteCount - at) * sizeof(favorites[0]));
	favoritesChanged = true;
}

static void _toggleFavorite(int member, unsigned spell) {
	int at = _favorite(member, spell);
	if (at >= 0) {
		_dropFavorite(at);
	} else if (favoriteCount == GS_FAVORITES && forgotten < 0) {
		_notice(NOTE_FULL);
	} else {
		if (favoriteCount == GS_FAVORITES) {
			_dropFavorite(forgotten);
			forgotten = -1;
		}
		favorites[favoriteCount].member = member;
		favorites[favoriteCount].spell = spell;
		++favoriteCount;
		favoritesChanged = true;
	}
}

static const char* _favoritesKey(void) {
	return gsTowerOpened() ? "gsFavoritesTower" : membersBase == 0x520 ? "gsFavorites2" : "gsFavorites1";
}

void gsFavoritesLoad(const struct mCoreConfig* config) {
	/* Personaje y Psinergia, por parejas: "0.140 3.30" */
	const char* text = enabled ? mCoreConfigGetValue(config, _favoritesKey()) : NULL;
	favoriteCount = 0;
	favoritesChanged = false;
	while (text && *text && favoriteCount < GS_FAVORITES) {
		char* end;
		unsigned long member = strtoul(text, &end, 10);
		if (end == text || *end != '.') {
			break;
		}
		text = end + 1;
		unsigned long spell = strtoul(text, &end, 10);
		if (end == text) {
			break;
		}
		text = end;
		if (member < MEMBERS && spell && spell < SPELL_IDS && _favorite(member, spell) < 0) {
			favorites[favoriteCount].member = member;
			favorites[favoriteCount].spell = spell;
			++favoriteCount;
		}
	}
}

void gsFavoritesSave(struct mCoreConfig* config) {
	char text[GS_FAVORITES * 8 + 1] = "";
	int length = 0;
	int i;
	if (!favoritesChanged || !enabled) {
		return;
	}
	favoritesChanged = false;
	for (i = 0; i < favoriteCount; ++i) {
		length += snprintf(&text[length], sizeof(text) - length, "%s%u.%u", i ? " " : "", favorites[i].member, favorites[i].spell);
	}
	mCoreConfigSetValue(config, _favoritesKey(), text);
	mCoreConfigSave(config);
}

/* Al cambiar de clase puede dejar de saberla: vuelve a salir cuando la recupere */
static bool _knows(const u8* ram, int at) {
	const u8* p = &ram[membersBase + favorites[at].member * MEMBER_STRIDE + OFF_PSYNERGY];
	int i;
	for (i = 0; i < PSYNERGY_SLOTS && (_u16(p + i * 4) & 0x3FFF) != favorites[at].spell; ++i) {}
	return i < PSYNERGY_SLOTS && favorites[at].spell < spellIds && (ram[JOINED_FLAGS] >> favorites[at].member & 1);
}

void gsFavoritesRead(const u8* ram, struct GsFavoritesView* view) {
	int i;
	memset(view, 0, sizeof(*view));
	view->place = _place(ram);
	view->notice = notice <= NOTE_NO_FIELD ? notice : NOTE_NONE;
	for (i = 0; known && i < favoriteCount; ++i) {
		if (!_knows(ram, i)) {
			continue;
		}
		view->spells[view->count++] = _spell(&ram[membersBase + favorites[i].member * MEMBER_STRIDE], favorites[i].member, favorites[i].spell);
	}
}

/* true si es de curar y hay que elegir a quien */
static bool _use(const struct GsSpell* spell, int place) {
	if (spell->heal) {
		return place == PLACE_FIELD || place == PLACE_WORLD;
	}
	if (!spell->field) {
		_notice(NOTE_NO_FIELD);
	} else if (place == PLACE_FIELD) {
		if (spell->usable) {
			wantCast = (spell->member << 10) | spell->id;
		} else {
			_notice(NOTE_NO_PP);
		}
	}
	return false;
}

/* Con relieve apagado, las que ahora no se pueden lanzar */
static bool _off(const struct GsSpell* spell, int place) {
	return (spell->field || spell->heal) && (!spell->usable || !(place == PLACE_FIELD || (spell->heal && place == PLACE_WORLD)));
}

/* Con una sola, media pantalla */
static int _favoriteX(const struct GsFavoritesView* view, int i) {
	return i * 320 / (view->count > 1 ? view->count : 2);
}

bool gsFavoritesTouch(const struct GsFavoritesView* view, int x, int* member, unsigned* spell) {
	int i;
	for (i = 0; i < view->count && x >= _favoriteX(view, i + 1); ++i) {}
	if (i == view->count || !_use(&view->spells[i], view->place)) {
		return false;
	}
	*member = view->spells[i].member;
	*spell = view->spells[i].id;
	return true;
}

void gsFavoritesDraw(struct GUIFont* font, const struct GsFavoritesView* view) {
	int i;
	for (i = 0; i < view->count; ++i) {
		const struct GsSpell* spell = &view->spells[i];
		const char* name = gsSpellsName(spell->id);
		bool off = _off(spell, view->place);
		int x = _favoriteX(view, i);
		int w = _favoriteX(view, i + 1) - x;
		int room = w - 62;
		gsUiPanel(x, FAVORITES_Y, w, 29, off ? BTN_OFF : BTN_ON);
		/* Quien la lanza, cual es y, si cabe, su nombre */
		gsUiFace(font, spell->member, x + 4, FAVORITES_Y + 6, 17);
		gsUiSpell(spell->icon, x + 22, FAVORITES_Y + 6, !off);
		if (gsUiWidth(font, name, strlen(name)) <= room) {
			gsUiText(font, x + 42, FAVORITES_Y + 19, GUI_ALIGN_LEFT, off ? COL_OFF : COL_TEXT, "%s", name);
		}
		gsUiText(font, x + w - (w > 100 ? 9 : 5), FAVORITES_Y + 19, GUI_ALIGN_RIGHT, spell->usable ? COL_TEXT : COL_BAD, "%u", spell->cost);
	}
	if (view->count == 1) {
		gsUiWindow(160, FAVORITES_Y, 160, 29);
		gsUiText(font, 240, FAVORITES_Y + 19, GUI_ALIGN_HCENTER, COL_LABEL, "Favoritas");
	}
	if (view->notice) {
		/* Tapa un momento el nombre del sitio */
		gsUiWindow(0, 0, 184, 31);
		gsUiText(font, 12, 20, GUI_ALIGN_LEFT, COL_GOLD, "%s", notes[view->notice]);
	}
}

static void _star(int x, int y, u32 color) {
	static const u16 rows[9] = { 0x010, 0x010, 0x038, 0x1FF, 0x0FE, 0x07C, 0x07C, 0x0EE, 0x082 };
	int i, j, end;
	for (i = 0; i < 9; ++i) {
		for (j = 0; j < 9; j = end + 1) {
			for (end = j; end < 9 && rows[i] >> end & 1; ++end) {}
			if (end > j) {
				gsRect(x + j, y + i, end - j, 1, color);
			}
		}
	}
}

void gsSpellsRead(const u8* ram, int member, struct GsSpellsView* view) {
	const u8* p = &ram[membersBase + member * MEMBER_STRIDE];
	int i, round;
	memset(view, 0, sizeof(*view));
	/* Primero las que hacen algo al tocarlas */
	for (round = 0; known && round < 2; ++round) {
		for (i = 0; i < PSYNERGY_SLOTS; ++i) {
			unsigned id = _u16(p + OFF_PSYNERGY + i * 4) & 0x3FFF;
			bool heal = id < spellIds && gsHealSpell(id);
			if (!id || id >= spellIds || (spellField[id] || heal ? 0 : 1) != round) {
				continue;
			}
			if (_favorite(member, id) >= 0) {
				view->marked |= 1u << view->count;
			}
			view->spells[view->count++] = _spell(p, member, id);
		}
	}
	if (page * PER_PAGE >= view->count) {
		page = 0;
	}
	view->page = page;
	view->marking = marking;
	forgotten = -1;
	for (i = 0; i < favoriteCount; ++i) {
		if (!_knows(ram, i)) {
			forgotten = i;
		}
	}
	view->favorites = favoriteCount;
	view->place = _place(ram);
	view->notice = notice <= NOTE_FULL ? notice : NOTE_NONE;
}

/* Las que se pueden lanzar van delante: basta con mirar la primera */
static bool _canMark(const struct GsSpellsView* view) {
	return view->count && (view->spells[0].field || view->spells[0].heal);
}

static int _starX(const struct GsSpellsView* view) {
	return (view->count > PER_PAGE ? PAGE_X : PAGE_X + SHORT_W) - STAR_W;
}

unsigned gsSpellsTouch(const struct GsSpellsView* view, int x, int y) {
	int i;
	if (y >= STRIP_Y) {
		if (x >= PAGE_X && x < PAGE_X + SHORT_W && view->count > PER_PAGE) {
			page = (view->page + 1) % ((view->count + PER_PAGE - 1) / PER_PAGE);
		} else if (_canMark(view) && x >= _starX(view) && x < _starX(view) + STAR_W) {
			marking = !marking;
		}
		return 0;
	}
	for (i = 0; i < PER_PAGE && view->page * PER_PAGE + i < view->count; ++i) {
		if (x < SPELL_X(i) || x >= SPELL_X(i) + SPELL_W || y < SPELL_Y(i) || y >= SPELL_Y(i) + SPELL_H) {
			continue;
		}
		const struct GsSpell* spell = &view->spells[view->page * PER_PAGE + i];
		if (view->marking && (spell->field || spell->heal)) {
			_toggleFavorite(spell->member, spell->id);
			return 0;
		}
		return _use(spell, view->place) ? spell->id : 0;
	}
	return 0;
}

bool gsSpellsCanCast(const u8* ram, unsigned id) {
	return known && id < spellIds && spellField[id] && _place(ram) == PLACE_FIELD;
}

void gsSpellsCast(int member, unsigned id) {
	wantCast = (member << 10) | id;
}

int gsSpellsIcon(unsigned id) {
	return known && id < spellIds ? spellIcon[id] : 0;
}

int gsSpellsElement(unsigned id) {
	return known && id < spellIds ? spellElement[id] : 0;
}

const char* gsSpellsName(unsigned id) {
	char* name = names[id % SPELL_IDS];
	if (!name[0] && (!gsTextRead(nameBase + id, name, sizeof(names[id])) || !name[0])) {
		snprintf(name, sizeof(names[id]), gsT("Psinergia %u"), id);
	}
	return name;
}

void gsSpellsDraw(struct GUIFont* font, const struct GsSpellsView* view) {
	static const char* const places[] = {
		[PLACE_FIELD] = "Toca una para usarla",
		[PLACE_WORLD] = "En el mundo no se puede",
		[PLACE_BATTLE] = "En combate no se puede",
		[PLACE_BUSY] = "Ahora no se puede",
	};
	const struct GsSpell* spells = &view->spells[view->page * PER_PAGE];
	int count = view->count - view->page * PER_PAGE;
	bool pages = view->count > PER_PAGE;
	int i;
	if (count > PER_PAGE) {
		count = PER_PAGE;
	}
	gsUiWindow(0, SPELL_Y(0) - 4, 320, SPELL_H * 3 + 7);
	for (i = 0; i < count; ++i) {
		const struct GsSpell* spell = &spells[i];
		int x = SPELL_X(i);
		int y = SPELL_Y(i);
		/* Con relieve, solo las que se lanzan desde aqui */
		bool marked = view->marked >> (view->page * PER_PAGE + i) & 1;
		bool off = !view->marking && _off(spell, view->place);
		if (spell->field || spell->heal) {
			gsUiPanel(x, y, SPELL_W, SPELL_H, view->marking && marked ? BTN_LIT : off ? BTN_OFF : BTN_ON);
		}
		gsUiSpell(spell->icon, x + 7, y + 6, !off);
		if (marked) {
			_star(x + 17, y + 15, COL_BLACK);
			_star(x + 16, y + 14, COL_GOLD);
		}
		gsUiText(font, x + 28, y + 18, GUI_ALIGN_LEFT, off ? COL_OFF : COL_TEXT, "%s", gsSpellsName(spell->id));
		gsUiOrb(spell->element, ORB_FULL, x + 117, y + 9);
		gsUiText(font, x + 148, y + 18, GUI_ALIGN_RIGHT, spell->usable ? COL_TEXT : COL_BAD, "%u", spell->cost);
	}
	if (!count) {
		gsUiText(font, 160, 138, GUI_ALIGN_HCENTER, COL_TEXT, known ? "Aún no sabe Psinergias" : "Psinergias: solo con el juego en inglés");
	}
	const char* text = view->notice ? notes[view->notice] : !count ? "" : spells[0].field || (spells[0].heal && view->place != PLACE_WORLD) ? places[view->place] :
		spells[0].heal ? "Aquí solo se puede curar" : "Solo de combate";
	char chosen[40];
	if (view->marking && !view->notice) {
		snprintf(chosen, sizeof(chosen), gsT("Para el mapa: %i de 6"), view->favorites);
		text = chosen;
	}
	if (_canMark(view)) {
		int x = _starX(view);
		gsUiNote(font, STRIP_Y, x, view->notice || view->marking ? COL_GOLD : COL_TEXT, text);
		gsUiPanel(x, STRIP_Y, STAR_W, STRIP_H, view->marking ? BTN_LIT : BTN_ON);
		_star(x + 13, STRIP_Y + 10, COL_BLACK);
		_star(x + 12, STRIP_Y + 9, view->marking || view->marked ? COL_GOLD : COL_TEXT);
	} else {
		gsUiNote(font, STRIP_Y, pages ? PAGE_X : PAGE_X + SHORT_W, view->notice ? COL_GOLD : COL_TEXT, text);
	}
	if (pages) {
		char more[16];
		snprintf(more, sizeof(more), gsT("Más %i/%i"), view->page + 1, (view->count + PER_PAGE - 1) / PER_PAGE);
		gsUiButton(font, PAGE_X, STRIP_Y, SHORT_W, STRIP_H, BTN_ON, more);
	}
}

void gsQuickRead(const u8* ram, struct GsQuickView* view) {
	memset(view, 0, sizeof(*view));
	view->notice = notice > NOTE_FULL ? notice : NOTE_NONE;
	view->saved = gsSlotsAny();
	gsSlotsRead(&view->slots);
	view->fast = fast;
	view->screen = screen;
	view->transfer = gsTransferState(ram);
	view->transferLevel = gsTransferLevel();
	view->transferConfirm = notice == NOTE_TRANSFER_CONFIRM;
	view->replaced = gsBackupsReplaced();
}

static int _quickRows(const struct GsQuickView* view) {
	return view->transfer == TRANSFER_NONE ? QUICK_ROWS - 1 : QUICK_ROWS;
}

static int _quickY(int rows, int i) {
	return i * STRIP_Y / rows;
}

void gsQuickTouch(const struct GsQuickView* view, int x, int y) {
	if (gsTowerOpened()) {
		if (y >= 0 && y < STRIP_Y / 2) {
			fast = !fast;
		} else if (y >= 0 && y < STRIP_Y) {
			wantScreen = true;
		}
		return;
	}
	if (view->slots.mode) {
		notice = NOTE_NONE;
		gsSlotsTouch(&view->slots, x, y);
		return;
	}
	if (y >= STRIP_Y && !view->notice && x >= 320 - BACKUPS_W) {
		gsBackupsShow(true);
	}
	if (y < 0 || y >= STRIP_Y) {
		return;
	}
	int action = y * _quickRows(view) / STRIP_Y;
	if (action == 0) {
		gsSlotsShow(SLOTS_SAVE);
		notice = NOTE_NONE;
	} else if (action == 2) {
		fast = !fast;
	} else if (action == 3) {
		wantScreen = true;
	} else if (action == 4) {
		if (view->transfer != TRANSFER_READY && view->transfer != TRANSFER_DONE) {
			return;
		}
		if (view->transferConfirm) {
			gsTransferAsk();
			notice = NOTE_NONE;
		} else {
			_notice(NOTE_TRANSFER_CONFIRM);
		}
	} else if (!view->saved) {
		_notice(NOTE_NO_SAVE);
	} else {
		gsSlotsShow(SLOTS_LOAD);
		notice = NOTE_NONE;
	}
}

void gsQuickDraw(struct GUIFont* font, const struct GsQuickView* view) {
	static const char* const screens[3] = { "Tamaño original", "Ampliada", "Estirada, sin bordes" };
	static const char* const transfers[] = {
		[TRANSFER_NONE] = "",
		[TRANSFER_NO_SAVE] = "No hay partida suya",
		[TRANSFER_UNFINISHED] = "Termínalo y guarda",
		[TRANSFER_TOO_LATE] = "Su grupo ya está contigo",
		[TRANSFER_DONE] = "Ya pasaste la partida",
	};
	char found[48];
	if (view->slots.mode) {
		gsSlotsDraw(font, &view->slots, view->notice ? notes[view->notice] : NULL);
		return;
	}
	bool can = view->transfer == TRANSFER_READY || view->transfer == TRANSFER_DONE;
	snprintf(found, sizeof(found), gsT("%s, nivel %i"), gsTransferName(), view->transferLevel);
	const struct {
		const char* title;
		const char* text;
		const char* button;
		enum GsButton state;
		enum GsCommand icon;
	} rows[QUICK_ROWS] = {
		{ "Guardar", "Seis ranuras, con imagen", "Guardar", BTN_ON, CMD_SAVE },
		{ "Cargar", view->saved ? "Vuelve a una de las ranuras" : "Aún no has guardado", "Cargar", view->saved ? BTN_ON : BTN_OFF, CMD_CONTINUE },
		{ "Avance rápido", view->fast ? "Encendido" : "Acelera el juego", view->fast ? "Parar" : "Acelerar", view->fast ? BTN_LIT : BTN_ON, CMD_FAST },
		{ "Pantalla", screens[view->screen], "Ajustar", BTN_ON, CMD_SCREEN },
		{ "Golden Sun 1", view->transfer == TRANSFER_READY ? found : transfers[view->transfer], view->transferConfirm ? "¿Seguro?" : "Pasar partida", view->transferConfirm ? BTN_LIT : can ? BTN_ON : BTN_OFF, CMD_STATUS },
	};
	/* En la torre no hay ranuras, ni copias, ni partida que pasar */
	bool tower = gsTowerOpened();
	int first = tower ? 2 : 0;
	int count = tower ? 2 : _quickRows(view);
	int i;
	for (i = first; i < first + count; ++i) {
		int y = _quickY(count, i - first);
		int h = _quickY(count, i - first + 1) - y;
		gsUiWindow(0, y, 320, h);
		gsUiCommand(rows[i].icon, 14, y + (h - GS_COMMAND_SIDE) / 2, true);
		gsUiTitle(font, 50, y + h / 2 - 2, GUI_ALIGN_LEFT, COL_TEXT, rows[i].title);
		gsUiText(font, 50, y + h / 2 + 12, GUI_ALIGN_LEFT, COL_LABEL, "%s", rows[i].text);
		gsUiButton(font, ACTION_X, y + (h - 27) / 2, ACTION_W, 27, rows[i].state, rows[i].button);
	}
	if (view->notice) {
		gsUiNote(font, STRIP_Y, 320, COL_GOLD, notes[view->notice]);
		return;
	}
	if (tower) {
		gsUiNote(font, STRIP_Y, 320, COL_TEXT, "La torre se guarda sola");
		return;
	}
	gsUiNote(font, STRIP_Y, 320 - BACKUPS_W, view->replaced ? COL_GOLD : COL_TEXT, view->replaced ? "Otra partida: ve a las copias" : "Guarda también en el juego");
	gsUiButton(font, 320 - BACKUPS_W, STRIP_Y, BACKUPS_W, STRIP_H, BTN_ON, "Copias de seguridad");
}
