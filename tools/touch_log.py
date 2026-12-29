#!/usr/bin/env python3
"""Touch monitor: python3 tools/touch_log.py (Ctrl-C to quit)."""
import argparse
import serial
from send_sd import find_port

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--port')
port = parser.parse_args().port or find_port()
ser = serial.Serial(port, 115200, timeout=1)
print(f"listening on {port}... touch the screen (Ctrl-C to quit)")
try:
    while True:
        line = ser.readline().decode(errors='replace').strip()
        if line:
            print(line)
except KeyboardInterrupt:
    pass
