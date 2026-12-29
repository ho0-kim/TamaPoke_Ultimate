# Shared inputs for the SDL build and native tests. ROOT is set by the caller.
CORE=("$ROOT"/{net_manager,cry,mina,gbsynth,pet,i18n,party,battle,link,trade,save,steps,weather,talk,album,sprite_codec}.cpp)
CXXFLAGS_COMMON=(-std=c++17 -O1 -Werror=return-type -Werror=format
  -I"$ROOT/tools/emu" -I"$ROOT" -DSPRITE_DIR="\"$ROOT/tools/sdcard/mons\"")
