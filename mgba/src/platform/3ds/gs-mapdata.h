/* Lectura de los mapas de Golden Sun 1 y 2 desde la memoria y la ROM.
 * No depende de la consola: se puede compilar y probar en un PC.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#ifndef GS_MAPDATA_H
#define GS_MAPDATA_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { GS_WORLD_MAP_INDEX = 1 };

/* Memoria del juego; los punteros apuntan a la del emulador */
struct GsMemory {
	const uint8_t* ewram; /* 256 KiB */
	const uint8_t* iwram; /* 32 KiB */
	const uint8_t* vram;  /* 96 KiB */
	const uint8_t* io;
	const uint8_t* palette;
	const uint8_t* rom;
	size_t romSize;
};

/* Zona en la que esta el grupo. Medidas en pixeles del juego. */
struct GsZone {
	int left, top, width, height;
	int x, y; /* donde esta el grupo */
	bool drawable; /* sus graficos estan ahora mismo en la memoria de video */
	bool busy; /* dialogo, tienda...: mejor no volver a pintar si no hace falta */
	int layers;
	int blended; /* capa translucida (luces, niebla); -1 si no hay */
	int front, behind; /* pesos de la mezcla, sobre 16 */
	uint32_t grid[3]; /* de delante hacia atras: primer bloque de cada capa */
	uint32_t tiles[3];
	uint16_t colors[256]; /* RGB565; [0] es el fondo */
};

struct GsWorldPicture {
	int width, height; /* 0 si no se ha podido encontrar */
};

/* game: 1 o 2. Busca en la ROM lo que hace falta. */
void gsMapDataInit(const struct GsMemory* memory, int game);

/* true si el grupo esta en el mapa del mundo; x, y quedan en pixeles del dibujo del mundo */
bool gsMapOnWorld(const struct GsMemory* memory, int* x, int* y);

bool gsMapReadZone(const struct GsMemory* memory, struct GsZone* zone);
/* Cambia cuando el grupo pasa a otra zona */
uint32_t gsMapZoneKey(const struct GsMemory* memory, const struct GsZone* zone);
uint16_t gsMapZonePixel(const struct GsMemory* memory, const struct GsZone* zone, int x, int y);

/* Numero de mensaje con el nombre del lugar, contado desde el primero; -1 si no se sabe */
int gsMapPlaceName(const struct GsMemory* memory);

/* Primer juego: sucesos con tesoro sin coger, de la lista que usa ahora mismo la zona. Cambia con
 * la historia: la misma vasija puede estar vacia hasta mas adelante. */
int gsMapTreasures(const struct GsMemory* memory, uint8_t* ids, int max);

/* Donde estan los sucesos con esos numeros; false en found, los que no estan en el mapa cargado.
 * En las zonas, en pixeles del juego; en el mapa del mundo, en los del dibujo. */
struct GsMapEvent {
	int x, y;
	bool found;
};
void gsMapFindEvents(const struct GsMemory* memory, const uint8_t* ids, int count, struct GsMapEvent* out);

/* Lugares del mapa del mundo; los towns primeros son pueblos y faros */
struct GsWorldPlace {
	uint8_t name; /* contado desde el primer nombre de lugar */
	int16_t x, y; /* en el dibujo */
	uint8_t seen[3]; /* marcas GS_SEEN_FLAGS + n que el juego enciende al pisarlo; 0: no hay mas */
};
#define GS_SEEN_FLAGS 0x180
#define GS_SEEN_ALWAYS 255
const struct GsWorldPlace* gsWorldPlaces(int game, int* count, int* towns);

struct GsWorldPicture gsMapWorldSize(void);
/* Descomprime el dibujo del mundo y entrega cada punto a put() */
bool gsMapWorldDecode(const struct GsMemory* memory, void (*put)(void* context, int x, int y, uint16_t color), void* context);

/* Descompresores del juego: true solo si salen exactamente size bytes. El segundo lee antes el
 * indicador de formato. */
bool gsUnpackBytes(const uint8_t* in, uint32_t inSize, uint8_t* out, uint32_t size);
/* El formato por bits, sin saber cuanto va a salir: devuelve los bytes escritos, o 0 si falla */
uint32_t gsUnpackSome(const uint8_t* in, uint32_t inSize, uint8_t* out, uint32_t max);
bool gsUnpack(const uint8_t* in, uint32_t inSize, uint8_t* out, uint32_t size);

#endif
