"""Compile supplied indexed dex frames into normal and shiny TPK2 motion sets."""
import argparse
import base64
import colorsys
import json
import struct
import zlib
from pathlib import Path

from pack_emblems import MONS, pack as legacy

ROOT = Path(__file__).resolve().parents[1]
FRAMES = {int(k): v for k, v in json.loads((ROOT/'third_party/precious/frames.json').read_text()).items()}
# Body palette indices (hex digits), target hue, saturation and brightness offset.
# Colours are local variants. Keep outlines, faces and other accents unchanged.
COLORS = {
    514: ('1345', 31, .97, .08), 516: ('12456', 173, .81, .02),
    520: ('456789acde', 212, .36, -.05), 522: ('135bd', 222, .60, .14),
    523: ('127ade', 250, .50, .12), 538: ('125', 27, .97, .04),
    558: ('4678c', 88, .85, .02), 564: ('1259', 172, .85, .02),
    565: ('14578ac', 179, .69, .03), 591: ('78abc', 262, .73, .02),
    592: ('134568', 151, .54, -.03), 616: ('1235', 47, .59, .01),
    626: ('12468', 14, .70, .11), 668: ('2678a', 45, .66, .12),
    732: ('12467', 209, .42, .08), 735: ('127', 316, .66, .0),
    756: ('126789', 18, .56, .01), 765: ('3569a', 332, .48, .0),
    838: ('389abc', 216, .51, .14), 839: ('4567ce', 216, .51, .14),
    866: ('124def', 182, .48, .04), 870: ('5678', 24, .83, -.27),
    893: ('59d', 44, .92, .02), 931: ('23c', 320, .57, .36),
    942: ('459a', 272, .59, .09), 943: ('1689cde', 15, .5, .09),
    944: ('129', 224, .37, .14), 947: ('3478ab', 68, .55, .08),
    949: ('acdef', 337, .73, -.01), 950: ('389cd', 229, .67, .01),
    954: ('12456789f', 21, .55, -.24), 956: ('89abcef', 17, .68, -.13),
    973: ('1237', 345, .33, .10), 986: ('138abe', 211, .58, .03),
    993: ('1248def', 215, .12, .45), 999: ('68abc', 182, .18, .22),
    1001: ('3469bc', 12, .59, .0), 1002: ('12456acde', 43, .61, -.17),
    1008: ('3678acdf', 212, .11, .23), 1014: ('1457bd', 32, .71, .22),
    1022: ('1239ade', 199, .39, .05), 1023: ('1249abcd', 352, .64, -.09),
}
FLOAT = {564, 592, 616, 993, 1008}
QUAD = {522, 523, 558, 626, 668, 893, 942, 943, 944, 950, 1002, 1022, 1023}
BIRD = {520, 732, 931, 973}
GLIDE = {591, 756, 765, 947, 986, 999, 1001}
# Height of ankle joint measured from the bottom, left/right split in source pixels.
FEET = {514:(10,27), 516:(9,27), 520:(8,27), 538:(9,36), 565:(11,37),
        735:(8,24), 839:(14,31), 866:(13,31), 956:(10,24), 1014:(13,39)}
TIMES = [(460,180,140,210), (120,105,120,105), (120,105,120,105), (700,460,650,490),
         (190,110,160,110), (75,90,125,230), (120,65,85,170), (230,500,190),
         (110,90,130,100,150), (180,145,200), (400,430,520), (560,480,530)]


