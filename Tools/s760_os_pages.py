#!/usr/bin/env python3
"""Lists the text items of every screen page found in an S-760 System Disk image (v2.24).
Usage: python3 s760_os_pages.py S760_Operating_System_v224.IMG [page title filter]
Page record (plain bytes inside the OS):  Title\\0  <header 8..12 bytes ... f0 c0 00 ff xx>  items...  function key labels
  text item = col, row, attr, text, \\0         (row 0 = screen row 3 "title row" + 1 -> screen row = row + 3; col = screen column)
  attr: b0 yellow, e0 cyan, f0 white (measured on pages seen so far)
  function keys: 5 labels of 8 chars, each followed by 0xff
"""
import re, sys
d = open(sys.argv[1], 'rb').read()
flt = sys.argv[2].lower() if len(sys.argv) > 2 else ''
pg = re.compile(rb'([ -~]{3,26})\x00[\x00-\x7f]{2,8}\xf0\xc0\x00\xff')
hits = [(m.start(), m.group(1).decode(), m.end()) for m in pg.finditer(d)]
item = re.compile(rb'([\x00-\x27])([\x00-\x16])([\xb0-\xf1])([ -~]{1,40})\x00')
for k, (off, title, end) in enumerate(hits):
    if flt and flt not in title.lower(): continue
    nxt = hits[k + 1][0] if k + 1 < len(hits) else end + 600
    blk = d[end:min(nxt, end + 900)]
    print('== %s  @0x%x' % (title, off))
    for m in item.finditer(blk):
        print('   col %2d row %2d attr %02x  %r' % (m.group(1)[0], m.group(2)[0], m.group(3)[0], m.group(4).decode()))
    fk = re.search(rb'((?:[ -~]{7,8}\xff){5})', blk)
    if fk: print('   keys:', [x.decode() for x in fk.group(1).split(b'\xff')[:5]])
