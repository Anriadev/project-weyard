"""Lo inventado para la torre, segunda tanda: armas, armaduras, escudos, cascos, botas, anillos y camisas con dibujo propio
(iconos.py), y los golpes que sueltan las armas. Lo reparte pisos.py."""
HP, HPT, PP, PPT, AGI, LUCK, UNL = 1, 2, 3, 4, 5, 6, 23
PV, PM, PF, PJ = 15, 16, 17, 18  # poder de Venus, Mercurio, Marte y Jupiter
RV, RM, RF, RJ = 19, 20, 21, 22  # resistencia

# clave: (copia de, elemento, efecto, poder, ingles, espanol)
BLOWS = {
    "jaw": (526, 0, 12, 70, "Gaia Jaw", "Fauces de Gaia"), "quartz": (529, 0, 16, 90, "Quartz Storm", "Lluvia de cuarzo"),
    "sand": (525, 0, 20, 85, "Sand Grave", "Tumba de arena"), "split": (530, 0, 23, 150, "World Splitter", "Partemundos"),
    "thorn": (523, 0, 18, 60, "Thorn Cage", "Jaula de espinas"), "gravity": (524, 0, 27, 120, "Black Gravity", "Gravedad negra"),
    "bloom": (541, 1, 24, 60, "Frost Bloom", "Flor de hielo"), "abyss": (542, 1, 25, 95, "Abyss Call", "Voz del abismo"),
    "glacier": (544, 1, 23, 140, "Glacier Fall", "Gran glaciar"), "tide": (543, 1, 8, 80, "Tidal Crown", "Corona de mareas"),
    "pearl": (538, 1, 16, 60, "Pearl Rain", "Lluvia de perlas"), "mirror": (540, 1, 20, 110, "Mirror Lake", "Lago espejo"),
    "waltz": (552, 2, 12, 60, "Ember Waltz", "Vals de brasas"), "flare": (558, 2, 23, 100, "Solar Flare", "Llamarada"),
    "roar": (554, 2, 24, 80, "Ashen Roar", "Rugido de ceniza"), "crimson": (561, 2, 27, 170, "Crimson Star", "Astro rojo"),
    "melt": (560, 2, 12, 110, "Meltdown", "Gran fundido"), "forge": (553, 2, 8, 75, "Forge Heart", "Alma de fragua"),
    "lance": (574, 3, 23, 70, "Sky Lance", "Lanza celeste"), "veil": (576, 3, 25, 85, "Night Veil", "Velo nocturno"),
    "choir": (577, 3, 23, 110, "Thunder Choir", "Coro de truenos"), "gale": (571, 3, 16, 75, "Gale Wings", "Alas de viento"),
    "stars": (578, 3, 27, 160, "Falling Stars", "Caen estrellas"), "dawn": (579, 3, 0, 200, "Final Dawn", "Alba final"),
}

