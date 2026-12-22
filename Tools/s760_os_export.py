#!/usr/bin/env python3
"""Exports all page records of an S-760 System Disk image as JSON (see Docs/S760_OS_Struktur.md for the record format)."""
import re, sys, json
d = open(sys.argv[1], 'rb').read()
pg = re.compile(rb'([ -~]{3,26})\x00[\x00-\x80]{2,8}\xf0\xc0\x00[\xff\x03]')
recs = []
for m in pg.finditer(d):
    title = m.group(1).decode()
    p = m.end() + 1 + 6          # skip 'ff XX' (XX already counted) + 6 header bytes
    items = []; boxes = []; bad = False
    while p < len(d) and d[p] != 0xff:
        if d[p] == 0xfe:
            col, row, w, h, at = d[p+1], d[p+2], d[p+3], d[p+4], d[p+5]
            boxes.append([col, row, w, h, at]); p += 6; continue
        col, row, at = d[p], d[p+1], d[p+2]
        q = d.find(b'\x00', p + 3)
        txt = d[p+3:q]
        if q < 0 or q - p > 60 or col > 40 or row > 25 or any(c < 0x20 for c in txt):
            bad = True; break
        items.append([col, row, at, txt.decode('latin-1')]); p = q + 1
    keys = []
    if not bad and d[p] == 0xff:
        q = p + 1; cur = bytearray()
        while q < len(d) and len(keys) < 6:
            c = d[q]
            if c < 0x20 or c == 0xff:
                if cur: keys.append(cur.decode('latin-1')); cur = bytearray()
                if c == 0xff and not cur and keys and d[q+1] in (0x4f, 0x00) : break
            else: cur.append(c)
            q += 1
            if len(keys) >= 6: break
    recs.append({'title': title, 'off': m.start(), 'bad': bad, 'items': items, 'boxes': boxes, 'keys': keys})
json.dump(recs, open(sys.argv[2], 'w'), indent=0)
print(len(recs), 'records,', sum(1 for r in recs if r['bad']), 'bad')
