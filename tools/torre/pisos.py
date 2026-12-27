"""Reparte los 200 pisos de la Torre de Weyard y describe lo inventado: objetos, Djinn y Psinergias.

    python -X utf8 tools/torre/pisos.py <The Lost Age inglesa.gba>

Escribe gs-towerdata.h. De la ROM solo se miran los numeros de cada fila (nivel, tamano, precio) para
ordenar; en el archivo van numeros de fila y textos nuestros, nada del juego."""
import struct, sys, pathlib

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import iconos, objetos
import hechizos

rom = open(sys.argv[1], "rb").read()
ENEMIES, ITEMS, ABILITIES, SPRITES, SIZES = 0xB9E7C, 0xB2364, 0xB7C14, 0x130D0C, 0x300000
FLOORS, KINDS = 200, 5
u16 = lambda at: struct.unpack_from("<H", rom, at)[0]
enemy = lambda row: rom[ENEMIES + row * 76:][:76]
item = lambda i: rom[ITEMS + i * 44:][:44]


def width(row):
    return rom[SIZES + 20 * u16(SPRITES + 8 * (row + 8))]


# --- Los jefes, uno cada cinco pisos ---
# Agatio y Karst son las filas 103 y 106: a 102 y 105 el juego los deja siempre con un punto de vida
BOSSES = {
    5: [237, 238, 238], 10: [339], 15: [66, 66, 66], 20: [345], 25: [69], 30: [332, 331], 35: [344, 347], 40: [294],
    45: [72, 73, 73], 50: [340], 55: [303, 299], 60: [80], 65: [333, 335, 337], 70: [83], 75: [328, 329],
    80: [341, 342, 343], 85: [324, 292], 90: [90], 95: [346, 348], 100: [349], 105: [315, 316, 317], 110: [310],
    115: [93], 120: [96, 99, 99], 125: [350], 130: [103, 106], 135: [187, 186], 140: [156, 370, 373, 371, 372],
    145: [265, 274], 150: [201], 155: [354, 356, 358], 160: [213], 165: [346, 348, 106], 170: [195, 196, 197],
    175: [188, 184, 178], 180: [198, 199], 185: [90, 80], 190: [210], 195: [213, 201], 200: [361],
}
# Una fila por enemigo distinto (las 235 comprobadas en combate)
SPECIES = [
    60, 63, 109, 112, 115, 118, 129, 132, 135, 138, 141, 144, 147, 150, 159, 162, 165, 168, 171, 174, 192, 195, 204, 207, 216, 219, 222, 223,
    226, 230, 234, 240, 243, 246, 249, 252, 255, 258, 261, 264, 267, 270, 273, 276, 279, 282, 285, 288, 291, 300, 306, 309, 312, 318, 320, 321,
    322, 325, 326, 327, 351, 64, 65, 67, 70, 71, 76, 77, 78, 79, 81, 82, 91, 92, 110, 113, 114, 116, 119, 121, 122, 124, 130, 133, 134, 136,
    137, 139, 142, 145, 148, 151, 153, 160, 161, 163, 166, 167, 169, 170, 172, 173, 175, 177, 178, 180, 181, 182, 183, 184, 188, 189, 190,
    191, 193, 196, 197, 198, 199, 205, 208, 218, 221, 225, 228, 229, 231, 232, 235, 236, 239, 241, 242, 244, 245, 247, 248, 250, 251, 253,
    254, 256, 257, 259, 260, 262, 263, 265, 266, 268, 269, 271, 272, 274, 275, 277, 278, 280, 281, 283, 284, 286, 287, 289, 290, 293, 295,
    296, 298, 299, 301, 302, 304, 305, 307, 308, 311, 313, 314, 316, 317, 323, 330, 1, 15, 30, 44,
]
SMALL, WIDEST = 5, 192
species = sorted(set(SPECIES), key=lambda r: (enemy(r)[15], u16(ENEMIES + r * 76 + 20)))
plain = [f for f in range(1, FLOORS + 1) if f not in BOSSES]
own = {f: [] for f in plain}
for i, row in enumerate(species):
    own[plain[i * len(plain) // len(species)]].append(row)


def crowd(rows, floor):
    """Cuantos de cada uno: caben 192 puntos de ancho, y hay grupos de dos a cinco."""
    want = 2 + (floor * 7 + floor // 3) % 3
    if floor <= 2:
        want = 1 + floor % 2
    counts = [1] * len(rows)
    i = 0
    tries = 0
    while sum(counts) < want and tries < 9:
        if sum(width(r) * c for r, c in zip(rows, counts)) + width(rows[i]) <= WIDEST:
            counts[i] += 1
        i = (i + 1) % len(rows)
        tries += 1
    return counts


floors = []
last = []
for f in range(1, FLOORS + 1):
    if f in BOSSES:
        rows = []
        for r in BOSSES[f]:
            if r not in rows:
                rows.append(r)
        floors.append((rows, [BOSSES[f].count(r) for r in rows]))
        continue
    rows = own[f][:3]
    assert len(own[f]) <= 3, own[f]
    if len(rows) == 1 and last and f % 2 and sum(map(width, rows + last[:1])) <= WIDEST:
        rows = rows + last[:1]
    floors.append((rows, crowd(rows, f)))
    last = own[f]
fought = {r for rows, _ in floors for r in rows}

# --- Djinn: los 72 del juego y los 8 nuestros; e invocaciones ---
# Uno de cada elemento para empezar y uno por jefe. Los otros 36 no tienen piso (gs-tower.c): salen en
# los eventos, en el modo dificil y en la ruleta.
djinn = dict(zip((1, 2, 3, 4), (0, 40, 60, 20)))
OURS = dict(zip(range(50, 200, 20), [18, 58, 78, 38, 19, 59, 79, 39]))
djinn.update(OURS)
guards = [f for f in range(5, FLOORS + 1, 5) if f not in OURS]
djinn.update(zip(guards, [e * 20 + n for n in range(1, 17, 2) for e in (0, 2, 3, 1)]))
assert len(djinn) == len(set(djinn.values())) == 44
# Las cuatro primeras se saben al empezar; las demas las guardan jefes, de la que menos cuesta a la que mas
summons = dict(zip((10, 15, 20, 30, 35, 45, 50, 60, 65, 70, 80, 90), range(4, 16)))
summons.update(zip((25, 40, 55, 75, 85, 105, 115, 125, 145, 155, 165, 180, 195), range(16, 29)))
assert len(summons) == 25 and all(f in BOSSES for f in summons)

# --- Objetos nuevos: uno por jefe ---
WEAPON, ARMOR, SHIELD, HELM, BOOTS, RING, SHIRT = 1, 2, 3, 4, 5, 8, 9
HP, HP_TURN, PP, PP_TURN, AGILITY, LUCK = 1, 2, 3, 4, 5, 6
POWER, RESIST, UNLEASH = 15, 19, 23  # los dos primeros, mas el elemento
VENUS, MERCURY, MARS, JUPITER = range(4)
BLUE, RED, GOLD, GREEN, PINK, WHITE = range(1, 7)
LONG, LIGHT, MACE, STAFF, ALL, PLATE = 0x93, 0xB7, 0xDB, 0x6C, 0xFF, 0x93
A, AN, SOME = 2, 3, 5  # articulos ingleses; en espanol, 2 y 3 son masculino y femenino, y 5 plural
# id, tipo, quien, de quien es el icono, tinte, Psinergia al golpear, efectos, ingles, espanol y sus textos
GEAR = [
    (253, SHIRT, ALL, 252, GREEN, 0, [(HP, 15), (AGILITY, 4)], A, "Bandit Shirt", 3, "Camisa bandida", "Shirt: Boosts HP & Agility", "Camisa. Aumenta los PV y la agilidad."),
    (28, WEAPON, LIGHT, 17, GREEN, 520, [], A, "Root Blade", 2, "Filo de Tret", "Light Blade: Unleashes Stone Justice", "Espada ligera. Forjada en la torre."),
    (39, WEAPON, LONG, 32, RED, 549, [], AN, "Ape Axe", 2, "Hacha simia", "Axe: Unleashes Power Drive", "Hacha. Forjada en la torre."),
    (66, WEAPON, STAFF, 59, RED, 222, [], AN, "Ember Rod", 3, "Vara ardiente", "Staff: Unleashes Broil", "Bast\xf3n. Forjado en la torre."),
    (143, SHIELD, STAFF, 138, GOLD, 0, [(HP, 20)], A, "Scorpion Armlet", 2, "Brazal del rey", "Armlet: Boosts HP", "Brazalete. Aumenta los PV."),
    (172, HELM, STAFF, 168, BLUE, 0, [(PP, 20), (POWER + MERCURY, 10)], A, "Hydros Circlet", 3, "Tiara marina", "Circlet: Boosts PP & Mercury Power", "Diadema. Aumenta los PP."),
    (260, BOOTS, ALL, 257, PINK, 0, [(AGILITY, 18)], SOME, "Shadow Boots", 5, "Botas oscuras", "Boots: Boosts Agility", "Botas. Aumentan la agilidad."),
    (51, WEAPON, MACE, 46, PINK, 212, [], A, "Manticore Mace", 3, "Maza del desierto", "Mace: Unleashes Poison Death", "Maza. Forjada en la torre."),
    (13, WEAPON, LONG, 5, BLUE, 535, [], A, "Corsair Sword", 3, "Espada corsaria", "Long Sword: Unleashes Hurricane", "Espada larga. Forjada en la torre."),
    (114, ARMOR, STAFF, 109, BLUE, 0, [(RESIST + MERCURY, 30), (PP, 15)], A, "Kraken Robe", 3, "Capa marina", "Robe: Boosts PP & Mercury Resistance", "T\xfanica. Aumenta los PP."),
    (100, ARMOR, ALL, 93, GOLD, 0, [(AGILITY, 20), (RESIST + JUPITER, 20)], A, "Gryphon Vest", 2, "Traje del grifo", "Clothing: Boosts Agility", "Ropa. Aumenta la agilidad."),
    (125, SHIELD, PLATE, 121, GREEN, 0, [(HP_TURN, 8)], A, "Hydra Shield", 2, "Escudo de hidra", "Shield: Restores HP each turn", "Escudo. Recupera PV cada turno."),
    (135, SHIELD, ALL, 131, GOLD, 0, [(LUCK, 5)], SOME, "Colosso Gloves", 4, "Guantes de Coloso", "Gloves: Boosts Attack & Luck", "Guantes. Aumentan el ataque."),
    (29, WEAPON, LIGHT, 23, GREEN, 213, [], A, "Serpent Fang", 2, "Colmillo", "Light Blade: Unleashes Mortal Danger", "Espada ligera. Forjada en la torre."),
    (270, RING, ALL, 265, GREEN, 0, [(HP_TURN, 12), (LUCK, 5)], A, "Toad Ring", 2, "Anillo del sapo", "Ring: Restores HP each turn", "Anillo. Recupera PV cada turno."),
    (67, WEAPON, STAFF, 63, PINK, 575, [], A, "Storm Rod", 3, "Vara de trueno", "Staff: Unleashes Raiden's Wrath", "Bast\xf3n. Forjado en la torre."),
    (153, HELM, PLATE, 151, GREEN, 0, [(HP, 40)], A, "Lizard Helm", 2, "Yelmo lagarto", "Helm: Boosts HP", "Yelmo. Aumenta los PV."),
    (40, WEAPON, LONG, 34, BLUE, 577, [], A, "Comet Axe", 2, "Hacha cometa", "Axe: Unleashes Supernova", "Hacha. Forjada en la torre."),
    (86, ARMOR, PLATE, 83, RED, 0, [(POWER + MARS, 20), (RESIST + MARS, 30)], A, "Proxian Mail", 3, "Cota de Prox", "Armor: Boosts Mars Power", "Armadura. Aumenta el poder de Marte."),
    (12, WEAPON, LONG, 9, RED, 560, [], A, "Dragon Blade", 3, "Espada drag\xf3n", "Long Sword: Unleashes Radiant Fire", "Espada larga. Forjada en la torre."),
    (165, HELM, ALL, 160, RED, 0, [(AGILITY, 25), (HP, 30)], A, "Chimera Hood", 3, "Gorra quimera", "Hat: Boosts HP & Agility", "Sombrero. Aumenta los PV y la agilidad."),
    (52, WEAPON, MACE, 48, RED, 523, [], A, "Cerberus Mace", 3, "Maza infernal", "Mace: Unleashes Vein Tap", "Maza. Forjada en la torre."),
    (115, ARMOR, STAFF, 111, PINK, 0, [(PP_TURN, 8), (PP, 40)], AN, "Ocean Robe", 3, "Capa del mar", "Robe: Restores PP each turn", "T\xfanica. Recupera PP cada turno."),
    (87, ARMOR, PLATE, 82, GOLD, 0, [(HP, 80)], A, "Champion Mail", 3, "Cota de campe\xf3n", "Armor: Boosts HP", "Armadura. Aumenta los PV."),
    (30, WEAPON, LIGHT, 24, WHITE, 542, [], A, "Ghost Saber", 2, "Sable fantasma", "Light Blade: Unleashes Lethe Albion", "Espada ligera. Forjada en la torre."),
    (68, WEAPON, STAFF, 62, BLUE, 543, [], A, "Star Rod", 3, "Vara estelar", "Staff: Unleashes Reverse Star", "Bast\xf3n. Forjado en la torre."),
    (126, SHIELD, PLATE, 122, RED, 0, [(RESIST + MARS, 50), (HP, 60)], A, "Flame Aegis", 3, "Egida de fuego", "Shield: Boosts HP & Mars Resistance", "Escudo. Aumenta los PV."),
    (173, HELM, STAFF, 171, PINK, 0, [(PP, 60), (PP_TURN, 6)], A, "Star Tiara", 3, "Tiara estelar", "Circlet: Boosts PP", "Diadema. Aumenta los PP."),
    (261, BOOTS, ALL, 256, RED, 0, [(AGILITY, 45), (LUCK, 10)], SOME, "Comet Boots", 5, "Botas cometa", "Boots: Boosts Agility & Luck", "Botas. Aumentan la agilidad."),
    (41, WEAPON, LONG, 35, PINK, 526, [], A, "Doom Axe", 2, "Hacha mortal", "Axe: Unleashes Mother Earth", "Hacha. Forjada en la torre."),
    (271, RING, ALL, 263, GOLD, 0, [(LUCK, 20), (UNLEASH, 20)], A, "Mimic Ring", 2, "Anillo dorado", "Ring: Boosts Luck & weapon attacks", "Anillo. Aumenta la suerte."),
    (101, ARMOR, ALL, 98, BLUE, 0, [(RESIST + VENUS, 40), (RESIST + MERCURY, 40), (RESIST + MARS, 40), (RESIST + JUPITER, 40)], A, "Sentinel Vest", 2, "Traje sagrado", "Clothing: Boosts Resistance", "Ropa. Aumenta la resistencia."),
    (69, WEAPON, STAFF, 64, GOLD, 558, [], A, "Phoenix Rod", 3, "Vara del f\xe9nix", "Staff: Unleashes Purgatory", "Bast\xf3n. Forjado en la torre."),
    (53, WEAPON, MACE, 47, PINK, 530, [], A, "Demon Hammer", 2, "Martillo demonio", "Mace: Unleashes Acheron's Grief", "Maza. Forjada en la torre."),
    (144, SHIELD, STAFF, 140, RED, 0, [(HP, 60), (PP, 40)], A, "Dragon Armlet", 2, "Brazal drag\xf3n", "Armlet: Boosts HP & PP", "Brazalete. Aumenta los PV y los PP."),
    (88, ARMOR, PLATE, 85, PINK, 0, [(HP, 120), (HP_TURN, 20)], A, "Void Mail", 3, "Cota del Vac\xedo", "Armor: Restores HP each turn", "Armadura. Recupera PV cada turno."),
    (99, ARMOR, ALL, 97, PINK, 0, [(PP, 80), (AGILITY, 50), (PP_TURN, 10)], A, "Void Mantle", 2, "Manto del Vac\xedo", "Clothing: Boosts PP & Agility", "Ropa. Aumenta los PP y la agilidad."),
    (269, RING, ALL, 267, BLUE, 0, [(HP_TURN, 40), (PP_TURN, 15)], AN, "Astral Ring", 2, "Anillo astral", "Ring: Restores HP & PP each turn", "Anillo. Recupera PV y PP cada turno."),
    (70, WEAPON, STAFF, 58, GOLD, 578, [], A, "Weyard Rod", 3, "Vara de Weyard", "Staff: Unleashes Apocalypse", "Bast\xf3n. Forjado en la torre."),
    (14, WEAPON, LONG, 10, PINK, 579, [], A, "Void Edge", 2, "Filo del Vac\xedo", "Long Sword: Unleashes Legend", "Espada larga. Forjada en la torre."),
    # Los de la torre sin fin, cada 25 pisos desde el 225
    (102, ARMOR, ALL, 98, GOLD, 0, [(HP, 120), (HP_TURN, 40)], AN, "Eternal Vest", 2, "Traje eterno", "Clothing: Restores HP each turn", "Ropa. Recupera PV cada turno."),
    (71, WEAPON, STAFF, 64, WHITE, 577, [(PP_TURN, 15)], AN, "Eternal Rod", 3, "Vara eterna", "Staff: Unleashes Supernova", "Bast\xf3n. Forjado en la torre."),
    (154, HELM, ALL, 151, GOLD, 0, [(HP, 100), (PP, 100)], AN, "Eternal Crown", 3, "Corona eterna", "Helm: Boosts HP & PP", "Yelmo. Aumenta los PV y los PP."),
    (54, WEAPON, MACE, 48, GOLD, 578, [(HP_TURN, 30)], AN, "Eternal Mace", 3, "Maza eterna", "Mace: Unleashes Apocalypse", "Maza. Forjada en la torre."),
    (155, SHIELD, ALL, 122, GOLD, 0, [(HP, 100), (RESIST + VENUS, 40), (RESIST + MARS, 40), (RESIST + JUPITER, 40)], AN, "Eternal Shield", 2, "Escudo eterno", "Shield: Boosts HP & Resistance", "Escudo. Aumenta los PV y la resistencia."),
    (72, WEAPON, LIGHT, 24, GOLD, 579, [(AGILITY, 60)], AN, "Eternal Blade", 2, "Filo eterno", "Light Blade: Unleashes Legend", "Espada ligera. Forjada en la torre."),
    (284, RING, ALL, 263, WHITE, 0, [(UNLEASH, 40), (HP_TURN, 60), (PP_TURN, 25), (AGILITY, 60)], AN, "Eternal Ring", 2, "Anillo eterno", "Ring: Restores HP & PP each turn", "Anillo. Recupera PV y PP cada turno."),
    (42, WEAPON, LONG, 35, WHITE, 578, [(HP, 120)], AN, "Eternal Axe", 2, "Hacha eterna", "Axe: Unleashes Apocalypse", "Hacha. Forjada en la torre."),
]
assert len(GEAR) == 48 and len({g[0] for g in GEAR}) == 48
for g in GEAR:
    assert not any(item(g[0])), g

# Sus dibujos, en el mismo orden: forma, metal, detalle, gema y destello
LOOKS = """tunic leaf wood gold|dagger leaf wood green|axe steel wood red|orb fire wood red|armlet bronze gold red|tiara ice gold blue
boots void wood pink|star rose wood red|saber ice gold gold|robe sea gold blue|vest gold bronze red|kite leaf gold green|glove gold wood red
feather leaf bone green|ringskull leaf gold green|wand storm gold gold|visor leaf bronze gold|halberd ice wood blue|plate fire gold red
flamb blood gold red|hood fire wood gold|flanged blood dark red|gown sea rose pink|plate gold steel red|rapier pearl steel white|orb gold sea blue
mirror fire gold red|crown violet gold gold|winged fire gold gold|twinaxe rose dark pink|signet gold gold gold|coat pearl ice blue
wings fire gold red|hammer violet dark red|coil blood gold red|dragonmail void violet pink|mantle void rose pink|ringtwin ice violet blue
serpent gold wood green|crystal void violet pink
vest gold leaf green 1|moon pearl gold gold 1|laurel gold pearl red 1|bloom gold steel red 1|tower gold ice blue 1|broad gold pearl blue 1
ringstar pearl gold gold 1|axe gold pearl red 1""".replace("\n", "|").split("|")
assert len(LOOKS) == 48, len(LOOKS)
FLOOR_OF = [k * 5 for k in range(1, 49)]
KIND_OF = {LONG: "Long Sword", LIGHT: "Light Blade", MACE: "Mace", STAFF: "Staff"}

# --- La segunda tanda (objetos.py): los que dan los jefes de mas arriba van delante, seguidos de los que se venden ---
BLOW_ROWS = dict(zip(objetos.BLOWS, [*range(241, 250), *range(271, 286)]))
order = objetos.NEW[objetos.SHOP:] + objetos.NEW[:objetos.SHOP]
bosses = len(order) - objetos.SHOP
assert bosses == 16
sold = [[] for _ in range(objetos.PARTS + objetos.LATE_PARTS)]
for k, (n, row) in enumerate(zip(order, objetos.ROWS)):
    kind, look, blow, effects, en, an, es = n
    late = k - bosses
    # Cada efecto cabe en un byte con signo: lo que pasa de ahi ocupa otro hueco, si queda
    split = []
    for left, (e, amount) in enumerate(effects):
        most = 125 * (1 + 4 - len(effects) - (len(split) - left))
        amount = min(amount, most)
        while amount > 0:
            split.append((e, min(amount, 125)))
            amount -= 125
    effects = split
    assert len(effects) <= 4, n
    part = late // 3 if late < objetos.PARTS * 3 else objetos.PARTS + (late - objetos.PARTS * 3) // 2
    if late < 0:
        floor = objetos.FIRST_LATE + k * objetos.LATE
    else:
        floor = part * 10 + 5
        sold[part].append(row)
    t, users = objetos.KINDS[kind][:2]
    dEn, dEs = objetos.told(kind, blow, effects)
    article = SOME if an > 3 else AN if en[0] in "AEIO" else A
    GEAR.append((row, t, users, 0, 0, BLOW_ROWS[blow] if blow else 0, effects, article, en, an, es, dEn, dEs))
    LOOKS.append(look + (" 1" if late < 0 or part >= 10 and k % 3 == 0 or part >= 20 else ""))
    FLOOR_OF.append(floor)
assert len({g[0] for g in GEAR}) == len(GEAR) == len(LOOKS) == len(FLOOR_OF)
PRIZES = 48 + bosses
drawings = [iconos.icon(*x[:4], spark=1 + k % 4 if len(x) > 4 else 0) for k, x in enumerate(map(str.split, LOOKS))]
assert len({tuple(d) for d in drawings}) == len(drawings)

# --- Lo que vende la tienda en cada tramo de diez pisos ---
TYPES = (WEAPON, ARMOR, SHIELD, HELM, BOOTS, RING, SHIRT)
CURSED, IMPORTANT = 1, 8
stock = [[] for _ in range(FLOORS // 10)]
power = {}
for t in TYPES:
    list_ = [i for i in range(1, 461) if item(i)[2] == t and not item(i)[3] & (CURSED | IMPORTANT) and i not in objetos.ROWS and struct.unpack_from("<H", item(i))[0] > 10]
    strength = lambda i: (struct.unpack_from("<h", item(i), 8)[0] + item(i)[10], struct.unpack_from("<H", item(i))[0])
    list_.sort(key=strength)
    power[t] = [strength(i)[0] for i in list_]
    for k, i in enumerate(list_):
        stock[k * len(stock) // len(list_)].append(i)
most = max(map(len, stock))
CONSUMABLES = [(180, 0, 9), (187, 0, 20), (181, 3, 15), (182, 8, 20), (189, 5, 20), (186, 9, 20), (183, 13, 20), (190, 17, 20)]
for s, row in enumerate(stock):
    row[:0] = [i for i, a, b in CONSUMABLES if a <= s < b]
for s in range(len(stock)):
    stock[s] += sold[s]
# En la torre sin fin se vende lo mejor de abajo y lo nuestro de los ultimos tramos
for s in range(objetos.PARTS, len(sold)):
    rows = [i for i, a, b in CONSUMABLES if b == 20] + [i for i in stock[objetos.PARTS - 1] if i not in [c[0] for c in CONSUMABLES]][-6:]
    for back in range(5, -1, -1):
        rows += sold[s - back] if s - back >= objetos.PARTS else []
    stock.append(rows)
WINDOW = max(map(len, stock))
assert WINDOW <= 32, WINDOW


def at(list_, x):
    x = max(0, min(1, x)) * (len(list_) - 1)
    i = min(int(x), len(list_) - 2)
    return list_[i] + (list_[i + 1] - list_[i]) * (x - i)


def strong(kind, floor):
    """Lo que daria el juego en ese tramo, y un poco mas; al final, mas que nada de lo suyo."""
    value = at(power[kind], (floor + 8) / FLOORS)
    return round(value * (1.04 + 0.16 * min(floor, FLOORS * 1.2) / FLOORS + max(0, floor - FLOORS * 1.2) / 450)) + 1


# --- Djinn inventados: numero, copia de, poder, efecto, PV PP ataque defensa agilidad suerte ---
KEEP = -1
DJINN = [
    (18, 300, 24, KEEP, (13, 4, 6, 0, 0, 0), "Obsidian", "Obsidiana", "Crush a foe with a mighty blow.", "Aplasta a un enemigo."),
    (19, 317, 0, KEEP, (14, 0, 0, 5, 0, 2), "Basalt", "Basalto", "Restore HP to all allies.", "Recupera los PV del equipo."),
    (38, 337, 120, 24, (12, 6, 5, 0, 0, 0), "Glacia", "Glacial", "Strike and put a foe to sleep.", "Golpea y duerme al enemigo."),
    (39, 336, 0, KEEP, (13, 7, 0, 3, 0, 2), "Coral", "Coral", "Revive all downed allies.", "Revive a todo el equipo."),
    (58, 353, 110, KEEP, (11, 3, 7, 0, 0, 0), "Magma", "Magma", "Strike through a foe's Defense.", "Golpea sin mirar la defensa."),
    (59, 356, 140, KEEP, (12, 5, 6, 0, 4, 0), "Comet", "Cometa", "Call forth souls to attack.", "Llama a las almas para atacar."),
    (78, 373, 0, KEEP, (10, 8, 0, 0, 6, 2), "Zenith", "Cenit", "Restore everyone's PP.", "Recupera los PP del equipo."),
    (7, 304, 90, 12, (12, 3, 5, 2, 0, 0), "Geode", "Geoda", "Strike to lower a foe's Defense.", "Golpea y baja la defensa."),
    (9, 306, 80, 18, (11, 3, 6, 0, 2, 0), "Bramble", "Zarza", "Strike and poison a foe.", "Golpea y envenena al enemigo."),
    (12, 316, 170, KEEP, (16, 0, 8, 0, 0, 0), "Titan", "Tit\xe1n", "Crush a foe with a titan's fist.", "Aplasta con un gran golpe."),
    (15, 306, 95, 27, (13, 2, 7, 3, 0, 0), "Fossil", "Hueso", "Strike that may fell a foe.", "Golpe que puede derrotar."),
    (24, 324, 100, 23, (12, 4, 5, 0, 0, 1), "Tundra", "Tundra", "Strike to stun a foe with ice.", "Paraliza con un golpe de hielo."),
    (28, 337, 130, 27, (13, 5, 6, 0, 0, 0), "Abyss", "Abismo", "Strike that may fell a foe.", "Golpe que puede derrotar."),
    (31, 331, 85, 16, (11, 7, 0, 3, 0, 2), "Bubble", "Burbuja", "Strike to lower Resistance.", "Golpea y baja la resistencia."),
    (34, 331, 110, 20, (10, 8, 4, 0, 4, 0), "Nimbus", "Nimbo", "Wrap a foe in a delusion.", "Golpea y ciega al enemigo."),
    (46, 356, 160, 0, (14, 0, 8, 0, 0, 0), "Inferno", "Infierno", "Strike with a raging blaze.", "Ataca con un gran fuego."),
    (47, 341, 90, 20, (11, 3, 5, 0, 3, 0), "Soot", "Holl\xedn", "Blind a foe with black smoke.", "Ciega con humo negro."),
    (50, 350, 120, 23, (12, 4, 6, 0, 2, 0), "Nova", "Nova", "Stun a foe with a burst of fire.", "Paraliza con una gran llama."),
    (53, 355, 110, 12, (13, 3, 7, 2, 0, 0), "Igneous", "Lava", "Strike to lower a foe's Defense.", "Golpea y baja la defensa."),
    (68, 368, 110, 23, (11, 4, 5, 0, 5, 0), "Volt", "Voltio", "Stun a foe with lightning.", "Paraliza con un rayo."),
    (70, 370, 95, 24, (10, 8, 3, 0, 4, 0), "Dream", "Sue\xf1o", "Strike and put a foe to sleep.", "Golpea y duerme al enemigo."),
    (72, 372, 115, 16, (12, 5, 5, 0, 5, 1), "Twister", "Remolino", "Strike to lower Resistance.", "Golpea y baja la resistencia."),
    (74, 374, 125, 27, (12, 6, 6, 0, 6, 2), "Umbra", "Sombra", "Strike that may fell a foe.", "Golpe que puede derrotar."),
    (79, 377, 130, 23, (12, 4, 5, 0, 6, 2), "Aurora", "Aurora", "Stun a foe with a wind strike.", "Paraliza con un golpe de viento."),
]
# --- Psinergias inventadas: numero, quien, nivel, animacion de, icono de, blanco, clase, elemento, efecto, alcance, PP, poder ---
FOES, ALLIES = 1, 2
HIT, HELP, CURE = 0x85, 0x82, 0xC1 & 0x8F | 0x80
SPELLS = [
    (18, 0, 16, 206, 7, FOES, HIT, VENUS, 0, 2, 12, 120, "Gaia Fang", "Garra de Gaia", "Attack with a giant stone fang.", "Ataque con una garra de piedra."),
    (19, 0, 38, 646, 5, FOES, HIT, VENUS, 13, 3, 26, 250, "Black Quake", "Temblor negro", "Attack that can drop Defense.", "Ataque que puede bajar la defensa."),
    (20, 0, 62, 724, 9, FOES, HIT, VENUS, 0, 6, 45, 370, "Titan Fall", "Golpe tit\xe1n", "Attack with the fall of a titan.", "Ataque con la fuerza de un tit\xe1n."),
    (81, 1, 17, 681, 48, FOES, HIT, MARS, 0, 2, 12, 125, "Flame Roll", "Rueda \xedgnea", "Attack with a rolling flame.", "Ataque con una rueda de fuego."),
    (82, 1, 39, 682, 50, FOES, HIT, MARS, 0, 1, 28, 340, "Dragon Rise", "Drag\xf3n rojo", "Attack with a rising dragon.", "Ataque con un drag\xf3n de fuego."),
    (83, 1, 63, 683, 53, FOES, HIT, MARS, 0, 6, 46, 375, "Burning Star", "Gran astro", "Attack with a burning star.", "Ataque con un astro ardiente."),
    (84, 2, 16, 635, 78, FOES, HIT, JUPITER, 19, 3, 12, 115, "Toxic Gale", "Viento t\xf3xico", "Attack that can poison foes.", "Ataque que puede envenenar."),
    (85, 2, 38, 717, 77, FOES, HIT, JUPITER, 23, 1, 26, 310, "Storm Edge", "Filo tormenta", "Attack that can stun a foe.", "Ataque que puede paralizar."),
    (86, 2, 62, 434, 74, FOES, HIT, JUPITER, 0, 6, 45, 370, "Sky Wrath", "Ira del cielo", "Attack with the wrath of the sky.", "Ataque con la ira del cielo."),
    (42, 3, 16, 97, 96, ALLIES, CURE, MERCURY, 0, 255, 14, 120, "Healing Rain", "Lluvia de vida", "Restore 120 HP to the whole party.", "Recupera 120 PV a todo el equipo."),
    (43, 3, 38, 651, 29, FOES, HIT, MERCURY, 24, 3, 26, 250, "Frozen Moon", "Luna helada", "Attack that can put foes to sleep.", "Ataque que puede dormir."),
    (44, 3, 62, 98, 98, ALLIES, CURE, MERCURY, 0, 255, 40, 800, "Sacred Tide", "Marea sagrada", "Restore 800 HP to the whole party.", "Recupera 800 PV a todo el equipo."),
    (21, 4, 16, 672, 6, FOES, HIT, VENUS, 0, 1, 11, 170, "Grave Lance", "Gran lanza", "Attack with a crushing weight.", "Ataque con un gran peso."),
    (22, 4, 39, 430, 5, FOES, HIT, VENUS, 20, 3, 27, 245, "Dark Gaia", "Gaia oscura", "Attack that can blind foes.", "Ataque que puede cegar."),
    (23, 4, 63, 647, 9, FOES, HIT, VENUS, 26, 6, 46, 375, "World's End", "Fin del mundo", "Attack with the end of the world.", "Ataque con el fin del mundo."),
    (130, 5, 15, 673, 45, FOES, HIT, MARS, 0, 4, 14, 115, "Star Shower", "Lluvia \xedgnea", "Attack with a shower of stars.", "Ataque con una lluvia de astros."),
    (131, 5, 37, 103, 103, ALLIES, HELP, MARS, 6, 255, 22, 0, "War Flame", "Gran llama", "Sharply boost the party's Attack.", "Aumenta mucho el ataque del equipo."),
    (132, 5, 61, 514, 59, FOES, HIT, MARS, 0, 6, 46, 380, "Solar Rage", "Furia del sol", "Attack with the rage of the sun.", "Ataque con la furia del sol."),
    (158, 6, 15, 107, 107, ALLIES, HELP, JUPITER, 10, 255, 14, 0, "Wind Veil", "Velo de aire", "Sharply boost the party's Defense.", "Aumenta mucho la defensa del equipo."),
    (159, 6, 37, 444, 80, FOES, HIT, JUPITER, 23, 3, 26, 250, "Thunder Wing", "Ala de trueno", "Attack that can stun foes.", "Ataque que puede paralizar."),
    (208, 6, 61, 515, 71, FOES, HIT, JUPITER, 0, 6, 45, 370, "Heaven's Eye", "Luz del cielo", "Attack with the light of heaven.", "Ataque con la luz del cielo."),
    (209, 7, 18, 669, 34, FOES, HIT, MERCURY, 0, 4, 16, 130, "Sea Fury", "Furia del mar", "Attack with the fury of the sea.", "Ataque con la furia del mar."),
    (239, 7, 40, 428, 29, FOES, HIT, MERCURY, 13, 3, 27, 255, "Black Frost", "Hielo negro", "Attack that can drop Defense.", "Ataque que puede bajar la defensa."),
    (240, 7, 64, 676, 35, FOES, HIT, MERCURY, 0, 6, 45, 370, "Leviathan", "Gran marea", "Attack with the wrath of the sea.", "Ataque con la ira del mar."),
]
SPELLS += hechizos.spells()
# Nivel de cada una: nueve tandas en las que casi cada nivel aprende alguien, los magos antes, y todas antes del piso 200.
# Dentro de cada personaje se conserva el orden en que estaban.
WAVES = [6, 15, 24, 34, 43, 53, 63, 72, 82]
TURN = [4, 5, 0, 2, 6, 1, 3, 7]
for who in range(8):
    mine = sorted((s for s in SPELLS if s[1] == who), key=lambda s: s[2])
    assert len(mine) == len(WAVES)
    for wave, s in zip(WAVES, mine):
        SPELLS[SPELLS.index(s)] = s[:2] + (wave + TURN[who],) + s[3:]
used = [s[0] for s in SPELLS] + list(BLOW_ROWS.values())
assert len(set(used)) == len(used)
for n in used:
    assert not any(rom[ABILITIES + n * 12:][:12]), n


def text(s):
    return '"' + "".join(c if 32 <= ord(c) < 127 and c != '"' else "\\%03o" % ord(c) for c in s) + '"'


out = ["/* Generado por tools/torre/pisos.py: no editar. */", ""]
out.append("#ifndef GS_ONLY_STOCKS\n#define GS_TOWER_SPECIES %d\nstatic const struct Floor floors[GS_TOWER_FLOORS] = {" % len(fought))
for f, (rows, counts) in enumerate(floors, 1):
    pad = lambda v: ", ".join(map(str, (v + [0] * KINDS)[:KINDS]))
    out.append("\t{ { %s }, { %s }, %d, %d, %d }," % (pad(rows), pad(counts), djinn.get(f, -1), summons.get(f, -1), GEAR[f // 5 - 1][0] if f % 5 == 0 else 0))
out += ["};", "#else", "/* Lo que se vende en cada tramo de diez pisos */", "static const uint16_t stocks[GS_STOCK_PARTS][GS_TOWER_STOCK] = {"]
for row in stock:
    out.append("\t{ " + ", ".join(map(str, row)) + " },")
out += ["};", "#endif", ""]
data = pathlib.Path(__file__).resolve().parents[2] / "mgba/src/platform/3ds"
(data / "gs-towerfloors.h").write_text("\n".join(out), "utf8", newline="\n")

out = ["/* Generado por tools/torre/pisos.py: no editar. Textos con un byte por letra, como en los juegos. */", ""]
out.append("static const struct Piece pieces[GS_GEAR] = {")
for k, g in enumerate(GEAR):
    i, kind, users, _, _, unleash, effects, en, name, es, nombre, dEn, dEs = g
    floor = FLOOR_OF[k]
    attack = strong(kind, floor) if kind == WEAPON else 5 + (k + 1) // 2 if i == 135 else 0
    if k >= 48 and kind == SHIELD and dEn.startswith("Gloves"):
        attack = 4 + floor // 8
    defense = 0 if kind in (WEAPON, RING) else min(127, strong(kind, floor))
    row = next((BLOW for n, BLOW in objetos.BLOWS.items() if BLOW_ROWS[n] == unleash), None)
    element = row[1] if row else rom[ABILITIES + unleash * 12 + 2] if unleash else 4
    fx = ", ".join("{ %d, %d }" % e for e in effects) or "{ 0 }"
    out.append("\t{ %d, %d, 0x%02X, %d, %d, %d, %d, %d, { %s },\n\t\t{ %s, %s }, { %s, %s } }," % (
        i, kind, users, min(attack, 999), defense, unleash, element, floor, fx, text(chr(0x1D) + chr(en) + name), text(chr(0x1D) + chr(es) + nombre), text(dEn), text(dEs)))
out += ["};", "", "static const struct Power powers[GS_POWERS] = {"]
for n, like, strength, effect, stats, en, es, dEn, dEs in DJINN:
    row = rom[ABILITIES + like * 12:][:12]
    element = n // 20
    out.append("\t{ %d, %d, { %d, %d, %d, %d }, 0, %d, 0, %d, -1, 0, { %s }, { %s, %s }, { %s, %s } }," % (
        300 + n, like, row[0], row[1], element, row[3] if effect < 0 else effect, row[8], strength, ", ".join(map(str, stats)), text(en), text(es), text(dEn), text(dEs)))
for n, who, level, like, icon, target, kind, element, effect, reach, pp, strength, en, es, dEn, dEs in SPELLS:
    out.append("\t{ %d, %d, { %d, 0x%02X, %d, %d }, %d, %d, %d, %d, %d, %d, { 0 }, { %s, %s }, { %s, %s } }," % (
        n, like, target, kind, element, effect, u16(ABILITIES + icon * 12 + 4), reach, pp, strength, who, level, text(en), text(es), text(dEn), text(dEs)))
for key, (like, element, effect, strength, en, es) in objetos.BLOWS.items():
    row = rom[ABILITIES + like * 12:][:12]
    out.append("\t{ %d, %d, { %d, %d, %d, %d }, 0, %d, 0, %d, -2, 0, { 0 }, { %s, %s }, { \"\", \"\" } }," % (
        BLOW_ROWS[key], like, row[0], row[1], element, effect, row[8], strength, text(en), text(es)))
out += ["};", "", "/* Dibujos propios (iconos.py): dos puntos por byte */", "static const uint8_t drawings[GS_GEAR][128] = {"]
for d in drawings:
    out.append("\t{ " + ", ".join("0x%02X" % (d[j] | d[j + 1] << 4) for j in range(0, 256, 2)) + " },")
out += ["};", ""]
print("GS_GEAR", len(GEAR), "GS_PRIZES", PRIZES, "GS_POWERS", len(DJINN) + len(SPELLS) + len(objetos.BLOWS), "ventana", WINDOW)
(data / "gs-towergear.h").write_text("\n".join(out), "utf8", newline="\n")

print("enemigos distintos en la torre:", len(fought), "| objetos en venta:", sum(map(len, stock)), "| ventana", WINDOW)
print("poder de armas", power[1][::12], "| nuestras", [(f, strong(1, f)) for f in (5, 100, 200, 300, 400, 600, 800)])
names = {rom[ENEMIES + r * 76:][:15] for r in fought}
