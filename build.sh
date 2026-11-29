#!/bin/sh
# Build Hookshot. Run this inside the cross-compile container (aarch64 toolchain with SDL2),
# or in MSYS2 MinGW64 on Windows to make a PC test build (set PC=1).
#   ./build.sh          -> builds ./hookshot and assembles ./dist/Hookshot (copy that folder to the SD card)
#   PC=1 ./build.sh     -> builds hookshot(.exe) for this machine, no packaging
set -e
cd "$(dirname "$0")"

# 1. Find the compiler
if [ -n "$PC" ]; then CC=${CC:-gcc}
elif [ -n "$CC" ]; then :
elif [ -n "$CROSS_COMPILE" ] && command -v "${CROSS_COMPILE}gcc" >/dev/null 2>&1; then CC="${CROSS_COMPILE}gcc"
else
  CC=$(ls /opt/*/bin/*aarch64*-gcc /usr/bin/aarch64*-gcc 2>/dev/null | head -n1)
  [ -z "$CC" ] && CC=$(command -v aarch64-linux-gnu-gcc || true)
fi
[ -z "$CC" ] && { echo "ERROR: no compiler found. Set CC=/path/to/aarch64-...-gcc or CROSS_COMPILE=prefix-"; exit 1; }
echo "Compiler: $CC"

# 2. Find SDL2 flags
if command -v sdl2-config >/dev/null 2>&1; then SDL="$(sdl2-config --cflags --libs)"
elif command -v pkg-config >/dev/null 2>&1 && pkg-config --exists sdl2; then SDL="$(pkg-config --cflags --libs sdl2)"
else
  H=$(find "${SYSROOT:-/opt}" /usr -path '*include/SDL2/SDL.h' 2>/dev/null | head -n1)
  [ -z "$H" ] && { echo "ERROR: SDL2 headers not found. Set SYSROOT or install SDL2 dev files for this toolchain."; exit 1; }
  INC=$(dirname "$H"); LIB=$(dirname "$(dirname "$(dirname "$H")")")/lib
  SDL="-I$INC -L$LIB -lSDL2"
fi
echo "SDL2 flags: $SDL"

# 3. Build
OUT=hookshot; [ -n "$PC" ] && case "$(uname -s)" in MINGW*|MSYS*) OUT=hookshot.exe;; esac
$CC -O2 -Wall hookshot.c -o "$OUT" $SDL -lm
echo "Built $OUT"

# 4. Package for the SD card (device build only)
if [ -z "$PC" ]; then
  rm -rf dist; mkdir -p dist/Hookshot
  cp hookshot launch.sh config.json dist/Hookshot/
  sed -i 's/\r$//' dist/Hookshot/launch.sh dist/Hookshot/config.json
  chmod +x dist/Hookshot/hookshot dist/Hookshot/launch.sh
  echo "Ready: copy dist/Hookshot to your SD card (Apps folder), after checking the layout against an existing app."
fi