# Eye boxes in the supplied frame, in source pixel coordinates. Fill only
# the inside of the face, then trace a lowered lid with the original ink.
# The helmet, shield, shell and other obscured poses keep their outlines.
LIDS = {
    514: [(22,19,4,4,9), (32,20,4,4,9)],
    516: [(18,16,3,6,8), (27,17,3,6,8)],
    520: [(9,14,4,4,7)], 522: [(12,21,3,5,1)], 523: [(10,21,4,4,2)],
    538: [(26,21,3,3,5), (33,20,4,4,5)],
    564: [(24,26,3,4,6)], 565: [(28,12,3,3,1)],
    591: [(25,22,3,2,6), (31,22,3,2,6)],
    592: [(21,18,3,5,6), (31,19,3,5,6)], 616: [(16,21,5,3,8)],
    668: [(17,23,4,3,10)], 732: [(15,13,5,4,8)], 735: [(11,15,3,2,5)],
    756: [(36,31,2,3,13),(41,31,2,3,13)],
    765: [(22,16,2,2,6),(27,16,2,2,6)],
    838: [(9,27,3,4,10),(16,26,4,5,10)],
    839: [(22,35,3,4,6),(29,35,5,4,6)],
    866: [(18,14,3,4,5),(26,13,3,4,5)],
    931: [(15,14,3,5,5)], 943: [(17,16,5,3,8)], 944: [(13,20,2,2,12)],
    950: [(12,4,4,3,10),(35,4,4,3,10)], 956: [(7,7,3,4,2)],
    973: [(11,7,4,4,4)], 999: [(14,28,4,4,11),(20,29,4,4,11)],
    1008: [(24,20,4,5,3)], 1023: [(8,16,4,3,2)],
}


def eyes_closed(d, raw, width):
    result = bytearray(raw)
    for x, y, w, h, fill in LIDS.get(d, []):
        for row in range(h):
            for col in range(w):
                i = (row+y)*width + x+col
                if result[i] != 255:
                    lid = h//2 - int(w >= 4 and col in (0, w-1))
                    result[i] = 0 if row == lid else fill
    return bytes(result)


def alternate(d, palette):
    indices, hue, saturation, shift = COLORS[d]
    out = palette.copy()
    for key in indices:
        i = int(key, 16)
        c = palette[i]
        v = max((c >> 11)/31, (c >> 5 & 63)/63, (c & 31)/31)
        # Compress values towards the middle to preserve highlight/shadow separation.
        v = v + shift * (1-v if shift > 0 else v)
        r, g, b = colorsys.hsv_to_rgb(hue/360, saturation*(1-.25*v), v)
        out[i] = round(r*31)*2048 + round(g*63)*32 + round(b*31)
    return out


def pose(d, action, k):
    # Horizontal motion, rise, compression at the shoulders, lean, gait phase.
    if action == 0:
        return 0, (0,1,3,1)[k] if d in FLOAT else 0, (0,1,2,1)[k], 0, 0
    if action in (1, 2):
        return 0, (0,2,0,2)[k], (1,0,1,0)[k], (0,-1,0,1)[k], (1,0,-1,0)[k]
    if action == 3:
        return 0, 0, (8,7,6,7)[k], -2, 0
    if action == 4:
        return 0, 0, (1,4,6,3)[k], (0,-2,-3,-1)[k], 0
    if action == 5:
        return (4,2,1,0)[k], (2,1,0,0)[k], (2,0,3,0)[k], (3,2,1,0)[k], 0
    if action == 6:
        return (1,-4,-2,0)[k], (0,3,1,0)[k], (4,1,2,0)[k], (2,-3,-2,0)[k], 0
    if action == 7:
        return 0, 0, (2,-2,0)[k], (-1,2,0)[k], 0
    if action == 8:
        return 0, (0,4,8,4,0)[k], (3,0,0,1,3)[k], (0,-1,0,1,0)[k], 0
    if action == 9:
        return 0, 0, (0,4,1)[k], (0,-2,0)[k], 0
    if action == 10:
        return 0, 0, (1,-2,0)[k], 0, 0
    return 0, 0, (5,4,6)[k], 0, 0


