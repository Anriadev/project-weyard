/* Los menus de mGBA (pausa, ajustes, archivos...) con el aspecto de los juegos y en el idioma de la ROM.
 * Los textos se traducen al dibujarlos: los originales tambien sirven de claves en config.ini.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include "gs-menu.h"

#include "gs-lang.h"
#include "gs-ui.h"

#include <mgba-util/gui.h>
#include <mgba-util/gui/menu.h>

#include <string.h>
#include <time.h>

#define HEAD_H 30
#define LIST_Y HEAD_H
#define LIST_H 183
#define ROWS_Y (LIST_Y + 7)
#define ROW_H 21
#define ROWS 8
#define SCROLL_W 24
#define FOOT_Y (LIST_Y + LIST_H)
#define FOOT_H 27
#define BACK_W 67

#define BOX_Y 60
#define BOX_H 116
#define BOX_BUTTON_Y (BOX_Y + 76)
#define BOX_BUTTON_W 112
#define BOX_BUTTON_H 28

static const char* const words[][2] = {
	/* Pausa */
	{ "Game Paused", "Pausa" },
	{ "Unpause", "Seguir jugando" },
	{ "Save state", "Guardar estado" },
	{ "Load state", "Cargar estado" },
	{ "Take screenshot", "Hacer una captura" },
	{ "Cheats", "Trucos" },
	{ "Configure", "Ajustes" },
	{ "Reset game", "Reiniciar el juego" },
	{ "Exit game", "Salir del juego" },
	{ "Autosave", "Guardado automático" },
	{ "State 1", "Estado 1" },
	{ "State 2", "Estado 2" },
	{ "State 3", "Estado 3" },
	{ "State 4", "Estado 4" },
	{ "State 5", "Estado 5" },
	{ "State 6", "Estado 6" },
	{ "State 7", "Estado 7" },
	{ "State 8", "Estado 8" },
	{ "State 9", "Estado 9" },
	/* Avisos */
	{ "Loading...", "Cargando..." },
	{ "Load failed!", "No se pudo abrir" },
	{ "The tower saves by itself", "La torre se guarda sola" },
	{ "No cheats in the tower", "En la torre no hay trucos" },
	{ "Reading folder...", "Leyendo la carpeta..." },
	{ "Reset the game?", "¿Reiniciar el juego?" },
	{ "Load this state?", "¿Cargar este estado?" },
	{ "Unsaved progress will be lost", "Perderás lo que no hayas guardado" },
	/* Ajustes */
	{ "Off", "No" },
	{ "On", "Sí" },
	{ "Frameskip", "Saltar fotogramas" },
	{ "Show framerate", "Mostrar los FPS" },
	{ "Show status OSD", "Mostrar avisos" },
	{ "Autosave state", "Guardado automático" },
	{ "Autoload state", "Cargar al abrir" },
	{ "Mute", "Silencio" },
	{ "Mute while fast forwarding", "Silencio en avance rápido" },
	{ "Use BIOS if found", "Usar la BIOS si está" },
	{ "Select GBA BIOS path", "Elegir la BIOS de GBA" },
	{ "Select GB BIOS path", "Elegir la BIOS de GB" },
	{ "Select GBC BIOS path", "Elegir la BIOS de GBC" },
	{ "Select SGB BIOS path", "Elegir la BIOS de SGB" },
	{ "GB palette", "Paleta de GB" },
	{ "Interframe blending", "Mezclar fotogramas" },
	{ "Enable SGB features", "Funciones de SGB" },
	{ "Enable SGB borders", "Bordes de SGB" },
	{ "Crop SGB borders", "Recortar bordes de SGB" },
	{ "Remap controls", "Cambiar los botones" },
	{ "Sync", "Sincronía" },
	{ "Loose (faster, can tear)", "Libre (más rápida)" },
	{ "Strict (slower, less input lag)", "Estricta (menos retraso)" },
	{ "Screen mode", "Pantalla" },
	{ "Pixel-Accurate/Bottom", "Original, abajo" },
	{ "Aspect-Ratio Fit/Bottom", "Ampliada, abajo" },
	{ "Stretched/Bottom", "Estirada, abajo" },
	{ "Pixel-Accurate/Top", "Original, arriba" },
	{ "Aspect-Ratio Fit/Top", "Ampliada, arriba" },
	{ "Stretched/Top", "Estirada, arriba" },
	{ "Filtering", "Filtro" },
	{ "Bilinear (smoother)", "Suave" },
	{ "Bilinear (pixelated)", "Intermedio" },
	{ "Bilinear (ultrasharp)", "Nítido" },
	{ "Screen darkening", "Oscurecer la imagen" },
	{ "None", "No" },
	{ "Dark", "Oscura" },
	{ "Very dark", "Muy oscura" },
	{ "Grayed", "Grisácea" },
	{ "Camera", "Cámara" },
	{ "Inner", "Interior" },
	{ "Outer", "Exterior" },
	{ "Save", "Guardar" },
	{ "Cancel", "Cancelar" },
	/* Botones */
	{ "Remap keys", "Cambiar los botones" },
	{ "Game keys:", "En el juego" },
	{ "Interface keys:", "En los menús" },
	{ "Unmapped", "Ninguno" },
	{ "Right", "Derecha" },
	{ "Left", "Izquierda" },
	{ "Up", "Arriba" },
	{ "Down", "Abajo" },
	{ "D-Pad Right", "Cruceta derecha" },
	{ "D-Pad Left", "Cruceta izquierda" },
	{ "D-Pad Up", "Cruceta arriba" },
	{ "D-Pad Down", "Cruceta abajo" },
	{ "C-Stick Right", "Palanca C derecha" },
	{ "C-Stick Left", "Palanca C izquierda" },
	{ "C-Stick Up", "Palanca C arriba" },
	{ "C-Stick Down", "Palanca C abajo" },
	{ "Increase solar brightness", "Más luz solar" },
	{ "Decrease solar brightness", "Menos luz solar" },
	{ "Fast forward (held)", "Avance rápido (mantener)" },
	{ "Fast forward (toggle)", "Avance rápido (alternar)" },
	{ "Mute (toggle)", "Silencio (alternar)" },
	/* Trucos */
	{ "Edit cheat", "Editar truco" },
	{ "View cheat", "Ver truco" },
	{ "Enable", "Activado" },
	{ "Add line", "Añadir línea" },
	{ "View lines", "Ver las líneas" },
	{ "Rename", "Cambiar el nombre" },
	{ "Delete", "Borrar" },
	{ "Back", "Volver" },
	{ "Add new cheat set", "Añadir un truco" },
	/* Archivos */
	{ "Select file", "Elegir archivo" },
	{ "(Up)", "Carpeta anterior" },
};

