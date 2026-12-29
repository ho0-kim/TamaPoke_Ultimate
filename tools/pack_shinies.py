"""Apply Ultimate's body-colour variants to the bundled TPK2 sprites."""
import argparse
import hashlib
import struct
from pathlib import Path

from gen_dex import rgb565

MONS = Path(__file__).resolve().parent / 'sdcard/mons'

# Palette indices depend on the exact sprite. The input fingerprint keeps a
# newer artist's sprite from being recoloured using a different palette layout.
# Preserve black outlines, neutral highlights and all motion data.
SWAPS = {
    588: ('18a2689a44ddb3d3', {1:'37d6ba', 2:'188e7a', 3:'115465', 4:'a4ffdd',
                               7:'ffb741', 9:'a54828', 11:'e27932'}),
    820: ('751941f4b6a1cb80', {1:'f4ca81', 2:'c38b51', 3:'825043', 4:'542937',
                               5:'ba6864', 6:'873944', 8:'ffebbc'}),
    837: ('6143e8b0dcdbbde0', {1:'97c2ed', 2:'7297ce', 3:'283959', 4:'435f94',
                               5:'526fac', 6:'1e3050', 7:'384e80', 9:'141c36'}),
    868: ('6cfb07de65d841ec', {1:'b6c7d9', 2:'eef6ff', 3:'8792ac'}),
    878: ('71ac0deae99f3453', {1:'4c8942', 2:'294d36', 3:'ffdc63', 4:'efac35',
                               8:'c48322', 9:'6c401c'}),
    896: ('e0f721ae2457a4fe', {1:'b49af9', 2:'d9bcff', 3:'e8dafa', 6:'8963e2',
                               7:'997dff', 9:'c4abdd', 10:'a48bc5', 11:'6547ad'}),
    916: ('6711150f99c5530b', {2:'ef9eb3', 4:'cd7795', 5:'a64d72', 6:'ffccdb', 7:'733558'}),
    933: ('bfc23abaac0fd458', {2:'ffda9b', 3:'dc9636', 4:'c77a1b', 5:'965117',
                               7:'6b3215', 9:'451e16'}),
    962: ('a3cdaa772a8481b2', {1:'9292ac', 3:'e5e1f8', 5:'c1b3d5', 7:'53566c',
                               8:'353747', 9:'898c9c', 10:'232536', 12:'cdc9e6'}),
    1007: ('6509a3777f95a23a', {1:'a79baf', 3:'ffd66d', 4:'de5856', 5:'783583',
                                7:'1a1725', 8:'ce5486', 9:'353041', 12:'595364'}),
    1025: ('8a78abd1641f6bf4', {1:'ff874c', 2:'ffc58c', 3:'df4944', 4:'631e36', 5:'a13236'}),
}


def variant(dex, source):
    expected, changes = SWAPS[dex]
    if source[:4] != b'TPK2' or hashlib.sha256(source).hexdigest()[:16] != expected:
        raise ValueError(f'Unexpected base for #{dex}. Review the palette before replacing it.')
    count, = struct.unpack_from('<H', source, 5)
    out = bytearray(source)
    for index, color in changes.items():
        if not 0 < index < count:
            raise ValueError(f'Bad palette index {index} for #{dex}')
        struct.pack_into('<H', out, 7 + 2 * index, rgb565('#' + color))
    return bytes(out)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true')
    args = parser.parse_args()
    updates = {}
    for dex in SWAPS:
        source = (MONS / f'p{dex:03}.bin').read_bytes()
        path = MONS / f'ps{dex:03}.bin'
        out = variant(dex, source)
        old = path.read_bytes() if path.exists() else None
        if old != out:
            if args.check or old not in (None, source):
                raise SystemExit(f'Check shiny sprite {path}')
            updates[path] = out
    for path, data in updates.items():
        path.write_bytes(data)
    print(f'{len(SWAPS)} shiny palettes verified, {len(updates)} updated')


if __name__ == '__main__':
    main()
