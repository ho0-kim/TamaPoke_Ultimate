"""Keep Ultimate's move IDs, supplementing moves absent from its smaller roster."""
import csv
from modern_dex import DATA
from dex_data import MODERN_TYPES

# Type-specific alternatives when a species' signature move isn't implemented.
# These are game balance choices, not a claim of main-series move legality.
POOLS = {
    'normal': 'quick-attack body-slam double-edge', 'fire': 'ember fire-punch flamethrower',
    'water': 'water-gun waterfall surf', 'electric': 'thunder-shock spark thunderbolt',
    'grass': 'vine-whip razor-leaf solar-beam', 'ice': 'aurora-beam ice-punch ice-beam',
    'fighting': 'rock-smash karate-chop high-jump-kick', 'poison': 'acid sludge sludge-bomb',
    'ground': 'bone-club dig earthquake', 'flying': 'peck wing-attack drill-peck',
    'psychic': 'confusion psybeam psychic', 'bug': 'bug-bite pin-missile bug-buzz',
    'rock': 'rock-throw ancient-power rock-slide', 'ghost': 'lick night-shade shadow-ball',
    'dragon': 'dragon-rage dragon-claw outrage', 'dark': 'bite crunch dark-pulse',
    'steel': 'iron-head flash-cannon', 'fairy': 'dazzling-gleam play-rough moonblast',
}


def modern_moves(moves):
    power = {slug: strength for _, slug, _, _, strength, *_ in moves if slug}
    tables = {d: {} for d in MODERN_TYPES}
    with (DATA / 'learnsets.csv').open(encoding='utf-8', newline='') as src:
        for row in csv.DictReader(src):
            d, slug, level = int(row['dex']), row['move'], int(row['level'])
            if slug not in power or slug in tables[d] or not 0 <= level <= 100:
                raise ValueError(row)
            tables[d][slug] = max(1, level)
    for d, slots in tables.items():
        first, second = MODERN_TYPES[d]
        if not any(level == 1 and power[slug] for slug, level in slots.items()):
            slots['tackle'] = 1
        for t in (first, second):
            if t:
                for slug, level in zip(POOLS[t].split(), (9, 24, 42)):
                    slots.setdefault(slug, level)
        for slug, level in [('leer', 4), ('swift', 18), ('body-slam', 32)]:
            if len(slots) < 6:
                slots.setdefault(slug, level)
        tables[d] = sorted(slots.items(), key=lambda row: row[1])
    return tables