# clase, forma y colores del dibujo, golpe, efectos, ingles, genero (2 el, 3 la, 4 los, 5 las) y espanol
NEW = [
    # --- 3 por cada tramo de diez pisos ---
    ("S", "rapier steel wood green", 0, [(AGI, 5)], "Needle Rapier", 2, "Estoque fino"),
    ("C", "vest leaf wood gold", 0, [(AGI, 6)], "Ranger Vest", 2, "Chaleco verde"),
    ("I", "signet wood wood green", 0, [(HP, 12)], "Acorn Ring", 2, "Anillo bellota"),
    ("X", "axe bronze wood red", 0, [(HP, 10)], "Logger Axe", 3, "Hacha del bosque"),
    ("B", "bangle bronze gold green", 0, [(PP, 8)], "Vine Bangle", 3, "Pulsera de hiedra"),
    ("E", "boots wood bronze green", 0, [(AGI, 8)], "Hiker Boots", 5, "Botas de monte"),
    ("T", "orb ice wood blue", "pearl", [], "Dew Staff", 3, "Vara de rocío"),
    ("H", "kite steel bronze red", 0, [(HP, 18)], "Oak Shield", 2, "Escudo de roble"),
    ("U", "tunic pearl leaf green", 0, [(LUCK, 4)], "Clover Shirt", 3, "Camisa trébol"),
    ("M", "star steel wood red", "thorn", [], "Thorn Star", 3, "Maza espinosa"),
    ("K", "wizard leaf bronze gold", 0, [(PP, 12), (LUCK, 3)], "Jester Hat", 2, "Gorro bufón"),
    ("I", "solitaire ice pearl blue", 0, [(PP, 15), (PM, 8)], "Dewdrop Ring", 2, "Anillo gota"),
    ("L", "broad bronze gold green", "jaw", [], "Golem Sword", 3, "Espada de gólem"),
    ("R", "robe leaf gold gold", 0, [(PP, 18), (RV, 20)], "Druid Robe", 3, "Túnica druida"),
    ("G", "glove bronze wood red", 0, [(AGI, 10)], "Climber Gloves", 4, "Guantes de roca"),
    ("S", "saber ice gold blue", "tide", [], "Tide Saber", 2, "Sable de marea"),
    ("F", "crested bronze gold red", 0, [(HP, 25)], "Legion Helm", 2, "Yelmo legión"),
    ("I", "ringsnake leaf bronze red", 0, [(HPT, 8)], "Viper Ring", 2, "Anillo víbora"),
    ("X", "cleaver fire dark gold", "waltz", [], "Ember Cleaver", 3, "Hacha de brasas"),
    ("P", "scale sea gold blue", 0, [(RM, 30), (HP, 25)], "Tidescale Mail", 3, "Cota de escamas"),
    ("B", "coil ice pearl blue", 0, [(PP, 20), (PM, 10)], "Naiad Coil", 3, "Espiral marina"),
    ("T", "moon violet gold white", "veil", [], "Crescent Staff", 3, "Vara creciente"),
    ("D", "tiara leaf gold green", 0, [(PP, 25), (PV, 12)], "Dryad Tiara", 3, "Tiara dríade"),
    ("E", "winged pearl gold green", 0, [(AGI, 24)], "Breeze Boots", 5, "Botas céfiro"),
    ("M", "hammer steel bronze gold", "sand", [], "Basalt Hammer", 2, "Martillo pétreo"),
    ("C", "mantle blood gold red", 0, [(AGI, 18), (LUCK, 6)], "Phantom Cape", 3, "Capa carmesí"),
    ("I", "ringstar gold gold gold", 0, [(LUCK, 14)], "Lucky Star Ring", 2, "Anillo estrella"),
    ("L", "flamb fire gold red", "roar", [], "Wyrm Flamberge", 3, "Flamígera"),
    ("H", "mirror pearl steel blue", 0, [(RM, 30), (RJ, 30)], "Mirror Shield", 2, "Escudo espejo"),
    ("U", "mesh steel gold blue", 0, [(HP, 35), (RV, 15)], "Mithril Shirt", 3, "Camisa mithril"),
    ("S", "feather pearl gold blue", "gale", [(AGI, 15)], "Falcon Edge", 2, "Filo halcón"),
    ("R", "gown rose gold pink", 0, [(PP, 35), (PPT, 4)], "Sakura Gown", 2, "Vestido cerezo"),
    ("G", "claw dark blood red", 0, [(LUCK, 8), (AGI, 12)], "Falcon Claws", 5, "Garras rapaces"),
    ("X", "halberd steel blood gold", "lance", [], "Storm Halberd", 3, "Alabarda"),
    ("K", "plume rose gold white", 0, [(AGI, 22), (LUCK, 8)], "Musketeer Hat", 2, "Sombrero pluma"),
    ("I", "ringwing pearl gold green", 0, [(AGI, 26)], "Pegasus Ring", 2, "Anillo pegaso"),
    ("T", "serpent leaf gold red", "thorn", [(PP, 20)], "Caduceus", 2, "Caduceo"),
    ("P", "plate ice gold blue", 0, [(RM, 40), (HP, 40)], "Glacier Plate", 3, "Coraza glacial"),
    ("B", "armlet violet gold pink", 0, [(PP, 35), (PJ, 15)], "Oracle Armlet", 2, "Brazal oráculo"),
    ("M", "bloom rose leaf gold", "bloom", [], "Rose Mace", 3, "Maza rosa"),
    ("F", "horned steel bone red", 0, [(HP, 50), (PF, 15)], "Minotaur Helm", 2, "Yelmo minotauro"),
    ("E", "greaves gold steel red", 0, [(AGI, 28), (HP, 20)], "Hero Greaves", 5, "Grebas heroicas"),
    ("L", "rune violet gold gold", "gravity", [], "Rune Blade", 3, "Espada rúnica"),
    ("C", "coat steel gold blue", 0, [(HP, 45), (RJ, 35)], "Captain Coat", 2, "Abrigo capitán"),
    ("I", "ringskull bone dark red", 0, [(UNL, 18)], "Skull Ring", 2, "Anillo calavera"),
    ("S", "twin ice fire gold", "flare", [], "Twin Fangs", 5, "Dagas gemelas"),
    ("H", "sun gold bronze red", 0, [(RF, 50), (HP, 50)], "Sun Disk", 2, "Disco solar"),
    ("U", "tunic violet gold pink", 0, [(PP, 40), (PPT, 4)], "Astral Shirt", 3, "Camisa astral"),
    ("X", "twinaxe blood gold red", "melt", [], "Bloodmoon Axe", 3, "Hacha de sangre"),
    ("R", "shroud void violet pink", 0, [(PP, 50), (PJ, 20)], "Raven Shroud", 2, "Sudario cuervo"),
    ("D", "laurel gold leaf green", 0, [(HP, 40), (PP, 40)], "Golden Laurel", 2, "Laurel dorado"),
    ("T", "wings pearl gold red", "choir", [(PPT, 5)], "Seraph Staff", 3, "Vara serafín"),
    ("G", "glove violet gold blue", 0, [(PP, 30), (LUCK, 14)], "Conjurer Gloves", 4, "Guantes magos"),
    ("I", "ringtwin steel gold red", 0, [(HP, 60), (PP, 40)], "Gemini Ring", 2, "Anillo géminis"),
    ("M", "flanged storm gold gold", "quartz", [], "Titan Scepter", 2, "Cetro de titán"),
    ("P", "dragonmail blood gold gold", 0, [(HP, 90), (PF, 20), (RF, 40)], "Drake Armor", 3, "Coraza dracónida"),
    ("K", "hood dark blood red", 0, [(AGI, 40), (UNL, 10)], "Assassin Hood", 3, "Capucha sombría"),
    ("L", "greatfang bone dark red", "split", [], "Leviathan Fang", 2, "Gran colmillo"),
    ("B", "bangle gold ice blue", 0, [(PP, 60), (PPT, 7)], "Nebula Bangle", 3, "Pulsera nébula"),
    ("E", "winged violet gold gold", 0, [(AGI, 55)], "Astral Boots", 5, "Botas astrales"),
    # --- 2 por tramo, del 201 al 350 ---
    ("S", "crystal ice gold blue", "mirror", [(AGI, 30)], "Prism Blade", 3, "Hoja prisma"),
    ("H", "tower dark gold red", 0, [(HP, 110), (HPT, 20)], "Bastion Shield", 2, "Escudo bastión"),
    ("X", "cleaver violet gold gold", "stars", [], "Nova Cleaver", 3, "Hacha nova"),
    ("C", "mantle ice gold white", 0, [(AGI, 60), (HP, 90)], "Boreal Mantle", 2, "Manto boreal"),
    ("T", "orb fire gold red", "crimson", [(PF, 30)], "Solstice Staff", 3, "Vara solsticio"),
    ("F", "visor steel gold red", 0, [(HP, 120), (RF, 30), (RV, 30)], "Paladin Helm", 2, "Yelmo paladín"),
    ("M", "star fire gold white", "flare", [(HP, 60)], "Comet Mace", 3, "Maza cometa"),
    ("R", "robe pearl gold red", 0, [(PP, 110), (PPT, 12)], "Pontiff Robe", 3, "Túnica sagrada"),
    ("L", "broad ice gold red", "glacier", [], "Everfrost", 3, "Escarcha eterna"),
    ("I", "ringstar violet gold pink", 0, [(PV, 25), (PM, 25), (PF, 25), (PJ, 25)], "Cosmos Ring", 2, "Anillo cosmos"),
    ("S", "dagger void gold pink", "veil", [(LUCK, 25)], "Umbra Dagger", 3, "Daga umbría"),
    ("P", "dragonmail ice gold blue", 0, [(HP, 150), (RM, 60), (PM, 25)], "Frost Drake Mail", 3, "Cota gélida"),
    ("X", "twinaxe leaf gold gold", "quartz", [(HP, 80)], "Terra Axe", 3, "Hacha de Terra"),
    ("G", "claw fire gold gold", 0, [(UNL, 20), (AGI, 40)], "Phoenix Claws", 5, "Garras de fénix"),
    ("T", "moon ice gold blue", "abyss", [(PM, 30)], "Lunar Staff", 3, "Vara lunar"),
    ("K", "wizard violet gold gold", 0, [(PP, 120), (PJ, 25)], "Archmage Hat", 2, "Gorro archimago"),
    ("M", "hammer gold blood red", "split", [], "Doom Hammer", 2, "Martillo final"),
    ("U", "mesh gold violet red", 0, [(HP, 130), (HPT, 25)], "Aegis Shirt", 3, "Camisa égida"),
    ("L", "rune leaf gold gold", "jaw", [(HPT, 30)], "Gaia Blade", 3, "Espada de Gaia"),
    ("D", "crown gold blood blue", 0, [(HP, 100), (PP, 100), (LUCK, 15)], "Emperor Crown", 3, "Corona imperial"),
    ("S", "saber storm gold blue", "choir", [(AGI, 50)], "Storm Saber", 2, "Sable de rayo"),
    ("E", "greaves violet gold gold", 0, [(AGI, 80), (HP, 80)], "Titan Greaves", 5, "Grebas de titán"),
    ("X", "axe void gold pink", "gravity", [], "Eclipse Axe", 3, "Hacha eclipse"),
    ("B", "coil gold violet pink", 0, [(PP, 130), (PPT, 15)], "Ouroboros", 2, "Aro infinito"),
    ("T", "serpent gold leaf green", "tide", [(HPT, 35)], "Hydra Staff", 3, "Vara de hidra"),
    ("I", "ringsnake gold blood red", 0, [(HP, 160), (HPT, 35)], "Dragon Ring", 2, "Anillo dragón"),
    ("M", "bloom ice gold gold", "bloom", [(PPT, 15)], "Lotus Scepter", 2, "Cetro de loto"),
    ("R", "gown violet gold gold", 0, [(PP, 160), (HP, 100)], "Galaxy Gown", 2, "Vestido cósmico"),
    ("L", "flamb violet gold red", "roar", [(PF, 35)], "Chaos Flamberge", 2, "Filo del caos"),
    ("H", "kite blood gold gold", 0, [(HP, 180), (RF, 70), (PF, 30)], "Crimson Aegis", 3, "Escudo carmesí"),
    # --- Uno por jefe, cada 25 pisos del 425 al 800 ---
    ("L", "crystal rose gold gold", "dawn", [(HP, 150)], "Weyard's Oath", 2, "Voto de Weyard"),
    ("I", "solitaire fire gold red", 0, [(PF, 60), (HP, 200)], "Mars Heart", 2, "Anillo de Marte"),
    ("T", "wings gold violet blue", "stars", [(PP, 200), (PPT, 25)], "Cosmic Staff", 3, "Vara cósmica"),
    ("I", "solitaire ice gold blue", 0, [(PM, 60), (PP, 200)], "Mercury Tear", 2, "Anillo Mercurio"),
    ("X", "halberd gold blood red", "crimson", [(HPT, 50)], "Ragnarok Axe", 3, "Hacha Ragnarok"),
    ("I", "solitaire leaf gold green", 0, [(PV, 60), (HPT, 60)], "Venus Root", 2, "Anillo de Venus"),
    ("S", "feather gold violet pink", "lance", [(AGI, 120)], "Heaven's Quill", 3, "Pluma celestial"),
    ("I", "solitaire violet gold pink", 0, [(PJ, 60), (PPT, 30)], "Jupiter Breath", 2, "Anillo Júpiter"),
    ("M", "flanged gold blood red", "melt", [(HP, 250)], "King's Scepter", 2, "Cetro del rey"),
    ("P", "plate gold blood red", 0, [(HP, 300), (HPT, 60), (RV, 60), (RF, 60)], "Sol Armor", 3, "Armadura del Sol"),
    ("C", "shroud violet gold gold", 0, [(AGI, 130), (PP, 150), (PPT, 25)], "Luna Mantle", 2, "Manto de Luna"),
    ("H", "sun gold violet blue", 0, [(HP, 250), (RM, 70), (RJ, 70), (LUCK, 30)], "Alchemy Shield", 2, "Escudo alquimia"),
    ("D", "tiara gold ice blue", 0, [(PV, 40), (PM, 40), (PF, 40), (PJ, 40)], "Wise One's Eye", 2, "Ojo del Sabio"),
    ("E", "winged gold blood red", 0, [(AGI, 200), (LUCK, 40)], "Hermes Boots", 5, "Botas de Hermes"),
    ("S", "twin gold violet red", "dawn", [(UNL, 30), (AGI, 100)], "Sun and Moon", 5, "Sol y Luna"),
    ("I", "ringtwin gold violet red", 0, [(HP, 350), (PP, 250), (HPT, 80), (PPT, 40)], "Alchemist Ring", 2, "Anillo alquimia"),
]
# clase: tipo del juego, quien lo lleva, y como se llama
KINDS = {
    "L": (1, 0x93, "Long Sword", "Espada larga"), "S": (1, 0xB7, "Light Blade", "Espada ligera"), "X": (1, 0x93, "Axe", "Hacha"),
    "M": (1, 0xDB, "Mace", "Maza"), "T": (1, 0x6C, "Staff", "Bastón"), "P": (2, 0x93, "Armor", "Armadura"),
    "C": (2, 0xFF, "Clothing", "Ropa"), "R": (2, 0x6C, "Robe", "Túnica"), "H": (3, 0x93, "Shield", "Escudo"),
    "G": (3, 0xFF, "Gloves", "Guantes"), "B": (3, 0x6C, "Armlet", "Brazalete"), "F": (4, 0x93, "Helm", "Yelmo"),
    "K": (4, 0xFF, "Hat", "Sombrero"), "D": (4, 0x6C, "Circlet", "Diadema"), "E": (5, 0xFF, "Boots", "Botas"),
    "I": (8, 0xFF, "Ring", "Anillo"), "U": (9, 0xFF, "Shirt", "Camisa"),
}
SAID = {
    HP: ("HP", "los PV"), HPT: ("HP each turn", "PV cada turno"), PP: ("PP", "los PP"), PPT: ("PP each turn", "PP cada turno"), AGI: ("Agility", "la agilidad"),
    LUCK: ("Luck", "la suerte"), UNL: ("weapon attacks", "los golpes"), PV: ("Venus Power", "el poder de Venus"), PM: ("Mercury Power", "el poder de Mercurio"),
    PF: ("Mars Power", "el poder de Marte"), PJ: ("Jupiter Power", "el poder de Júpiter"), RV: ("Resistance",) * 2, RM: ("Resistance",) * 2, RF: ("Resistance",) * 2, RJ: ("Resistance",) * 2,
}


