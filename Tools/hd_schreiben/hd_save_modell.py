# Model of the S-760 "Disk Save" to a hard disk, derived 18.12. from HD10 before/after (user's real S-760) + the source floppies L701_1/2.
# Writes the predicted image; compare it with the real one.
import struct, shutil, sys
before, f1, f2, out = sys.argv[1:5]
shutil.copyfile(before, out)
D = open(out, 'r+b')
def w(o, b): D.seek(o); D.write(b)
def r(o, n): D.seek(o); return D.read(n)
F = [open(f1,'rb').read(), open(f2,'rb').read()]
fl = F[0]
nperf, npatch, npart, nsmp = struct.unpack_from('<4H', fl, 0x108)
nvol = 1
blk = lambda n: 0x2b1000 + n * 9216
srec = lambda i: fl[0x18e00 + (i // 10) * 0x200 + (i % 10) * 0x30: 0x18e00 + (i // 10) * 0x200 + (i % 10) * 0x30 + 0x30]
# --- FAT: first free blocks, one chain per sample
fat = list(struct.unpack('<65536H', r(0x80800, 0x20000)))
nxt = 2
smpFirst = []; smpNb = []
for i in range(nsmp):
    s = srec(i); nb = struct.unpack_from('<H', s, 0x2a)[0]; dk, b0 = s[0x29], s[0x28]
    chain = []
    while len(chain) < nb:
        if fat[nxt] == 0: chain.append(nxt)
        nxt += 1
    for a, b in zip(chain, chain[1:] + [0xfff8]): fat[a] = b
    fat[1] = (fat[1] - nb) & 0xffff
    smpFirst.append(chain[0]); smpNb.append(nb)
    d, b = dk, b0                                         # wave data, verbatim, continued on the next floppy of the set
    for k, c in enumerate(chain):
        o = 0x1f800 + b * 9216
        if o + 9216 > len(F[d]): d += 1; b = 0; o = 0x1f800
        w(blk(c), F[d][o:o + 9216]); b += 1
w(0x80800, struct.pack('<65536H', *fat))
w(blk(59), b'\0' * 3072)                                  # first save: 3072 zero bytes at the start of block 59 (first 0xfffd block) - meaning unknown
# --- records
prec = [fl[0x8e00 + i * 0x100: 0x8f00 + i * 0x100] for i in range(npatch)]
part = [fl[0x10e00 + i * 0x80: 0x10e80 + i * 0x80] for i in range(npart)]
perf = fl[0x4e00:0x4f00]
for i in range(nsmp):
    s = bytearray(srec(i)); s[0x28] = 0; s[0x29] = 0; s[0x2c] &= ~0x10 & 0xff; w(0x255800 + i * 0x30, bytes(s))
for i in range(npart): w(0x1d5800 + i * 0x80, part[i])
pk = []
for i in range(npatch):
    km = [0xffff if b == 0xff else b for b in prec[i][0x20:0x20 + 88]]; pk.append(km)
    w(0x155800 + i * 0x200, prec[i] + struct.pack('<88H', *km) + b'\xff' * (0x100 - 176))
pp = [0xffff if b == 0xff else b for b in perf[0x10:0x20]]
w(0x115800, perf + struct.pack('<16H', *pp) + b'\xff' * (0x17f - 0x120) + b'\0' * (0x1e0 - 0x17f) + b'\xff' * 4 + b'\0' * 28)   # second half: template (GUESS: constant)
name = fl[0x180:0x190]
w(0x10d800, name + b'\0' * 16 + struct.pack('<H', 0) + b'\xff' * (0x100 - 0x22))
# --- catalog: 32-byte entries, doubly linked
def psmp(p): return {struct.unpack_from('<H', part[p], 0x10 + 0x10 * k)[0] for k in range(4)} - {0xffff} & set(range(nsmp))
def size(ss): return sum(smpNb[s] for s in ss)
patSm = [set().union(*[psmp(p) for p in set(pk[i]) - {0xffff}]) for i in range(npatch)]
perfSm = set().union(*[patSm[p] for p in set(pp) - {0xffff}])
def cat(base, typ, names, extra):
    n = len(names)
    for i, nm in enumerate(names):
        e = nm + bytes([typ, 0]) + struct.pack('<HHH', 0x8000 | (i + 1) if i + 1 < n else 0xffff, 0x8000 | (i - 1) if i > 0 else 0xffff, i) + b'\0' * 4 + struct.pack('<HH', *extra(i))
        w(base + i * 32, e)
cat(0xa0800, 0x40, [name], lambda i: (0, size(perfSm)))
cat(0xa1800, 0x41, [perf[:16]], lambda i: (0, size(perfSm)))
cat(0xa5800, 0x42, [p[:16] for p in prec], lambda i: (0, size(patSm[i])))
cat(0xad800, 0x43, [p[:16] for p in part], lambda i: (0, size(psmp(i))))
cat(0xcd800, 0x44, [srec(i)[:16] for i in range(nsmp)], lambda i: (smpFirst[i], smpNb[i]))
w(0x114, struct.pack('<5H', nvol, 1, npatch, npart, nsmp))
D.close(); print('written', out)
