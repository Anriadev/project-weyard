#!/bin/bash
# Compila mGBA (con el panel de Golden Sun) para 3DS.
# Uso (desde PowerShell):  D:\devkitPro\msys2\usr\bin\bash.exe -l "<carpeta del proyecto>/build.sh"
set -e
ROOT="$(cd "$(dirname "$0")" && pwd)"
SRC="$ROOT/mgba"
BUILD="$SRC/build-3ds"
OUT="$ROOT/dist"

mkdir -p "$BUILD" "$OUT"
cd "$BUILD"

if [ ! -f CMakeCache.txt ]; then
	cmake -G 'Unix Makefiles' \
		-DCMAKE_TOOLCHAIN_FILE=../src/platform/3ds/CMakeToolchain.txt \
		-DCMAKE_BUILD_TYPE=Release \
		-DCMAKE_DEPENDS_USE_COMPILER=OFF \
		..
fi

# Solo el ELF: los objetivos .3dsx/.cia de mGBA piden bannertool, que devkitPro no trae.
make -j8 mgba.elf

cd 3ds
# Icono y banner propios (el Python de Windows, que es el que tiene Pillow)
PYTHON="$(command -v python || command -v python3 || command -v py)"
if command -v cygpath >/dev/null; then
	APPDATA="$(cygpath -w -F 26)" "$PYTHON" -W ignore "$(cygpath -m "$ROOT")/tools/portada.py" .
else
	"$PYTHON" -W ignore "$ROOT/tools/portada.py" .
fi
smdhtool --create 'Project Weyard' 'Project Weyard: Golden Sun 1 + 2' 'anriadev (con mGBA)' icono.png mgba.smdh
3dsxtool mgba.elf mgba.3dsx --smdh=mgba.smdh
cp mgba.3dsx "$OUT/ProjectWeyard.3dsx"
echo "OK -> $OUT/ProjectWeyard.3dsx"

# .cia para instalar con FBI. makerom no viene con devkitPro: esta en tools/makerom
MAKEROM="$ROOT/tools/makerom/makerom.exe"
if [ -f "$MAKEROM" ]; then
	# Identificador propio, para no pisar a mGBA si esta instalado
	sed -e 's/^\( *Title  *: \).*/\1"Project Weyard"/' -e 's/CTR-P-MGBA/CTR-H-GS12/' -e 's/0xD721/0xF6512/' \
		"$SRC/src/platform/3ds/cia.rsf.in" > gs3ds.rsf
	"${DEVKITARM:-/opt/devkitpro/devkitARM}/bin/arm-none-eabi-strip" -o gs3ds-stripped.elf mgba.elf
	"$MAKEROM" -f cia -o gs3ds.cia -rsf gs3ds.rsf -target t -exefslogo -elf gs3ds-stripped.elf \
		-icon mgba.smdh -banner banner.bnr -major 1 -minor 0 -micro 0
	cp gs3ds.cia "$OUT/ProjectWeyard.cia"
	echo "OK -> $OUT/ProjectWeyard.cia"
fi
