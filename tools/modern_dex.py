"""Convert the bundled #810–1025 rows to Ultimate's dex and battle formats."""
import re
from pathlib import Path

DATA = Path(__file__).resolve().parents[1] / "third_party/precious"
TYPES = dict(zip(
    "normal fire water electric grass ice fighting poison ground flying psychic bug rock ghost dragon dark steel fairy".split(),
    "normal fuego agua electrico planta hielo lucha veneno tierra volador psiquico bicho roca fantasma dragon siniestro acero hada".split()))
# Legacy import defaults. The playable graph comes from evolutions.csv.
CROSS = {57: (979, 44), 122: (866, 42), 203: (981, 40), 206: (982, 37),
         211: (904, 40), 217: (901, 45), 234: (899, 40), 550: (902, 40), 625: (983, 42)}
ITEM_LEVELS = {854: 30, 868: 25, 891: 25, 935: 30, 938: 30, 951: 30, 1012: 30}


def element(token):
    return {"T_ELEC": "electric", "T_FIGHT": "fighting", "T_NONE": None}.get(token, token[2:].lower())


def extend(dex, rare, legendary, path=DATA / "dex_810_1025.inc"):
    stats, types = {}, {}
    for number, (target, level) in CROSS.items():
        row = dex[number - 1]
        assert row[0] == number and not row[4]
        dex[number - 1] = (*row[:4], target, level)
    for line in path.read_text(encoding="utf-8").splitlines():
        match = re.match(r'\s*\{ "([^"]+)", (.+) \},\s*// (\d+)\b', line)
        if not match or not 810 <= int(match[3]) <= 1025:
            continue
        number, name = int(match[3]), match[1]
        f = match[2].split(", ")
        if number != len(dex) + 1 or len(f) != 16:
            raise ValueError(line)
        hp, atk, defense, spa, spd, speed = map(int, f[4:10])
        stats[number] = (hp, atk, defense, speed, spa, spd)
        first, second = types[number] = tuple(map(element, f[13:15]))
        target, level = int(f[0]), ITEM_LEVELS.get(number, int(f[1]))
        if bool(target) != bool(level) or level > 100 or target > 1025:
            raise ValueError(line)
        dex.append((number, name.lower().replace(" ", "-"), name, TYPES[first], target, level))
        if f[2] == "R_RARO":
            rare.add(number)
        elif f[2] == "R_LEGENDARIO":
            legendary.add(number)
    if len(stats) != 216:
        raise ValueError("Expected #810 through #1025")
    return stats, types
