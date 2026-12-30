#!/bin/bash
# Run all host suites or filter by filename, e.g. run.sh sprite.
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
EMU="$(cd "$HERE/.." && pwd)"
ROOT="$(cd "$EMU/../.." && pwd)"
FILTER="${1:-}"
tests=()
for src in "$HERE"/*_test.cpp; do
  [[ -f "$src" && "${src##*/}" == *"$FILTER"* ]] && tests+=("$src")
done
if (( ${#tests[@]} == 0 )); then
  echo "No *_test.cpp matched '$FILTER' in $HERE" >&2
  exit 2
fi
source "$EMU/sources.sh"

command -v sdl2-config >/dev/null || { echo "SDL2 not found (brew install sdl2)" >&2; exit 1; }

# sketch.cpp + proto.h come from the normal build; this also proves the emulator
# still compiles before anything is tested against it
OUT="$(mktemp -d)"
OUT_FW="$OUT/firmware.log"
trap 'rm -rf "$OUT"' EXIT

bash "$EMU/build.sh" >/dev/null

# Arduino and the emulator generate sketch prototypes differently.
if [[ "${HOST_ONLY:-0}" != 1 ]] && command -v arduino-cli >/dev/null && arduino-cli core list | grep -q "^esp32:esp32 "; then
  FQBN="esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB"
  mkdir "$OUT/TamaPoke"
  cp "$ROOT"/*.ino "$ROOT"/*.cpp "$ROOT"/*.h "$OUT/TamaPoke/"
  if ! arduino-cli compile --fqbn "$FQBN" "$OUT/TamaPoke" >/dev/null 2>"$OUT_FW"; then
    echo "=== THE FIRMWARE DOES NOT COMPILE (the emulator does; that is not the same thing)"
    grep -i error "$OUT_FW" | head -5
    exit 1
  fi
fi

FLAGS=("${CXXFLAGS_COMMON[@]}" -DCARE_PACE_DEFAULT=0)

# these drive setup()/loop()/render(), so they need the sketch itself
needs_sketch() { case "$1" in rhythm_test|walk_test|networks_test|gifts_test|growth_test|passport_test|games46_test|hp_test|trip_test|wild_test|stepgoal_test|hardening_test|arena_test|powerloss_test|tilt_test|response_test|touchassist_test|touch_test|flush_test|joy_test|anim_test|swipe_test|lan_test|console_test|hit_test|starter_test|release_test|volume_test|night_test|cellnames_test) return 0;; *) return 1;; esac; }

# Standalone tests do not require game or Arduino stubs.
standalone() { case "$1" in font_test|synth_test|cry_test|powersave_test|gpsclock_test|sdwrite_test) return 0;; *) return 1;; esac; }

# sprite_test drives PmdMon straight off the sprite directory, so it needs the
# host's SD stubs but none of the sketch
needs_host() { case "$1" in sprite_test) return 0;; *) return 1;; esac; }

# Reuse the common objects across suites. Each executable has its own main,
# virtual clock, and Preferences file.
objects=()
for src in "${CORE[@]}" "$EMU"/{sketch,host_impl,font,clock}.cpp; do
  obj="$OUT/$(basename "$src" .cpp).o"
  g++ "${FLAGS[@]}" -c "$src" -o "$obj"
  if [[ "$(dirname "$src")" == "$ROOT" ]]; then objects+=("$obj"); fi
done

pass=0; fail=0
for src in "${tests[@]}"; do
  name="$(basename "$src" .cpp)"
  extra=()
  needs_sketch "$name" && extra=("$OUT/sketch.o" "$OUT/host_impl.o" "$OUT/font.o" "$OUT/clock.o")
  needs_host "$name" && extra=("$OUT/host_impl.o" "$OUT/font.o")
  srcs=("${objects[@]}")
  standalone "$name" && srcs=("$OUT/gbsynth.o" "$OUT/cry.o")
  mkdir "$OUT/$name.run"
  if ! g++ "${FLAGS[@]}" -o "$OUT/$name" "$src" "${srcs[@]}" "${extra[@]}" 2>"$OUT/$name.log"; then
    echo "=== $name: DID NOT COMPILE"; head -15 "$OUT/$name.log"; fail=$((fail+1)); continue
  fi
  echo "=== $name"
  status=0
  (cd "$OUT/$name.run" && "../$name") >"$OUT/$name.result" 2>&1 || status=$?
  sed -E '/^(TamaPoke fw|emu:|RTC )/d' "$OUT/$name.result"
  if [ "$status" -eq 0 ]; then
    pass=$((pass+1))
  else
    echo "    ^ $name FAILED"
    fail=$((fail+1))
  fi
done

echo
echo "suites passed: $pass, failed: $fail"
[ "$fail" -eq 0 ]
