#!/usr/bin/env python3
"""Pulse widths from a Logic 2 raw export: pulses.py <folder with digital.csv>

Per channel: the level at the end, the number of edges, and min/mean/max of the
HIGH, LOW and period times in microseconds. A missing pulse shows as a period
max near twice the mean.
"""
import csv
import sys

rows = list(csv.reader(open(sys.argv[1] + "/digital.csv")))
names = rows[0][1:]
data = [(float(r[0]), r[1:]) for r in rows[1:]]
print(len(data), "rows,", data[0][0], "to", data[-1][0], "s")


def stats(x):
    return f"{min(x):.2f}/{sum(x) / len(x):.2f}/{max(x):.2f}" if x else "-"


for c, name in enumerate(names):
    edges, last = [], None
    for t, v in data:
        if v[c] != last:
            edges.append((t, v[c]))
            last = v[c]
    edges = edges[1:]  # the first entry is the starting level, not an edge
    pairs = list(zip(edges, edges[1:]))
    high = [(b[0] - a[0]) * 1e6 for a, b in pairs if a[1] == "1"]
    low = [(b[0] - a[0]) * 1e6 for a, b in pairs if a[1] == "0"]
    rises = [t for t, v in edges if v == "1"]
    period = [(b - a) * 1e6 for a, b in zip(rises, rises[1:])]
    print(f"{name}: level {last}, {len(edges)} edges, high {stats(high)}, low {stats(low)}, period {stats(period)}")
