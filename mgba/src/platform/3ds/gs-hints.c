/* Pistas de donde esta cada Djinn (proyecto GoldenSun3DS).
 * Lo que va entre corchetes son nombres del juego: se leen de la ROM, en su idioma.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include "gs-hints.h"

#include "gs-lang.h"
#include "gs-region.h"
#include "gs-text.h"

#include <stdio.h>
#include <string.h>

#define FIRST_GAME 7

enum Word { WORD_PLACE, WORD_SPELL, WORD_ITEM };

static const struct {
	const char* name;
	enum Word kind;
	unsigned id; /* en su lista de textos */
} words[] = {
	{ "Air's Rock", WORD_PLACE, 23 },
	{ "Altin Peak", WORD_PLACE, 43 },
	{ "Altmiller Cave", WORD_PLACE, 72 },
	{ "Ancient Lemuria", WORD_PLACE, 54 },
	{ "Apojii Islands", WORD_PLACE, 18 },
	{ "Aqua Rock", WORD_PLACE, 46 },
	{ "Atteka Inlet", WORD_PLACE, 62 },
	{ "Babi Lighthouse", WORD_PLACE, 84 },
	{ "Bilibin", WORD_PLACE, 20 },
	{ "Contigo", WORD_PLACE, 67 },
	{ "Crossbone Isle", WORD_PLACE, 59 },
	{ "Daila", WORD_PLACE, 8 },
	{ "Dancing Idol", WORD_ITEM, 451 },
	{ "Dehkan Plateau", WORD_PLACE, 11 },
	{ "Force", WORD_SPELL, 142 },
	{ "Frost", WORD_SPELL, 24 },
	{ "Fuchin Temple", WORD_PLACE, 37 },
	{ "Gabomba Catacombs", WORD_PLACE, 32 },
	{ "Gabomba Statue", WORD_PLACE, 31 },
	{ "Gaia Rock", WORD_PLACE, 45 },
	{ "Garoh", WORD_PLACE, 20 },
	{ "Goma Cave", WORD_PLACE, 18 },
	{ "Gondowan Cliffs", WORD_PLACE, 27 },
	{ "Growth", WORD_SPELL, 12 },
	{ "Halt", WORD_SPELL, 145 },
	{ "Healing Fungus", WORD_ITEM, 448 },
	{ "Hesperia Settlement", WORD_PLACE, 59 },
	{ "Imil", WORD_PLACE, 31 },
	{ "Islet Cave", WORD_PLACE, 77 },
	{ "Izumo", WORD_PLACE, 47 },
	{ "Jupiter Lighthouse", WORD_PLACE, 69 },
	{ "Kalay", WORD_PLACE, 50 },
	{ "Kalay Docks", WORD_PLACE, 56 },
	{ "Kalt Island", WORD_PLACE, 60 },
	{ "Kandorean Temple", WORD_PLACE, 9 },
	{ "Kibombo Mountains", WORD_PLACE, 29 },
	{ "Kolima", WORD_PLACE, 24 },
	{ "Kolima Forest", WORD_PLACE, 26 },
	{ "Lalivero", WORD_PLACE, 90 },
	{ "Lamakan Desert", WORD_PLACE, 45 },
	{ "Lemuria", WORD_PLACE, 55 },
	{ "Lift", WORD_SPELL, 143 },
	{ "Loho", WORD_PLACE, 70 },
	{ "Lunpa Fortress", WORD_PLACE, 78 },
	{ "Madra", WORD_PLACE, 12 },
	{ "Magma Rock", WORD_PLACE, 61 },
	{ "Mars Lighthouse", WORD_PLACE, 78 },
	{ "Mercury Lighthouse", WORD_PLACE, 34 },
	{ "Mikasalla", WORD_PLACE, 19 },
	{ "Mogall Forest", WORD_PLACE, 39 },
	{ "Naribwe", WORD_PLACE, 28 },
	{ "Prox", WORD_PLACE, 72 },
	{ "Reveal", WORD_SPELL, 144 },
	{ "Sand", WORD_SPELL, 139 },
	{ "Sea of Time", WORD_PLACE, 52 },
	{ "Shaman Village", WORD_PLACE, 64 },
	{ "Shaman Village Cave", WORD_PLACE, 63 },
	{ "Shrine of the Sea God", WORD_PLACE, 10 },
	{ "Suhalla Desert", WORD_PLACE, 79 },
	{ "Suhalla Gate", WORD_PLACE, 83 },
	{ "Taopo Swamp", WORD_PLACE, 41 },
	{ "Teleport", WORD_SPELL, 156 },
	{ "Tolbi", WORD_PLACE, 63 },
	{ "Treasure Isle", WORD_PLACE, 79 },
	{ "Trial Road", WORD_PLACE, 65 },
	{ "Tundaria Tower", WORD_PLACE, 56 },
	{ "Vale", WORD_PLACE, 10 },
	{ "Vault", WORD_PLACE, 16 },
	{ "Whirlwind", WORD_SPELL, 78 },
	{ "Xian", WORD_PLACE, 35 },
	{ "Yampi Desert", WORD_PLACE, 21 },
	{ "Yampi Desert Cave", WORD_PLACE, 22 },
};

