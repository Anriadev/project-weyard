/* Lugares de los mapas del mundo de Golden Sun 1 y 2 (proyecto GoldenSun3DS). Sacado de las
 * tablas de entradas y salidas de esos mapas; ver docs/RAM_MAP.md.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include "gs-mapdata.h"

/* { numero del nombre, x, y en el dibujo, marcas de visitado (255: siempre) }. Primero los pueblos y los faros, al final lo menos importante. */
static const struct GsWorldPlace places1[] = {
	{ 10, 93, 48, { 3 } }, /* Vale */
	{ 16, 103, 62, { 5 } }, /* Vault */
	{ 20, 146, 48, { 8 } }, /* Bilibin */
	{ 24, 189, 48, { 11 } }, /* Kolima */
	{ 31, 107, 12, { 17 } }, /* Imil */
	{ 34, 113, 8, { 19 } }, /* Mercury Lighthouse */
	{ 37, 222, 62, { 20 } }, /* Fuchin Temple */
	{ 40, 202, 78, { 23 } }, /* Xian */
	{ 42, 171, 63, { 25 } }, /* Altin */
	{ 44, 164, 68, { 27 } }, /* Lama Temple */
	{ 50, 88, 85, { 32 } }, /* Kalay */
	{ 53, 105, 45, { 34 } }, /* Lunpa */
	{ 63, 47, 90, { 40 } }, /* Tolbi */
	{ 81, 76, 111, { 51 } }, /* Suhalla */
	{ 90, 111, 113, { 55 } }, /* Lalivero */
	{ 92, 117, 125, { 56 } }, /* Venus Lighthouse Entry */
	{ 18, 140, 47, { 7 } }, /* Goma Cave */
	{ 25, 203, 54, { 12 } }, /* Kolima Bridge */
	{ 26, 178, 41, { 13 } }, /* Kolima Forest */
	{ 29, 125, 22, { 15 } }, /* Bilibin Cave */
	{ 39, 218, 74, { 22 } }, /* Mogall Forest */
	{ 41, 174, 67, { 24 } }, /* Alpine Crossing */
	{ 43, 165, 66, { 26 } }, /* Altin Peak */
	{ 45, 140, 79, { 28 } }, /* Lamakan Desert */
	{ 54, 103, 47, { 35 } }, /* West Lunpa Cave */
	{ 56, 78, 88, { 36 } }, /* Kalay Docks */
	{ 59, 45, 32, { 39 } }, /* Crossbone Isle */
	{ 72, 44, 78, { 43 } }, /* Altmiller Cave */
	{ 73, 49, 105, { 44 } }, /* Gondowan Passage */
	{ 76, 86, 99, { 47 } }, /* Gondowan Cave */
	{ 79, 78, 121, { 50 } }, /* Suhalla Desert */
	{ 82, 110, 134, { 52 } }, /* Gateway Cave */
	{ 83, 105, 130, { 52 } }, /* Suhalla Gate */
	{ 87, 111, 111, { 54 } }, /* Road to Babi Lighthouse */
	{ 17, 136, 52, { 6 } }, /* Goma Cave Entrance */
	{ 22, 167, 53, { 10 } }, /* Bilibin Barricade */
	{ 28, 119, 26, { 16 } }, /* Bilibin Cave Entrance */
	{ 58, 53, 91, { 38 } }, /* Tolbi Docks */
	{ 74, 81, 83, { 45 } }, /* Kalay Tunnel Entrance */
};

#define TOWNS1 16

