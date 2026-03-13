#!/usr/bin/env python3

import sys
from typing import Dict, List

SEPERATOR = " :: "

lines: List[str] = sys.stdin.readlines()
fmap: Dict[str, List[str]] = dict()

for line in lines:
    fpath, hash = line.strip().split(SEPERATOR)
    if fmap.get(hash) is None:
        fmap[hash] = []
        fmap[hash].append(fpath)
    else:
        fmap[hash].append(fpath)

for v in fmap.values():
    if len(v) > 1:
        print(v[0])
        for f in v[1:]:
            print(f"\t{f}")
        print()