/* En ingles valen los originales */
static const char* _translate(const char* text) {
	size_t i;
	if (!gsLangSpanish()) {
		return text;
	}
	for (i = 0; i < sizeof(words) / sizeof(*words); ++i) {
		if (!strcmp(words[i][0], text)) {
			return words[i][1];
		}
	}
	return text;
}

static const char* _title(const struct GUIMenu* menu, size_t i, const struct GUIMenuItem* item) {
	if (!strcmp(menu->title, "Select file") && i) {
		return item->title;
	}
	if (!strcmp(menu->title, "Remap keys") && GUIVariantIsUInt(item->data)) {
		/* Aqui son acciones, no botones */
		switch (item->data.v.u) {
		case GUI_INPUT_SELECT + 1:
			return gsT("Elegir");
		case GUI_INPUT_CANCEL + 1:
			return gsT("Abrir o cerrar el menú");
		}
	}
	return _translate(item->title);
}

/* De una ruta larga interesa el final */
static const char* _tail(struct GUIFont* font, const char* text, int room) {
	while (*text && gsUiWidth(font, text, strlen(text)) > room) {
		do {
			++text;
		} while ((*text & 0xC0) == 0x80);
	}
	return text;
}

static void _drawHead(struct GUIParams* params, const char* title) {
	char clock[8];
	time_t t = time(0);
	struct tm tm;
	localtime_r(&t, &tm);
	strftime(clock, sizeof(clock), "%H:%M", &tm);
	gsUiWindow(0, 0, 320, HEAD_H);
	gsUiTitle(params->font, 12, 19, GUI_ALIGN_LEFT, COL_TEXT, title);
	gsUiText(params->font, 308, 19, GUI_ALIGN_RIGHT, COL_TEXT, "%s", clock);
	int battery = params->batteryState ? params->batteryState() : BATTERY_NOT_PRESENT;
	if (battery != BATTERY_NOT_PRESENT) {
		gsUiBar(230, 13, 30, battery & BATTERY_VALUE, 100);
		gsUiText(params->font, 224, 19, GUI_ALIGN_RIGHT, battery & BATTERY_CHARGING ? COL_GOLD : COL_LABEL, "Batería");
	}
}