static const struct GsWorldPlace places2[] = {
	{ 8, 259, 212, { 255 } }, /* Daila */
	{ 12, 260, 264, { 9 } }, /* Madra */
	{ 19, 310, 306, { 14 } }, /* Mikasalla */
	{ 20, 359, 297, { 15 } }, /* Garoh */
	{ 24, 337, 255, { 20 } }, /* Alhafra */
	{ 28, 207, 241, { 23 } }, /* Naribwe */
	{ 30, 213, 199, { 27 } }, /* Kibombo */
	{ 40, 404, 268, { 33 } }, /* Yallam */
	{ 43, 485, 217, { 36 } }, /* Apojii Islands */
	{ 47, 427, 125, { 38 } }, /* Izumo */
	{ 51, 299, 134, { 40 } }, /* Champa */
	{ 55, 380, 168, { 45 } }, /* Lemuria */
	{ 58, 178, 178, { 48 } }, /* Gondowan Settlement */
	{ 59, 60, 131, { 49 } }, /* Hesperia Settlement */
	{ 64, 130, 104, { 56, 57, 58 } }, /* Shaman Village */
	{ 67, 133, 191, { 54 } }, /* Contigo */
	{ 69, 110, 174, { 55 } }, /* Jupiter Lighthouse */
	{ 70, 197, 117, { 59 } }, /* Loho */
	{ 72, 206, 12, { 62 } }, /* Prox */
	{ 78, 204, 2, { 84 } }, /* Mars Lighthouse */
	{ 6, 264, 196, { 255 } }, /* Idejima */
	{ 9, 259, 224, { 4 } }, /* Kandorean Temple */
	{ 10, 274, 214, { 90 } }, /* Shrine of the Sea God */
	{ 11, 272, 236, { 6 } }, /* Dehkan Plateau */
	{ 15, 273, 255, { 12, 13 } }, /* Osenia Cliffs */
	{ 21, 332, 268, { 19, 32 } }, /* Yampi Desert */
	{ 23, 350, 282, { 16 } }, /* Air's Rock */
	{ 27, 215, 260, { 22 } }, /* Gondowan Cliffs */
	{ 29, 206, 214, { 25 } }, /* Kibombo Mountains */
	{ 41, 391, 290, { 35 } }, /* Taopo Swamp */
	{ 45, 431, 130, { 39 } }, /* Gaia Rock */
	{ 46, 489, 218, { 37 } }, /* Aqua Rock */
	{ 52, 372, 175, { 42, 43, 120 } }, /* Sea of Time */
	{ 53, 314, 126, { 41 } }, /* Ankohl Ruins */
	{ 56, 225, 316, { 46 } }, /* Tundaria Tower */
	{ 60, 192, 69, { 50 } }, /* Kalt Island */
	{ 61, 198, 181, { 51 } }, /* Magma Rock */
	{ 62, 109, 210, { 53 } }, /* Atteka Inlet */
	{ 71, 197, 31, { 62 } }, /* Northern Reaches */
	{ 73, 264, 245, { 83 } }, /* Indra Cavern */
	{ 74, 335, 287, { 82 } }, /* Osenia Cavern */
	{ 75, 225, 86, { 89 } }, /* Angara Cavern */
	{ 76, 141, 244, { 88 } }, /* Atteka Cavern */
	{ 79, 389, 59, { 87 } }, /* Treasure Isle */
	{ 14, 266, 258, { 22 } }, /* Madra Drawbridge */
	{ 34, 285, 241, { 8 } }, /* East Indra Shore */
	{ 35, 228, 213, { 28 } }, /* West Indra Islet */
	{ 36, 396, 340, { 29 } }, /* E Tundaria Islet */
	{ 37, 341, 203, { 30 } }, /* N Osenia Islet */
	{ 38, 339, 149, { 31 } }, /* SE Angara Islet */
	{ 39, 433, 180, { 32 } }, /* Sea of Time Islet */
	{ 57, 35, 283, { 47 } }, /* SW Atteka Islet */
	{ 63, 119, 111, { 56, 57, 58 } }, /* Shaman Village Cave */
};

#define TOWNS2 20

const struct GsWorldPlace* gsWorldPlaces(int game, int* count, int* towns) {
	*count = game == 1 ? sizeof(places1) / sizeof(*places1) : sizeof(places2) / sizeof(*places2);
	*towns = game == 1 ? TOWNS1 : TOWNS2;
	return game == 1 ? places1 : places2;
}
