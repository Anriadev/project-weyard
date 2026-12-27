"""Psinergias de combate inventadas, segunda tanda: seis por personaje.

quien: [(nivel, animacion de, icono de, tipo, efecto, alcance, PP, poder, ingles, espanol, texto ingles, texto espanol)]
Tipos: HIT dano de psinergia, SWORD ataque del arma mas el poder, MULT ataque por poder/10, STATE solo estado,
CURE recupera PV, HELP ayuda al equipo. Los numeros de animacion e icono son habilidades del juego.
"""
HIT, SWORD, MULT, STATE, CURE, HELP = "HIT SWORD MULT STATE CURE HELP".split()
# tipo: a quien (1 enemigos, 2 equipo) y clase de habilidad
KIND = {HIT: (1, 0x85), SWORD: (1, 0x83), MULT: (1, 0x84), STATE: (1, 0x82), CURE: (2, 0xC1), HELP: (2, 0x82)}
ALL = 255

NEW = {
    0: [  # Isaac: caballero de la tierra
        (8, 237, 192, SWORD, 0, 1, 6, 90, "Stone Edge", "Filo de roca", "Strike with a blade of stone.", "Ataque con una hoja de piedra."),
        (27, 97, 91, CURE, 0, ALL, 18, 280, "Gaia's Gift", "Don de Gaia", "Restore 280 HP to the whole party.", "Recupera 280 PV a todo el equipo."),
        (50, 175, 111, HELP, 14, ALL, 24, 0, "Holy Stone", "Piedra santa", "Sharply boost party Resistance.", "Aumenta mucho la resistencia."),
        (72, 206, 206, HIT, 58, 5, 46, 440, "Thorn Prison", "Gran espino", "Attack that can drop Agility.", "Ataque que puede bajar la agilidad."),
        (84, 640, 166, HIT, 20, 5, 54, 550, "Stone Dragon", "Drag\xf3n gris", "Attack that can blind foes.", "Ataque que puede cegar."),
        (96, 202, 202, MULT, 0, 1, 42, 45, "World Blade", "Filo del mundo", "Strike with crushing force.", "Ataque con una fuerza enorme."),
    ],
    1: [  # Garet: guerrero del fuego
        (9, 553, 194, SWORD, 0, 1, 6, 95, "Fire Fist", "Mano de fuego", "Strike with a burning fist.", "Ataque con la mano en llamas."),
        (26, 169, 169, HIT, 12, 4, 20, 230, "Magma Rain", "Lluvia roja", "Attack that can drop Defense.", "Ataque que puede bajar la defensa."),
        (49, 196, 196, SWORD, 23, 1, 26, 330, "Red Comet", "Cometa rojo", "Strike that can stun a foe.", "Ataque que puede paralizar."),
        (73, 634, 634, HIT, 8, 5, 48, 450, "Fire Prison", "Gran horno", "Attack that can drop Attack.", "Ataque que puede bajar el ataque."),
        (85, 554, 199, SWORD, 31, 1, 36, 480, "Life Flame", "Llama vital", "Strike that drains a foe's HP.", "Ataque que roba PV al enemigo."),
        (97, 205, 205, HIT, 0, 6, 66, 700, "Red Giant", "Gigante rojo", "Attack with a giant red star.", "Ataque con un gran astro rojo."),
    ],
    2: [  # Ivan: mago del rayo
        (7, 591, 591, HIT, 0, 3, 8, 80, "Spark Net", "Red de rayos", "Attack with a net of lightning.", "Ataque con una red de rayos."),
        (28, 126, 126, STATE, 32, 1, 0, 80, "Mind Thief", "Roba mentes", "Drain a foe's PP.", "Roba los PP de un enemigo."),
        (51, 129, 129, HELP, 30, ALL, 30, 0, "Mirror Wind", "Viento espejo", "Reflect Psynergy from the party.", "Refleja la psinergia enemiga."),
        (71, 576, 121, HIT, 25, 5, 46, 430, "Silent Storm", "Gran silencio", "Attack that can seal Psynergy.", "Ataque que puede sellar psinergia."),
        (86, 433, 189, HIT, 23, 5, 54, 550, "Storm Dragon", "Drag\xf3n rayo", "Attack that can stun foes.", "Ataque que puede paralizar."),
        (95, 575, 190, HIT, 0, 6, 66, 700, "Thunder God", "Dios del rayo", "Attack with a god's thunder.", "Ataque con el rayo de un dios."),
    ],
    3: [  # Mia: sanadora
        (8, 28, 28, HIT, 0, 1, 7, 110, "Ice Needle", "Aguja helada", "Attack with a needle of ice.", "Ataque con una aguja de hielo."),
        (26, 100, 100, HELP, 4, ALL, 12, 0, "Pure Water", "Agua pura", "Cures delusion, stun and sleep.", "Cura ceguera, par\xe1lisis y sue\xf1o."),
        (50, 128, 95, HELP, 29, ALL, 26, 60, "Living Water", "Agua viva", "The party recovers HP each turn.", "El equipo recupera PV cada turno."),
        (72, 101, 298, HELP, 5, ALL, 55, 0, "Rebirth", "Renacer", "Revive all downed allies.", "Revive a todo el equipo."),
        (84, 593, 593, HIT, 58, 5, 54, 540, "Ice Queen", "Reina helada", "Attack that can drop Agility.", "Ataque que puede bajar la agilidad."),
        (97, 259, 97, CURE, 0, ALL, 70, 2500, "Goddess Kiss", "Don divino", "Restore 2500 HP to the party.", "Recupera 2500 PV a todo el equipo."),
    ],
    4: [  # Felix: guerrero oscuro
        (9, 462, 207, SWORD, 20, 1, 6, 85, "Dark Slash", "Corte negro", "Strike that can blind a foe.", "Ataque que puede cegar."),
        (28, 527, 123, SWORD, 31, 1, 16, 190, "Soul Reaper", "Roba almas", "Strike that drains a foe's HP.", "Ataque que roba PV al enemigo."),
        (51, 521, 181, HIT, 58, 3, 32, 320, "Iron Grave", "Tumba negra", "Attack that can drop Agility.", "Ataque que puede bajar la agilidad."),
        (71, 161, 161, HIT, 26, 5, 46, 430, "Nightfall", "Gran noche", "Attack that can haunt foes.", "Ataque que puede embrujar."),
        (86, 178, 178, MULT, 27, 1, 38, 38, "Final Cut", "Corte final", "Strike that may fell a foe.", "Ataque que puede derrotar."),
        (98, 531, 198, HIT, 0, 6, 68, 710, "Black Sun", "Sol negro", "Attack with a black sun.", "Ataque con un sol negro."),
    ],
    5: [  # Nadia: maga del fuego
        (7, 590, 590, HIT, 8, 2, 7, 80, "Fire Kiss", "Beso de fuego", "Attack that can drop Attack.", "Ataque que puede bajar el ataque."),
        (27, 88, 88, CURE, 0, ALL, 16, 240, "Warm Light", "Luz del alba", "Restore 240 HP to the whole party.", "Recupera 240 PV a todo el equipo."),
        (52, 627, 627, HELP, 5, 1, 24, 0, "Phoenix Wing", "Ala de fuego", "Revive a downed ally.", "Revive a un aliado."),
        (70, 589, 589, HIT, 20, 5, 46, 430, "Red Carnival", "Gran fiesta", "Attack that can blind foes.", "Ataque que puede cegar."),
        (85, 648, 622, HIT, 12, 5, 54, 550, "Dragon Soul", "Alma drag\xf3n", "Attack that can drop Defense.", "Ataque que puede bajar la defensa."),
        (96, 577, 184, HIT, 0, 6, 68, 710, "Last Star", "Astro final", "Attack with the last star.", "Ataque con el astro final."),
    ],
    6: [  # Sole: viento y luna
        (8, 232, 75, HIT, 0, 2, 7, 85, "Air Cutter", "Corte de aire", "Attack with blades of wind.", "Ataque con hojas de viento."),
        (26, 120, 596, STATE, 24, 4, 10, 0, "Night Song", "Canto lunar", "Can put many foes to sleep.", "Puede dormir a varios enemigos."),
        (50, 96, 96, CURE, 0, ALL, 30, 600, "Moon Gift", "Don lunar", "Restore 600 HP to the whole party.", "Recupera 600 PV a todo el equipo."),
        (72, 80, 187, HIT, 16, 5, 48, 440, "Great Storm", "Gran viento", "Attack that can drop Resistance.", "Ataque que puede bajar resistencia."),
        (84, 597, 597, STATE, 27, 3, 28, 0, "Fate's Voice", "Voz final", "Can fell several foes at once.", "Puede derrotar a varios enemigos."),
        (97, 578, 195, HIT, 0, 6, 66, 700, "Falling Sky", "Cae el cielo", "Attack with the falling sky.", "Ataque con la ca\xedda del cielo."),
    ],
    7: [  # Piers: marino
        (9, 216, 193, SWORD, 0, 1, 6, 95, "Wave Strike", "Golpe de mar", "Strike with a crashing wave.", "Ataque con la fuerza de una ola."),
        (28, 219, 38, HIT, 58, 3, 20, 200, "Whirlpool", "Gran remolino", "Attack that can drop Agility.", "Ataque que puede bajar la agilidad."),
        (51, 614, 614, HIT, 0, 5, 34, 320, "Sea Dragon", "Drag\xf3n azul", "Attack with a dragon of the sea.", "Ataque con un drag\xf3n del mar."),
        (73, 203, 203, MULT, 23, 1, 30, 32, "Frozen Blade", "Hoja helada", "Strike that can stun a foe.", "Ataque que puede paralizar."),
        (84, 98, 200, CURE, 0, ALL, 44, 1200, "Ocean Soul", "Alma del mar", "Restore 1200 HP to the party.", "Recupera 1200 PV a todo el equipo."),
        (96, 543, 41, HIT, 0, 6, 66, 700, "Great Flood", "Gran diluvio", "Attack with a great flood.", "Ataque con un gran diluvio."),
    ],
}
ELEMENT = [0, 2, 3, 1, 0, 2, 3, 1]
# Filas de habilidad libres; las cuatro ultimas son huecos entre las invocaciones
ROWS = [266, *range(286, 298), 447, 448, 449, 519, 532, 533, 534, 545, 546, 547, 548, 562, 563, 564, 580, 581, 582, 583,
        598, 628, 637, 638, 639, *range(652, 660), 387, 395, 405, 413]


def spells():
    """Con la forma de SPELLS, de pisos.py"""
    out, rows = [], iter(ROWS)
    for who, mine in NEW.items():
        for level, like, icon, kind, effect, reach, pp, power, en, es, dEn, dEs in mine:
            assert len(en) <= 13 and len(es) <= 14 and len(dEn) <= 36 and len(dEs) <= 36, (en, es)
            target, code = KIND[kind]
            if effect in (4, 5):
                code = 0xC2 if effect == 5 else 0x82
            out.append((next(rows), who, level, like, icon, target, code, ELEMENT[who], effect, reach, pp, power, en, es, dEn, dEs))
    return out
