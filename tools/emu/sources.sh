# Shared inputs for the SDL build and native tests. ROOT is set by the caller.
CORE=("$ROOT"/{net_manager,cry,mina,gbsynth,pet,i18n,party,battle,link,trade,save,steps,weather,talk,album,sprite_codec}.cpp)
CXXFLAGS_COMMON=(-std=c++17 -O1 -Werror=return-type -Werror=format
  -I"$ROOT/tools/emu" -I"$ROOT")
if [[ ${TARGET_OS:-} != windows ]]; then
  CXXFLAGS_COMMON+=(-DSPRITE_DIR="\"$ROOT/tools/sdcard/mons\"")
fi

prepareSketch() {
  "${PYTHON:-python3}" "$ROOT/tools/emu/genproto.py" "$ROOT/TamaPoke.ino"
  { echo '#include "proto.h"'; cat "$ROOT/TamaPoke.ino"; } > sketch.cpp
}

EMU_SOURCES=(sketch.cpp "$ROOT/tools/emu/wavout.cpp" "${CORE[@]}"
  "$ROOT/tools/emu"/{host_impl,font,clock,main_sdl}.cpp)
