# Append check (2nd save, 18.12. 15:0x): patch "P11:DRUMLOOPS /" (S-550 Convert Load) saved alone with ID BTS onto HD10 that already holds MLT:Rock MLT Set.
# The new records' own contents are taken from the real image; everything the OS has to manage is computed and compared.
import struct, shutil, sys
before, real, out = sys.argv[1:4]
shutil.copyfile(before, out)
D = open(out, 'r+b'); R = open(real, 'rb')
def w(o, b): D.seek(o); D.write(b)
def r(o, n, f=None): f = f or D; f.seek(o); return f.read(n)
nvol, nperf, npat, npart, nsmp = struct.unpack('<5H', r(0x114, 10))
newPat, newPart, newSmp = 1, 4, 4
ID = b'BTS'
blk = lambda n: 0x2b1000 + n * 9216
fat = list(struct.unpack('<65536H', r(0x80800, 0x20000)))
# samples: blocks as in their records (+0x2a), chains from the first free block
first = []; nbs = []; nxt = 2
for i in range(newSmp):
    s = bytearray(r(0x255800 + (nsmp + i) * 0x30, 0x30, R)); nb = struct.unpack_from('<H', s, 0x2a)[0]
    ch = []
    while len(ch) < nb:
        if fat[nxt] == 0: ch.append(nxt)
        nxt += 1
    for a, b in zip(ch, ch[1:] + [0xfff8]): fat[a] = b
    fat[1] = (fat[1] - nb) & 0xffff; first.append(ch[0]); nbs.append(nb)
    for c in ch: w(blk(c), r(blk(c), 9216, R))            # wave data (content from the real image)
    w(0x255800 + (nsmp + i) * 0x30, bytes(s))
w(0x80800, struct.pack('<65536H', *fat))
for i in range(newPart):
    p = bytearray(r(0x1d5800 + (npart + i) * 0x80, 0x80, R)); w(0x1d5800 + (npart + i) * 0x80, bytes(p))
    w(0x335c00 + (npart + i) * 0x80, b'\0' * 0x80)       # partial extension table (block 59 ff., 0x80 per partial): zeros
p = r(0x155800 + npat * 0x200, 0x200, R); w(0x155800 + npat * 0x200, p)
def link(base, oldN, names, typ, extra):
    if oldN: e = bytearray(r(base + (oldN - 1) * 32, 32)); struct.pack_into('<H', e, 0x12, 0x8000 | oldN); w(base + (oldN - 1) * 32, bytes(e))
    n = oldN + len(names)
    for k, nm in enumerate(names):
        i = oldN + k
        e = nm + bytes([typ, 0]) + struct.pack('<HHH', 0x8000 | (i + 1) if i + 1 < n else 0xffff, 0x8000 | (i - 1) if i > 0 else 0xffff, i) + b'\0' * 4 + struct.pack('<HH', *extra(k))
        w(base + i * 32, e)
idn = lambda nm: ID + nm[3:]
link(0xcd800, nsmp, [idn(r(0x255800 + (nsmp + k) * 0x30, 16, R)) for k in range(newSmp)], 0x44, lambda k: (first[k], nbs[k]))
link(0xad800, npart, [idn(r(0x1d5800 + (npart + k) * 0x80, 16, R)) for k in range(newPart)], 0x43, lambda k: (0, nbs[k]))
link(0xa5800, npat, [idn(p[:16])], 0x42, lambda k: (0, sum(nbs)))
w(0x116, struct.pack('<4H', nperf, npat + newPat, npart + newPart, nsmp + newSmp))
D.close(); print('written')