struct Hint {
	const char* place;
	const char* how;
};

static const struct Hint hints[4][18] = {
	{
		{ "Junto a [Vale]", "Se une al salir del pueblo, al principio" },
		{ "[Kolima]", "Entra por detrás de la casa de al lado" },
		{ "[Mogall Forest]", "Tras el puzle de los troncos" },
		{ "Al noroeste de [Lamakan Desert]", "En una islita del mundo; busca pelea" },
		{ "[Vault]", "Toca la campana; [Reveal] junto a las tumbas" },
		{ "[Kalay Docks]", "Tras el derrumbe; se llega desde [Tolbi]" },
		{ "[Crossbone Isle]", "En la sexta planta; usa [Halt]" },
		{ "Cerca de [Daila]", "En el mundo; se une sin pelear" },
		{ "Al este de [Madra]", "En el mundo; da vueltas y busca pelea" },
		{ "[Gabomba Statue]", "Dentro de la estatua" },
		{ "[Gabomba Catacombs]", "Bajo la estatua" },
		{ "[Taopo Swamp]", "Dentro del pantano" },
		{ "[Islet Cave], [Sea of Time]", "Tras el encargo de la tortuga" },
		{ "Al noreste de [Shaman Village Cave]", "En un bosquecillo del mundo; busca pelea" },
		{ "[Contigo]", "En el pueblo" },
		{ "[Atteka Inlet]", "Hace falta [Lift]" },
		{ "[Prox]", "En el pueblo" },
		{ "[Yampi Desert Cave]", "Hace falta [Teleport]" },
	},
	{
		{ "[Mercury Lighthouse]", "Viene con Mia" },
		{ "[Mercury Lighthouse]", "Detrás de una de las cascadas" },
		{ "[Xian]", "Habla con la chica del agua y usa [Frost]" },
		{ "[Altin Peak]", "Abajo, tras el puzle de las vagonetas" },
		{ "Al noroeste de [Tolbi]", "En el mundo, tras dos puentes; busca pelea" },
		{ "[Lunpa Fortress]", "Vence al hijo de Donpa y habla con el padre" },
		{ "[Suhalla Gate]", "Baja por el tercer tobogán" },
		{ "[Kandorean Temple]", "Dentro del templo" },
		{ "Al noreste de [Mikasalla]", "En el mundo; da vueltas y busca pelea" },
		{ "Viene con Piers", "Lo tiene cuando se une al grupo" },
		{ "Viene con Piers", "Lo tiene cuando se une al grupo" },
		{ "Al suroeste de [Naribwe]", "En el mundo, tras dos puentes; busca pelea" },
		{ "[Aqua Rock]", "En el interior" },
		{ "[Ancient Lemuria]", "Por el muelle oeste de [Lemuria]" },
		{ "[Kalt Island]", "Al este de Tundaria" },
		{ "[Shaman Village Cave]", "Dentro de la cueva" },
		{ "[Mars Lighthouse]", "Dentro del faro" },
		{ "[Islet Cave], [Sea of Time]", "Hace falta [Teleport]" },
	},
	{
		{ "[Goma Cave]", "Mueve un pilar abajo para saltar hasta él" },
		{ "[Imil]", "En la cueva helada; empuja el muñeco" },
		{ "Al norte de [Xian]", "En una isla redonda del mundo; busca pelea" },
		{ "[Kalay]", "Túnel al noreste, tras una estatua" },
		{ "[Tolbi]", "Afueras, a la derecha; [Growth] y [Frost]" },
		{ "[Suhalla Desert]", "Usa [Reveal] junto a la cornisa" },
		{ "[Lalivero]", "Por los tejados, encima de la posada" },
		{ "[Dehkan Plateau]", "Por el camino de la meseta" },
		{ "[Mikasalla]", "En el pueblo" },
		{ "[Gondowan Cliffs]", "Por el camino de los acantilados" },
		{ "[Madra]", "Lleva el [Healing Fungus] al anciano" },
		{ "[Izumo]", "Entrega el [Dancing Idol] tras [Gaia Rock]" },
		{ "[Tundaria Tower]", "Dentro de la torre" },
		{ "Al oeste de Atteka", "En un bosque del mundo; busca pelea" },
		{ "[Hesperia Settlement]", "En el poblado" },
		{ "[Contigo]", "Hace falta [Force]" },
		{ "[Magma Rock]", "En el interior" },
		{ "[Mars Lighthouse]", "Dentro del faro" },
	},
	{
		{ "[Bilibin]", "Al este; [Whirlwind] descubre una cueva" },
		{ "[Kolima Forest]", "En las ramas altas de Tret, por fuera" },
		{ "[Fuchin Temple]", "En la prueba del templo" },
		{ "[Lamakan Desert]", "Usa [Reveal] en los círculos de piedras" },
		{ "[Vale]", "Cueva tras la valla rota; [Lift] y [Halt]" },
		{ "[Altmiller Cave]", "Puzle de pilares; usa [Frost]" },
		{ "[Babi Lighthouse]", "En los túneles de la entrada; usa [Growth]" },
		{ "[Shrine of the Sea God]", "Dentro del templo" },
		{ "[Yampi Desert]", "Por el camino del desierto" },
		{ "[Garoh]", "Habla con Maha de día, tras [Air's Rock]" },
		{ "[Kibombo Mountains]", "Por el camino de las montañas" },
		{ "[Apojii Islands]", "Tras [Gaia Rock]; hace falta [Sand]" },
		{ "Al suroeste de [Tundaria Tower]", "En el mundo; da vueltas y busca pelea" },
		{ "[Shaman Village]", "Después de [Trial Road]" },
		{ "[Jupiter Lighthouse]", "Dentro del faro" },
		{ "[Trial Road]", "Al final del todo" },
		{ "[Loho]", "Después de [Magma Rock]" },
		{ "[Treasure Isle]", "Dentro de la isla" },
	},
};

