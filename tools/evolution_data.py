"""Shared input for dex topology, learnsets and evolution conditions."""
import csv
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def read(name):
    with (ROOT / 'tools' / name).open(encoding='utf8') as f:
        return list(csv.DictReader(f))


RULES = defaultdict(list)
for rule in read('evolutions.csv'):
    RULES[int(rule['base'])].append(rule)
ITEMS = sorted(read('evolution_items.csv'), key=lambda row: int(row['id']))
if [int(row['id']) for row in ITEMS] != list(range(1, len(ITEMS) + 1)):
    raise ValueError("Evolution item IDs are persistent bag slots. Append new IDs without gaps.")
