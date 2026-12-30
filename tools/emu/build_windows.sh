#!/usr/bin/env bash
# Build a portable x64 GUI application from Git Bash or a cross compiler.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
TARGET_OS=windows
source "$ROOT/tools/emu/sources.sh"
mkdir -p "$ROOT/build/windows"
cd "$ROOT/build/windows"

CXX=${CXX:-x86_64-w64-mingw32-clang++}
PYTHON=${PYTHON:-python3}
command -v "$CXX" >/dev/null || { echo "Install LLVM-MinGW and add bin to PATH" >&2; exit 1; }
version=2.32.10
archive="SDL2-devel-$version-mingw.tar.gz"
digest=83a5d74012311edc3c0d40ea6faecbe57ad692aa033fa5dc273cc937e3938ff2
if [[ ! -f "$archive" ]]; then
  curl --fail --location --retry 3 -o "$archive.part" \
    "https://github.com/libsdl-org/SDL/releases/download/release-$version/$archive"
  mv "$archive.part" "$archive"
fi
"$PYTHON" -c 'import hashlib, pathlib, sys
if hashlib.sha256(pathlib.Path(sys.argv[1]).read_bytes()).hexdigest() != sys.argv[2]:
    sys.exit("SDL2 checksum mismatch. Remove " + sys.argv[1] + " and retry.")' "$archive" "$digest"
sdl="SDL2-$version/x86_64-w64-mingw32"
tar -xf "$archive" "$sdl" "SDL2-$version/LICENSE.txt"

prepareSketch
# MinGW exposes gmtime_r for the journey clock with POSIX extensions enabled.
# Link the C++ runtime statically and explicitly select the SDL DLL import library.
"$CXX" "${CXXFLAGS_COMMON[@]}" -I"$sdl/include/SDL2" -DNOMINMAX -D_POSIX_C_SOURCE=200809L \
  -mwindows -static -s -Wl,--stack,8388608 -o TamaPoke.exe "${EMU_SOURCES[@]}" \
  -lmingw32 "$sdl/lib/libSDL2main.a" "$sdl/lib/libSDL2.dll.a" -lshell32
"$PYTHON" "$ROOT/tools/emu/package_windows.py" "$sdl"
