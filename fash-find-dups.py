#!/usr/bin/env python3

import sys
from typing import Dict, List

SEPERATOR = " :: "

lines: List[str] = sys.stdin.readlines()
fmap: Dict[str, str] = dict()

for line in lines:
    fpath, hash = line.strip().split(SEPERATOR)
    if fmap.get(hash) is None:
        fmap[hash] = fpath
    else:
        print(fpath)