/* Lugares sacados de los muñecos de los mapas (ver docs/RAM_MAP.md) */
static const struct GsWhere order1[] = {
	{ 0, 0, { 2 } }, /* Flint */
	{ 2, 0, { 18 } }, /* Forge */
	{ 3, 0, { 20, 22 } }, /* Gust */
	{ 0, 1, { 24 } }, /* Granite */
	{ 2, 1, { 31, 32 } }, /* Fever */
	{ 1, 0, { 34 } }, /* Fizz */
	{ 1, 1, { 34 } }, /* Sleet */
	{ 3, 1, { 26, 27 } }, /* Breeze */
	{ 1, 2, { 35, 40 } }, /* Mist */
	{ 3, 2, { 37, 38 } }, /* Zephyr */
	{ 0, 2, { 39 } }, /* Quartz */
	{ 2, 2, { 2 } }, /* Corona */
	{ 1, 3, { 43 } }, /* Spritz */
	{ 3, 3, { 45 } }, /* Smog */
	{ 0, 3, { 2 } }, /* Vine */
	{ 0, 4, { 16 } }, /* Sap */
	{ 2, 3, { 50, 74, 75 } }, /* Scorch */
	{ 3, 4, { 10, 46, 47 } }, /* Kite */
	{ 0, 5, { 56 } }, /* Ground */
	{ 1, 4, { 2 } }, /* Hail */
	{ 2, 4, { 63 } }, /* Ember */
	{ 3, 5, { 72 } }, /* Squall */
	{ 1, 5, { 78 } }, /* Tonic */
	{ 0, 6, { 59, 61 } }, /* Bane */
	{ 2, 5, { 79 } }, /* Flash */
	{ 1, 6, { 82, 83 } }, /* Dew */
	{ 3, 6, { 84, 86, 87, 88 } }, /* Luff */
	{ 2, 6, { 90 } }, /* Torch */
};

