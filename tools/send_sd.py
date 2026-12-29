#!/usr/bin/env python3
"""Sends the packed sprites to the board's SD over USB.

  python3 tools/send_sd.py                  # sends tools/sdcard/mons/*.bin
  python3 tools/send_sd.py --port "$PORT"
  python3 tools/send_sd.py --ls             # lists what is on the SD
  python3 tools/send_sd.py --only thumbs    # send just the files matching
"""
import argparse
import glob
import os
import sys
import time


def find_port():
    from serial.tools import list_ports
    ports = [port.device for port in list_ports.comports() if port.vid is not None]
    if len(ports) != 1:
        sys.exit("Select a USB device with --port (python3 -m serial.tools.list_ports)")
    return ports[0]


def wait_line(ser, expect, timeout=10):
    end = time.monotonic() + timeout
    while time.monotonic() < end:
        line = ser.readline().decode(errors='replace').strip()
        if not line:
            continue
        if line != "#":
            print(f"  board: {line}")
        if line == expect:
            return True
        if line == 'ERR':
            return False
    return False


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--port')
    ap.add_argument('--ls', action='store_true')
    ap.add_argument('--only', help='only send files whose name contains this')
    args = ap.parse_args()

    try:
        import serial
    except ImportError:
        sys.exit("USB upload requires pyserial. Install with python3 -m pip install pyserial.")
    port = args.port or find_port()
    print(f"port {port}")
    ser = serial.Serial(port, 115200, timeout=1)
    try:
        transfer(ser, args)
    finally:
        ser.close()


def transfer(ser, args):
    time.sleep(1.5)
    ser.reset_input_buffer()

    if args.ls:
        ser.write(b'LS\n')
        if not wait_line(ser, 'DONE', 5):
            sys.exit('The board did not confirm the file listing.')
        return

    files = sorted(glob.glob(os.path.join(os.path.dirname(__file__), 'sdcard', 'mons', '*.bin')))
    if not files:
        sys.exit("no .bin files; run python3 tools/unpack_sd.py first")
    if args.only:
        files = [f for f in files if args.only in os.path.basename(f)]
        if not files:
            sys.exit(f"nothing matches --only {args.only}")
        print(f"--only {args.only}: {len(files)} file(s)")

    for path in files:
        size = os.path.getsize(path)
        name = f"mons/{os.path.basename(path)}"
        print(f"-> {name} ({size/1024:.0f} KB)")
        ser.write(f"PUT {name} {size}\n".encode())
        if not wait_line(ser, 'OK', 5):
            sys.exit(f"{name}: no PUT acknowledgement")
        t0 = time.monotonic()
        with open(path, 'rb') as f:
            while chunk := f.read(2048):
                ser.write(chunk)
                if not wait_line(ser, '#', 15):
                    sys.exit(f"{name}: block transfer failed")
        if not wait_line(ser, 'DONE', 30):
            sys.exit(f"{name}: the board did not confirm the write")
        kbs = size / 1024 / max(0.01, time.monotonic() - t0)
        print(f"   ok ({kbs:.0f} KB/s)")
    print("done")


if __name__ == '__main__':
    main()
