"""Compila guiones.c para la GBA y deja los bytes en gs-towerscripts.h."""
import os
import subprocess
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "../../mgba/src/platform/3ds/gs-towerscripts.h")
TOOLS = os.path.join(os.environ.get("DEVKITARM_WIN", "D:/devkitPro/devkitARM"), "bin/arm-none-eabi-")
AT = 0x08FB8000

with tempfile.TemporaryDirectory() as tmp:
    ld, elf, raw = (os.path.join(tmp, n) for n in ("g.ld", "g.elf", "g.bin"))
    with open(ld, "w") as f:
        f.write("SECTIONS { . = 0x%08X; .all : { *(.first) *(.text*) *(.glue*) *(.rodata*) } /DISCARD/ : { *(.ARM*) *(.comment) *(.data*) *(.bss*) } }" % AT)
    subprocess.check_call([TOOLS + "gcc", "-mcpu=arm7tdmi", "-mthumb", "-mthumb-interwork", "-Os", "-std=gnu11", "-Wall", "-ffreestanding", "-fcall-used-r4", "-fno-toplevel-reorder",
                           "-nostdlib", "-T", ld, "-o", elf, os.path.join(HERE, "guiones.c"), "-lgcc", "-Wl,--entry=0"])
    subprocess.check_call([TOOLS + "objcopy", "-O", "binary", elf, raw])
    data = open(raw, "rb").read()
data += bytes(-len(data) % 4)
lines = ["\t" + ", ".join("0x%02X" % b for b in data[i:i + 16]) + "," for i in range(0, len(data), 16)]
with open(OUT, "w", newline="\n") as f:
    f.write("/* Generado por tools/torre/guiones.py a partir de guiones.c */\n#define SCRIPTS 0x%06X\nstatic const uint8_t scripts[] = {\n%s\n};\n" % (AT - 0x08000000, "\n".join(lines)))
print(len(data), "bytes")