def motion(d, raw, w, h, a, k, pad, top):
    dx, lift, bend, lean, step = pose(d, a, k)
    stride, pivot = FEET.get(d, (max(6, h//5), w//2))
    width = w+2*pad
    target = bytearray([255]) * (width*(h+top))
    # Sample each articulated row backwards so a lean cannot open seams.
    for y in range(h+top):
        row = y-top+lift
        sy = round(h-1 - (h-1-row)*(h-1)/(h-1-bend))
        if sy < 0 or sy >= h:
            continue
        x0 = pad+dx+round(lean*(h-1-sy)/h)
        base = y*width+x0
        target[base:base+w] = raw[sy*w:(sy+1)*w]
        if not step:
            continue
        for x in range(w):
            foot = max(0, sy-h+stride)/stride
            side = -1 if x < pivot else 1
            xx, yy = x, sy
            if d in FLOAT:
                yy += round(step*(x-pivot)*.085)
            elif d == 838:
                # The chassis rolls while the coal stays on the cart.
                if sy >= 46:
                    for hub in (9, 36, 44):
                        if (x-hub)**2 + (sy-54)**2 <= 15:
                            xx, yy = hub + step*(sy-54), 54 - step*(x-hub)
            elif d == 870:
                # Each unit follows the lead shield a half-beat later.
                yy += step * ((x//10) % 2) * 2 if x > 41 else 0
            elif d in GLIDE:
                xx += round(step*foot*2)
            else:
                if d in QUAD:
                    side = 1 if x*4//w in (0, 2) else -1
                yy += round(foot*(4 if d in BIRD else 3)) if side == step else 0
                xx += round(foot*step*side*2)
                if d in BIRD and x > w*.65 and sy < h*.73:
                    yy += round(step*(x-w*.65)*.16)
            target[base+x] = raw[yy*w+xx] if 0 <= xx < w and 0 <= yy < h else 255
    if a == 2:
        return b''.join(target[n:n+width][::-1] for n in range(0,len(target),width))
    return target


def compile_pair(d):
    src = FRAMES[d]
    raw = zlib.decompress(base64.b64decode(src['pixels']))
    w, h, palette = src['w'], src['h'], src['palette']
    assert len(raw) == w*h and all(i == 255 or i < len(palette) for i in raw)
    closed = eyes_closed(d, raw, w)
    body = bytearray()
    for action, times in enumerate(TIMES):
        pad = (0,2,2,3,4,8,8,3,2,3,0,0)[action]
        top = (3 if d in FLOAT else 0,5,5,0,0,3,4,3,9,0,3,0)[action]
        body.extend(struct.pack('<4B',action,w+pad*2,h+top,len(times)))
        body.extend(struct.pack(f'<{len(times)}H', *times))
        frames = []
        for k in range(len(times)):
            source = closed if action == 3 or (action == 5 and k < 2) else raw
            frames.append(bytes(motion(d, source, w, h, action, k, pad, top)))
        assert len(set(frames)) > 1 and all(len(f)==(w+pad*2)*(h+top) for f in frames)
        assert action or frames[0].endswith(raw)
        body.extend(b''.join(frames))
    alt = alternate(d, palette)
    assert palette != alt
    return [struct.pack(f'<4sBH{len(p)}H', b'TPK2',len(TIMES),len(p),*p)+body for p in (palette,alt)]


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true')
    parser.add_argument('--replace', action='store_true', help='recompile previously restored sprites')
    args = parser.parse_args()
    assert FRAMES.keys() == COLORS.keys()
    ids = '#pragma once\n#include <stdint.h>\nstatic const int16_t RESTORED_IDS[] = {\n  '+', '.join(map(str, FRAMES))+'\n};\n'
    header = ROOT/'restored_ids.h'
    pending = {}
    if not header.exists() or header.read_text() != ids:
        pending[header] = ids.encode()
    for dex in FRAMES:
        for shiny, data in enumerate(compile_pair(dex)):
            path = MONS/f'p{"s" if shiny else ""}{dex:03}.bin'
            previous = path.read_bytes() if path.exists() else None
            if previous != data:
                if previous not in (None, legacy(dex, shiny)) and not args.replace:
                    raise SystemExit(f'Refusing to overwrite unrelated sprite {path}')
                pending[path] = data
    if args.check and pending:
        raise SystemExit(f'Regenerate {next(iter(pending))}')
    MONS.mkdir(parents=True, exist_ok=True)
    for path, data in pending.items():
        path.write_bytes(data)
    print(len(FRAMES), 'sprite pairs,', len(TIMES), 'actions,', len(pending), 'files updated')
