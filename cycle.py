"""Median of per-trial sums for Table 4. Usage: python3 cycle.py [raw.csv]"""
import csv
import statistics
import sys
from collections import defaultdict
from decimal import Decimal
from pathlib import Path

source = Path(sys.argv[1]) if len(sys.argv)>1 else Path('results/colab14/raw.csv')
samples = defaultdict(dict)
with source.open(newline='', encoding='utf-8') as stream:
    for row in csv.DictReader(stream):
        group = samples[row['Level'],row['Variant']]
        trial = int(row['Trial'])
        if trial in group:
            raise ValueError('Duplicate trial')
        group[trial] = sum(Decimal(row[k]) for k in ('KeyGen','Encaps','Decaps'))
if len(samples)!=9 or any(set(g)!=set(range(1,101)) for g in samples.values()):
    raise ValueError('Expected nine groups of 100 trials')
print('Level,Variant,MedianCycle_us')
for (level,variant), group in sorted(samples.items()):
    print(level,variant,statistics.median(group.values()),sep=',')