static const struct GsWhere order2[] = {
	{ 0, 7, { 2 } }, /* Echo */
	{ 1, 7, { 9 } }, /* Fog */
	{ 3, 7, { 10 } }, /* Breath */
	{ 0, 8, { 2 } }, /* Iron */
	{ 2, 7, { 11 } }, /* Cannon */
	{ 1, 8, { 2 } }, /* Sour */
	{ 2, 8, { 19 } }, /* Spark */
	{ 3, 8, { 21 } }, /* Blitz */
	{ 3, 9, { 20 } }, /* Ether */
	{ 2, 9, { 27 } }, /* Kindle */
	{ 1, 11, { 2 } }, /* Chill */
	{ 3, 10, { 29 } }, /* Waft */
	{ 0, 9, { 31 } }, /* Steel */
	{ 0, 10, { 32 } }, /* Mud */
	{ 2, 10, { 12 } }, /* Char */
	{ 1, 9, { 0 } }, /* Spring */
	{ 1, 10, { 0 } }, /* Shade */
	{ 0, 11, { 41 } }, /* Flower */
	{ 1, 12, { 46 } }, /* Steam */
	{ 3, 11, { 18, 43 } }, /* Haze */
	{ 2, 11, { 47 } }, /* Coal */
	{ 1, 13, { 54 } }, /* Rime */
	{ 3, 12, { 2 } }, /* Wheeze */
	{ 2, 12, { 56 } }, /* Reflux */
	{ 1, 14, { 60 } }, /* Gel */
	{ 2, 14, { 59 } }, /* Tinder */
	{ 2, 13, { 2 } }, /* Core */
	{ 0, 13, { 2 } }, /* Petra */
	{ 1, 15, { 63 } }, /* Eddy */
	{ 3, 13, { 64 } }, /* Aroma */
	{ 3, 15, { 65 } }, /* Gasp */
	{ 0, 15, { 62, 66 } }, /* Geode */
	{ 0, 14, { 67 } }, /* Salt */
	{ 2, 15, { 67 } }, /* Shine */
	{ 3, 14, { 69 } }, /* Whorl */
	{ 2, 16, { 61 } }, /* Fury */
	{ 3, 16, { 70 } }, /* Lull */
	{ 0, 16, { 72 } }, /* Mold */
	{ 2, 17, { 78 } }, /* Fugue */
	{ 1, 16, { 78 } }, /* Balm */
	{ 3, 17, { 79 } }, /* Gale */
	{ 0, 12, { 77 } }, /* Meld */
	{ 1, 17, { 77 } }, /* Serac */
	{ 0, 17, { 22 } }, /* Crystal */
};

static const struct Hint fromFirst = { "Viene del primer Golden Sun", "Con su grupo, cuando se una" };

/* El nombre que le da esta ROM; si no se encuentra, el de la version en ingles */
static void _word(const struct GsRegionTexts* texts, const char* name, size_t length, char* out, size_t size) {
	size_t i;
	for (i = 0; texts && i < sizeof(words) / sizeof(*words); ++i) {
		if (strlen(words[i].name) != length || strncmp(words[i].name, name, length)) {
			continue;
		}
		unsigned base = words[i].kind == WORD_PLACE ? texts->places : words[i].kind == WORD_SPELL ? texts->spells : texts->items;
		if (gsTextRead(base + words[i].id, out, size) && out[0]) {
			return;
		}
	}
	snprintf(out, size, "%.*s", (int) length, name);
}

static void _expand(const struct GsRegionTexts* texts, const char* text, char* out, size_t size) {
	size_t at = 0;
	while (*text && at + 1 < size) {
		const char* end = *text == '[' ? strchr(text, ']') : NULL;
		if (end) {
			_word(texts, text + 1, end - text - 1, &out[at], size - at);
			at += strlen(&out[at]);
			text = end + 1;
		} else {
			out[at++] = *text++;
		}
	}
	out[at] = '\0';
}

void gsHint(const struct GsRegionTexts* texts, int game, int element, int index, struct GsHint* out) {
	const struct Hint* hint = game == 2 && index < FIRST_GAME ? &fromFirst : &hints[element][index];
	_expand(texts, gsT(hint->place), out->place, sizeof(out->place));
	_expand(texts, gsT(hint->how), out->how, sizeof(out->how));
}

const struct GsWhere* gsHintOrder(int game, int* count) {
	*count = game == 1 ? sizeof(order1) / sizeof(*order1) : sizeof(order2) / sizeof(*order2);
	return game == 1 ? order1 : order2;
}
