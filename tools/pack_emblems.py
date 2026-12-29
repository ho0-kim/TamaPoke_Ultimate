"""Build numbered type emblems for IDs without an animated source in the bundle."""
import struct
from pathlib import Path

from dex_data import DEX, TYPE_ACCENTS
from gen_dex import rgb565

MONS = Path(__file__).resolve().parent / 'sdcard/mons'
EMBLEMS = (514, 516, 520, 522, 523, 538, 558, 564, 565, 591, 592, 616, 626,
           668, 732, 735, 756, 765, 838, 839, 866, 870, 893, 931, 942, 943, 944,
           947, 949, 950, 954, 956, 973, 986, 993, 999, 1001, 1002, 1008, 1014, 1022, 1023)
DIGITS = ('75557', '26227', '71747', '71717', '55711', '74717', '74757', '71111', '75757', '75717')


def frame(number, lift):
    pixels = bytearray([255] * 40 * 40)
    for row in range(36):
        for col in range(40):
            x, y = abs(2 * col - 39), abs(2 * row - 35)
            edge = max(x, y, x + y - 18)
            if edge >= 36:
                continue
            color = 0 if edge >= 32 else 2 if edge >= 28 else 1
            if x < 32 and y < 14:
                color = 0
            if x + abs(row - 6) * 2 < 6 or x + abs(row - 29) * 2 < 6:
                color = 3
            pixels[(row + 3 - lift) * 40 + col] = color
    label = str(number)
    for i, digit in enumerate(label):
        for y, bits in enumerate(DIGITS[int(digit)]):
            for x in range(3):
                if int(bits) & (4 >> x):
                    start = (16 - lift + y * 2) * 40 + 21 - 4 * len(label) + i * 8 + x * 2
                    pixels[start:start + 2] = pixels[start + 40:start + 42] = b'\x03\x03'
    return pixels


def pack(number, shiny):
    accent = rgb565(TYPE_ACCENTS[DEX[number - 1][3]])
    pal = (0x1927, accent, 0xFFD0 if shiny else 0xC71C, 0xFFFF)
    return (struct.pack('<4sBH4H', b'TPK2', 1, len(pal), *pal)
            + struct.pack('<4B2H', 0, 40, 40, 2, 540, 380) + frame(number, 0) + frame(number, 2))


if __name__ == '__main__':
    MONS.mkdir(parents=True, exist_ok=True)
    for dex in EMBLEMS:
        for shiny in (False, True):
            path = MONS / ('p%s%03d.bin' % ('s' if shiny else '', dex))
            if not path.exists():
                path.write_bytes(pack(dex, shiny))