def told(kind, blow, effects):
    """Los dos textos de la ficha, cortos como los del juego."""
    en, es = KINDS[kind][2:]
    if blow:
        return "%s: Unleashes %s" % (en, BLOWS[blow][4]), "%s. Forjad%s en la torre." % (es, "o" if kind == "T" else "a")
    e = effects[0][0]
    if len({x for x, _ in effects if PV <= x <= PJ}) == 4:
        return en + ": Boosts all elements", es + ". Aumenta los poderes."
    if e >= RV:
        return en + ": Boosts Resistance", es + ". Aumenta la resistencia."
    if e in (HPT, PPT):
        return "%s: Restores %s" % (en, SAID[e][0]), "%s. Recupera %s." % (es, SAID[e][1])
    return "%s: Boosts %s" % (en, SAID[e][0]), "%s. %s %s." % (es, "Aumentan" if kind in "GE" else "Aumenta", SAID[e][1])


# Filas que nadie usa en la torre: las vacias, y las de llaves, reliquias, materiales y armas oxidadas de la historia.
# Solo cambian en la copia de la ROM con la que se juega la torre.
ROWS = [73, 74, 116, 117, 174, 175, 176, 177, 178, 179, 197, 211, 212, 216, 218, 219, 248, 249, 254, 255, 294, 304, 312, 325, 327, 337, 346, 352, 360, 367, 373,
        381, 389, 397, 416, 428, 438, 442, 446] + [*range(198, 211), 213, 214, 215, 217, *range(220, 226), 230, 231, 232, 235, 237, *range(242, 248)] + \
       [*range(417, 428), *range(429, 438), 439, 440, 441, 443, 444, 445, *range(447, 461)]
PARTS, LATE_PARTS = 20, 15
SHOP = PARTS * 3 + LATE_PARTS * 2
FIRST_LATE, LATE = 425, 25

if __name__ == "__main__":
    import collections
    print(len(NEW), "objetos;", len(ROWS), "filas;", len(set(ROWS)) == len(ROWS), SHOP, collections.Counter(n[0] for n in NEW))
    print([n[4] for n in NEW if len(n[4]) > 16], [n[6] for n in NEW if len(n[6]) > 16])
    import iconos
    for n in NEW:
        iconos.icon(*n[1].split())
        assert not n[2] or n[2] in BLOWS, n
        assert n[1].split()[0] in iconos.SHAPES
    looks = [n[1] for n in NEW]
    print("dibujos repetidos:", [x for x, c in collections.Counter(looks).items() if c > 1], "nombres:", len({n[4] for n in NEW}), len({n[6] for n in NEW}))