static void _drawMenu(struct GUIParams* params, const struct GUIMenu* menu, const struct GUIMenuState* state) {
	struct GUIFont* font = params->font;
	size_t size = GUIMenuItemListSize(&menu->items);
	bool scroll = size > ROWS;
	int w = scroll ? 320 - SCROLL_W : 320;
	bool states = false;
	size_t i;
	gsUiClear(320);
	_drawHead(params, _translate(menu->title));
	gsUiWindow(0, LIST_Y, w, LIST_H);
	for (i = state->start; i < size && i < state->start + ROWS; ++i) {
		const struct GUIMenuItem* item = GUIMenuItemListGetConstPointer(&menu->items, i);
		int y = ROWS_Y + (i - state->start) * ROW_H;
		const char* value = item->validStates && item->validStates[item->state] ? _translate(item->validStates[item->state]) : NULL;
		int room = w - 28;
		if (i == menu->index) {
			gsUiPanel(5, y, w - 10, ROW_H, BTN_LIT);
			states = value && !item->readonly;
		}
		if (value) {
			int right = w - 26;
			int width = gsUiWidth(font, value, strlen(value));
			gsUiText(font, right, y + 15, GUI_ALIGN_RIGHT, i == menu->index ? COL_TEXT : COL_LABEL, "%s", value);
			if (i == menu->index) {
				gsUiArrow(right - width - 11, y + 6, false);
				gsUiArrow(right + 4, y + 6, true);
			}
			room = right - width - 28;
		}
		const char* title = _title(menu, i, item);
		gsUiText(font, 14, y + 15, GUI_ALIGN_LEFT, item->readonly ? COL_GOLD : COL_TEXT, "%.*s", gsUiFit(font, title, room), title);
	}
	if (scroll) {
		int track = ROWS * ROW_H;
		int thumb = track * ROWS / size;
		if (thumb < 16) {
			thumb = 16;
		}
		gsUiWindow(w, LIST_Y, SCROLL_W, LIST_H);
		gsUiPanel(w + 5, ROWS_Y + (track - thumb) * state->start / (size - ROWS), SCROLL_W - 10, thumb, BTN_ON);
	}
	const char* hint = states ? "Izquierda y derecha: cambiar" : "A: elegir    B: volver";
	if (menu->subtitle) {
		hint = _tail(font, menu->subtitle, 320 - BACK_W - 22);
	}
	gsUiNote(font, FOOT_Y, 320 - BACK_W, COL_LABEL, hint);
	gsUiBack(font, 320 - BACK_W, FOOT_Y, BACK_W, FOOT_H);
}

static int _buttonX(int button, int buttons) {
	if (buttons != (GUI_MESSAGE_BOX_OK | GUI_MESSAGE_BOX_CANCEL)) {
		return 160 - BOX_BUTTON_W / 2;
	}
	return button == GUI_MESSAGE_BOX_OK ? 40 : 168;
}

static void _drawMessage(struct GUIParams* params, const char* text, const char* detail, int percent, int buttons) {
	struct GUIFont* font = params->font;
	gsUiClear(320);
	gsUiWindow(0, BOX_Y, 320, BOX_H);
	gsUiTitle(font, 160, BOX_Y + 34, GUI_ALIGN_HCENTER, COL_TEXT, _translate(text));
	if (detail) {
		gsUiText(font, 160, BOX_Y + 56, GUI_ALIGN_HCENTER, COL_LABEL, "%s", _tail(font, _translate(detail), 296));
	}
	if (percent >= 0) {
		gsUiBar(60, BOX_Y + 78, 200, percent, 100);
	}
	if (buttons & GUI_MESSAGE_BOX_OK) {
		gsUiButton(font, _buttonX(GUI_MESSAGE_BOX_OK, buttons), BOX_BUTTON_Y, BOX_BUTTON_W, BOX_BUTTON_H, BTN_ON, "A: aceptar");
	}
	if (buttons & GUI_MESSAGE_BOX_CANCEL) {
		gsUiButton(font, _buttonX(GUI_MESSAGE_BOX_CANCEL, buttons), BOX_BUTTON_Y, BOX_BUTTON_W, BOX_BUTTON_H, BTN_ON, "B: cancelar");
	}
}

static int _messageButton(unsigned x, unsigned y, int buttons) {
	int button;
	if (y < BOX_BUTTON_Y || y >= BOX_BUTTON_Y + BOX_BUTTON_H) {
		return 0;
	}
	for (button = GUI_MESSAGE_BOX_OK; button <= GUI_MESSAGE_BOX_CANCEL; button <<= 1) {
		unsigned left = _buttonX(button, buttons);
		if ((buttons & button) && x >= left && x < left + BOX_BUTTON_W) {
			return button;
		}
	}
	return 0;
}

void gsMenuInit(void) {
	static const struct GUIMenuSkin skin = {
		.top = ROWS_Y,
		.rowHeight = ROW_H,
		.rows = ROWS,
		.listWidth = 320 - SCROLL_W,
		.backX = 320 - BACK_W,
		.backY = FOOT_Y,
		.drawMenu = _drawMenu,
		.drawMessage = _drawMessage,
		.messageButton = _messageButton,
	};
	GUIMenuSetSkin(&skin);
}
