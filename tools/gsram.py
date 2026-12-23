#!/usr/bin/env python3
"""Herramienta para verificar el mapa de RAM de Golden Sun usando savestates de mGBA.

Uso:
  python tools/gsram.py dump  estado.ss1            -> extrae EWRAM a estado.ewram.bin y muestra lo que sabemos
  python tools/gsram.py find  estado.ss1 Isaac      -> busca un texto en EWRAM
  python tools/gsram.py findv estado.ss1 120 [2]    -> busca un número (u8/u16/u32 según tamaño, por defecto 2)
  python tools/gsram.py diff  a.ss1 b.ss1           -> lista los bytes de EWRAM que cambian entre dos estados

Formato de savestate de mGBA (include/mgba/internal/gba/serialize.h):
  estado de 0x61000 bytes; IWRAM en 0x19000 y EWRAM en 0x21000 (0x40000 bytes).
  Si el fichero es PNG, el estado va comprimido con zlib en el chunk 'gbAs'.
"""
import struct
import sys
import zlib

STATE_SIZE = 0x61000
IWRAM_OFF, IWRAM_SIZE = 0x19000, 0x8000
EWRAM_OFF, EWRAM_SIZE = 0x21000, 0x40000
EWRAM_BASE = 0x02000000

CHAR_BASE = 0x500       # Golden Sun 1; en Golden Sun 2 es 0x520
CHAR_STRIDE = 0x14C     # FUENTE (autotracker de Karanum)
CHAR_NAMES = ["Isaac", "Garet", "Ivan", "Mia", "Felix", "Jenna", "Sheba", "Piers"]
ELEMENTS = ["Venus", "Mercurio", "Marte", "Jupiter"]


def load_state(path):
    data = open(path, "rb").read()
    if data[:8] == b"\x89PNG\r\n\x1a\n":
        pos = 8
        while pos < len(data):
            length, ctype = struct.unpack(">I4s", data[pos:pos + 8])
            if ctype == b"gbAs":
                state = zlib.decompress(data[pos + 8:pos + 8 + length])
                break
            pos += 12 + length
        else:
            sys.exit("PNG sin chunk gbAs: no es un savestate de mGBA")
    else:
        state = data
    if len(state) < STATE_SIZE:
        sys.exit(f"Tamaño de estado inesperado: {len(state):#x} (se esperaba {STATE_SIZE:#x})")
    return state


def ewram(state):
    return state[EWRAM_OFF:EWRAM_OFF + EWRAM_SIZE]


def u16(m, a):
    return struct.unpack_from("<H", m, a)[0]


def cmd_dump(path):
    m = ewram(load_state(path))
    out = path + ".ewram.bin"
    open(out, "wb").write(m)
    print(f"EWRAM guardada en {out}\n")

    print(f"En partida (0x02000428 > 1): {u16(m, 0x428)}")
    joined = m[0x40]
    print("Personajes unidos (flags 0-7):", [n for i, n in enumerate(CHAR_NAMES) if joined >> i & 1])

    bits = int.from_bytes(m[0x46:0x46 + 10], "little")
    for e, name in enumerate(ELEMENTS):
        count = bin(bits >> (e * 20) & 0xFFFFF).count("1")
        print(f"Djinn {name:9s}: {count}")

    print("\nBloques de personaje (Golden Sun 1, base 0x02000500, stride 0x14C):")
    for i, name in enumerate(CHAR_NAMES):
        base = CHAR_BASE + i * CHAR_STRIDE
        raw = m[base:base + 16]
        text = raw.split(b"\0")[0].decode("latin-1", "replace")
        items = [u16(m, base + 0xD8 + 2 * s) & 0x1FF for s in range(15)]
        print(f"  {name:6s} @0x{EWRAM_BASE + base:08X}  texto+0x00={text!r:14s} "
              f"objetos={[hex(x) for x in items if x]}")
        print(f"         primeros 0x40 bytes: {m[base:base + 0x40].hex(' ')}")


def cmd_find(path, text):
    m = ewram(load_state(path))
    needle = text.encode("latin-1")
    pos = m.find(needle)
    if pos < 0:
        print("No encontrado")
    while pos >= 0:
        print(f"0x{EWRAM_BASE + pos:08X}")
        pos = m.find(needle, pos + 1)


def cmd_findv(path, value, size=2):
    m = ewram(load_state(path))
    fmt = {1: "<B", 2: "<H", 4: "<I"}[size]
    needle = struct.pack(fmt, value)
    hits = []
    pos = m.find(needle)
    while pos >= 0 and len(hits) < 200:
        hits.append(pos)
        pos = m.find(needle, pos + 1)
    for h in hits:
        print(f"0x{EWRAM_BASE + h:08X}")
    print(f"{len(hits)} coincidencias")


def cmd_diff(a, b):
    ma, mb = ewram(load_state(a)), ewram(load_state(b))
    n = 0
    for i in range(EWRAM_SIZE):
        if ma[i] != mb[i]:
            n += 1
            if n <= 400:
                print(f"0x{EWRAM_BASE + i:08X}: {ma[i]:02X} -> {mb[i]:02X}")
    print(f"{n} bytes distintos")


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    cmd = sys.argv[1]
    if cmd == "dump":
        cmd_dump(sys.argv[2])
    elif cmd == "find":
        cmd_find(sys.argv[2], sys.argv[3])
    elif cmd == "findv":
        cmd_findv(sys.argv[2], int(sys.argv[3], 0), int(sys.argv[4]) if len(sys.argv) > 4 else 2)
    elif cmd == "diff":
        cmd_diff(sys.argv[2], sys.argv[3])
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
