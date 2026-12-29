#!/bin/bash
# Compile and flash TamaPoke to a connected board.
#
#   bash tools/flash.sh            # find the port, compile, upload
#   bash tools/flash.sh --monitor  # ...then open the serial console
#   bash tools/flash.sh -p "$PORT"
#
set -e
cd "$(dirname "$0")/.."

FQBN="esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB"
PORT=""
MONITOR=0
while [ $# -gt 0 ]; do
  case "$1" in
    -p|--port) PORT="$2"; shift 2;;
    --monitor|-m) MONITOR=1; shift;;
    *) echo "unknown option: $1"; exit 2;;
  esac
done

if [ -z "$PORT" ]; then
  shopt -s nullglob
  ports=(/dev/cu.usbmodem* /dev/cu.wchusbserial* /dev/cu.SLAB* /dev/ttyACM* /dev/ttyUSB*)
  if (( ${#ports[@]} == 1 )); then
    PORT="${ports[0]}"
  elif (( ${#ports[@]} > 1 )); then
    echo "Multiple serial devices. Use --port after checking arduino-cli board list."
    exit 1
  fi
fi

if [ -z "$PORT" ]; then
  cat <<'EOF'
No board found.

  1. Plug the board in with a USB-C cable that carries DATA. A charge-only
     cable is the single most common reason nothing appears.
  2. Re-run this script.

If it still does not appear, put the board in download mode by hand:
  hold BOOT, tap RESET, release BOOT -- then re-run.

List devices with arduino-cli board list and pass --port to select one.
EOF
  exit 1
fi

echo "Board on $PORT"
echo
echo "NOTE: flashing replaces the app partition and leaves NVS alone, so the pet"
echo "      normally survives. If this board has a run you care about, EXPORT it"
echo "      first over the serial console and keep the block -- it is the only"
echo "      way back if anything goes wrong."
echo

echo "Compiling..."
bash tools/build_web.sh 175

echo "Uploading..."
arduino-cli upload -p "$PORT" --fqbn "$FQBN" --input-dir build/175/output build/175/TamaPoke

echo
echo "Done. TamaPoke Ultimate on $PORT"

if [ "$MONITOR" = "1" ]; then
  echo "Opening the console at 115200 -- ctrl-C to leave."
  arduino-cli monitor -p "$PORT" --config baudrate=115200
else
  echo "Serial console:  arduino-cli monitor -p $PORT --config baudrate=115200"
fi
