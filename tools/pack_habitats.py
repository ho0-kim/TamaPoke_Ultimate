#!/usr/bin/env python3
"""Keep the original 48 packed scenes and rebuild the seven Ultimate landscapes."""
import argparse
from pathlib import Path
import tempfile

from biome_art import Landscape
from pack_bundle import write_pak
import unpack_sd

PACK = Path(__file__).resolve().parents[1] / 'web/sprites-habitats.pak'


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--check', action='store_true')
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as folder:
        root = Path(folder)
        unpack_sd.unpack(PACK, root)
        files = [root / f'{prefix}{i:02}.bin' for prefix, n in [('hab',36), ('scn',12)] for i in range(n)]
        for i in range(7):
            path = root / f'bio{i}.bin'
            path.write_bytes(Landscape(i).encode())
            files.append(path)
        result = root / PACK.name
        write_pak(result,files)
        if args.check:
            if PACK.read_bytes() != result.read_bytes():
                raise SystemExit('Rebuild the 55 backgrounds with python3 tools/pack_habitats.py')
        else:
            PACK.write_bytes(result.read_bytes())
        print(f'{len(files)} pictures, {result.stat().st_size} bytes')


if __name__ == '__main__':
    main()
