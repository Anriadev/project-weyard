/* Aspecto comun de la interfaz de GoldenSun3DS: ventanas, botones, iconos y textos, con el
 * estilo de los menus de los juegos. Lo que es dibujo de los juegos se lee de la ROM.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#ifndef GS_UI_H
#define GS_UI_H

#include <3ds.h>
#include <citro3d.h>

#include <mgba-util/gui/font.h>

#include "gs-skin.h"

/* Colores en formato ABGR */
#define COL_BLACK 0xFF000000
#define COL_TEXT 0xFFFFFFFF
#define COL_GOLD 0xFF73EBFF
#define COL_LABEL 0xFFEFD69C
#define COL_OFF 0xFFC6AE84
#define COL_BAD 0xFF8C9CFF
#define COL_GOOD 0xFF9CFFA5

enum GsButton {
	BTN_ON,
	BTN_OFF, /* ahora no hace nada */
	BTN_LIT, /* elegido, o esperando que se confirme */
	BTN_RED, /* luchar, o algo sin vuelta atras */
	BTN_GREEN, /* comprar, curar, usar */
	BTN_GOLD, /* un premio espera */
};

enum GsOrb {
	ORB_FULL,
	ORB_RING,
	ORB_NONE,
};

bool gsUiInit(void);
void gsUiDeinit(void);

/* Prepara letra, iconos y retratos. Si la ROM no es una version conocida se usa la letra de la
 * consola y no hay iconos. menus: solo lo que necesita la pantalla inicial. */
void gsUiLoadGame(int game, const u8* rom, size_t size, bool menus);
/* true si la letra y los iconos de menu estan listos */
bool gsUiSkinned(void);

void gsRect(int x, int y, int w, int h, u32 color);
/* Fondo negro de toda la pantalla */
void gsUiClear(int w);
void gsUiWindow(int x, int y, int w, int h);
/* Marco dorado de la ventana elegida */
void gsUiSelected(int x, int y, int w, int h);
/* Surco que separa dos partes de una ventana */
void gsUiGroove(int x, int y, int h);
void gsUiLine(int x, int y, int w);
void gsUiPanel(int x, int y, int w, int h, enum GsButton state);
void gsUiButton(struct GUIFont* font, int x, int y, int w, int h, enum GsButton state, const char* text);
/* Ventana de una linea, para avisos */
void gsUiNote(struct GUIFont* font, int y, int w, u32 color, const char* text);
void gsUiBar(int x, int y, int w, int value, int max);

void gsUiCommand(enum GsCommand command, int x, int y, bool bright);
void gsUiItem(unsigned icon, int x, int y);
void gsUiSpell(unsigned icon, int x, int y, bool bright);
/* Al doble de su tamaño, 32 x 32 */
void gsUiItemBig(unsigned icon, int x, int y);
void gsUiSpellBig(unsigned icon, int x, int y);
/* Apagado, si bright es false */
void gsUiItemDim(unsigned icon, int x, int y, bool bright);
/* Solo la sombra */
void gsUiItemShadow(unsigned icon, int x, int y);
void gsUiSpellShadow(unsigned icon, int x, int y);
void gsUiCommandBig(enum GsCommand command, int x, int y, bool bright);
/* Volver a la pagina anterior, con su flecha */
void gsUiBack(struct GUIFont* font, int x, int y, int w, int h);
/* Redondel rojo con una admiracion: hay algo que hacer ahi. Centrado en x, y. */
void gsUiBadge(int x, int y);
/* Marca verde de hecho, de 8 x 7 */
void gsUiCheck(int x, int y);
/* Sala de piedra con marco, para que los enemigos tengan donde estar */
void gsUiScene(int x, int y, int w, int h);
/* Boton con un icono del menu a la izquierda del texto */
void gsUiIconButton(struct GUIFont* font, int x, int y, int w, int h, enum GsButton state, enum GsCommand icon, const char* text);
void gsUiOrb(int element, enum GsOrb kind, int x, int y);
/* La E de equipado, para la esquina de un icono */
void gsUiEquipped(int x, int y);
/* Donde esta el grupo: la cara de Isaac (0) o de Felix (1), centrada ahi. Apagada, donde estuvo. */
void gsUiHead(int hero, int x, int y, bool strong);
/* Tesoro sin coger, centrado ahi */
void gsUiGem(int x, int y);
/* Dibujo de combate de un enemigo, de pie en el centro del hueco y encogido si no cabe; dark: solo su
 * sombra. Se guardan los GS_UI_ENEMIES ultimos: en una pantalla no puede haber mas. */
#define GS_UI_ENEMIES 16
void gsUiEnemy(const u8* rom, size_t size, int game, int enemy, int x, int y, int w, int h, bool dark);
/* Flecha de pagina anterior o siguiente */
void gsUiArrow(int x, int y, bool right);
/* side menor de 32: el centro del retrato, sin encogerlo */
void gsUiFace(struct GUIFont* font, int id, int x, int y, int side);
/* El retrato entero, encogido */
void gsUiFaceSmall(struct GUIFont* font, int id, int x, int y, int side);

/* Textura de 16 bits por punto: x, y contados desde arriba a la izquierda */
void gsUiTexel(C3D_Tex* tex, int x, int y, u16 color);

/* y: por debajo de las letras. Con sombra, como en los juegos. */
void gsUiText(struct GUIFont* font, int x, int y, enum GUIAlignment align, u32 color, const char* format, ...);
/* La letra grande de los dialogos */
void gsUiTitle(struct GUIFont* font, int x, int y, enum GUIAlignment align, u32 color, const char* text);
int gsUiWidth(struct GUIFont* font, const char* text, size_t length);
/* Cuantas letras de text caben */
int gsUiFit(struct GUIFont* font, const char* text, int room);

#endif
