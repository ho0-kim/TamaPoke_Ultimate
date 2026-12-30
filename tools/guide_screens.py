"""Capture the round firmware display with disposable emulator saves."""
from pathlib import Path
from gen_species_names import LANGS as LANGS_BY_ID
import struct
import subprocess
import tempfile
import zlib

ROOT = Path(__file__).resolve().parents[1]


def chunk(tag, data):
    return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data))


def png(ppm):
    magic, dims, depth, rgb = ppm.read_bytes().split(b'\n', 3)
    w, h = map(int, dims.split())
    assert magic == b'P6' and depth == b'255' and len(rgb) == w*h*3 and w == h
    scan = bytearray()
    for y in range(h):
        scan.append(0)
        line = bytearray(w * 4)
        for i in range(3):
            line[i::4] = rgb[y*w*3+i:(y+1)*w*3:3]
        radius = int((w*w - (2*y+1-w)**2)**0.5 / 2)
        line[2*w-4*radius+3:2*w+4*radius:4] = b'\xff' * (2*radius)
        scan.extend(line)
    return (b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>2I5B', w,h,8,6,0,0,0))
            + chunk(b'IDAT', zlib.compress(scan, 9)) + chunk(b'IEND', b''))


def main():
    with tempfile.TemporaryDirectory() as tmp:
        ppm = Path(tmp) / 'panel.ppm'
        for index, lang in enumerate([key.lower() for key in LANGS_BY_ID]):
            directory = ROOT / 'web/screens' / lang
            directory.mkdir(parents=True, exist_ok=True)
            for shot in ('main biome0 starter progress bath menu train passport dig guide gallery journey journeyshort journeyhome journeyquest journeymap journeycard evobag evotool '
                         'btlmenu btlmoves galar moves clock0 partyfull wallet gifts outings evolution experience stadium battles encounter practice tower cup trainers pick order ordered btlswitch').split():
                save = Path(tmp) / f'{lang}-{shot}.nvs'
                subprocess.run(['tools/emu/tamapoke-emu', '--save', save, '--lang', str(index),
                                '--hour', '12', '--dex', '133' if shot == 'evolution' else '191' if shot in ('evobag','evotool') else '25', '--lvl', '24', '--shot', shot,
                                '--out', ppm], cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
                (directory / f'{shot}.png').write_bytes(png(ppm))
                ppm.unlink()


if __name__ == '__main__':
    main()
