#!/usr/bin/env python3
"""Small Intel MCS-96 (8096/80196) disassembler.  Usage: mcs96_dis.py file start end [base] > listing
The S-760 firmware / OS use this CPU (identified from the push/pop, LJMP/LCALL patterns).  Registers are shown as R<hex> (register file / SFR)."""
import sys
d = open(sys.argv[1], 'rb').read()
start = int(sys.argv[2], 0); end = int(sys.argv[3], 0); base = int(sys.argv[4], 0) if len(sys.argv) > 4 else 0

def s8(b): return b - 256 if b > 127 else b
def s16(w): return w - 65536 if w > 32767 else w
def R(n): return 'R%02X' % n

def operand(p, mode, wide):
    """returns (text, length)  mode 0 direct 1 immediate 2 indirect 3 indexed"""
    if mode == 0: return R(d[p]), 1
    if mode == 1:
        if wide: return '#%04X' % (d[p] | d[p+1] << 8), 2
        return '#%02X' % d[p], 1
    if mode == 2:
        v = d[p]; return ('[%s]+' % R(v & 0xfe) if v & 1 else '[%s]' % R(v)), 1
    v = d[p]
    if v & 1: return '%04X[%s]' % (d[p+1] | d[p+2] << 8, R(v & 0xfe)), 3     # long indexed
    return '%02X[%s]' % (d[p+1], R(v & 0xfe)), 2                               # short indexed

# (mnemonic, wide?, operands count) by opcode >> 2 for the ALU block 0x40-0xBF and loads/stores
ALU3 = {0x40: ('AND', 1), 0x44: ('ADD', 1), 0x48: ('SUB', 1), 0x4C: ('MUL', 1), 0x50: ('ANDB', 0), 0x54: ('ADDB', 0), 0x58: ('SUBB', 0), 0x5C: ('MULB', 0)}
ALU2 = {0x60: ('AND', 1), 0x64: ('ADD', 1), 0x68: ('SUB', 1), 0x6C: ('MUL', 1), 0x70: ('ANDB', 0), 0x74: ('ADDB', 0), 0x78: ('SUBB', 0), 0x7C: ('MULB', 0),
        0x80: ('OR', 1), 0x84: ('XOR', 1), 0x88: ('CMP', 1), 0x8C: ('DIVU', 1), 0x90: ('ORB', 0), 0x94: ('XORB', 0), 0x98: ('CMPB', 0), 0x9C: ('DIVUB', 0),
        0xA0: ('LD', 1), 0xA4: ('ADDC', 1), 0xA8: ('SUBC', 1), 0xAC: ('LDBZE', 0), 0xB0: ('LDB', 0), 0xB4: ('ADDCB', 0), 0xB8: ('SUBCB', 0), 0xBC: ('LDBSE', 0)}
UN = {0x01: 'CLR', 0x02: 'NOT', 0x03: 'NEG', 0x05: 'DEC', 0x06: 'EXT', 0x07: 'INC', 0x11: 'CLRB', 0x12: 'NOTB', 0x13: 'NEGB', 0x15: 'DECB', 0x16: 'EXTB', 0x17: 'INCB'}
SH = {0x08: 'SHR', 0x09: 'SHL', 0x0A: 'SHRA', 0x0C: 'SHRL', 0x0D: 'SHLL', 0x0E: 'SHRAL', 0x18: 'SHRB', 0x19: 'SHLB', 0x1A: 'SHRAB'}
CJ = ['JNST', 'JNH', 'JLE', 'JNC', 'JNVT', 'JNV', 'JGE', 'JNE', 'JST', 'JH', 'JGT', 'JC', 'JVT', 'JV', 'JLT', 'JE']
SIMPLE = {0xF0: 'RET', 0xF2: 'PUSHF', 0xF3: 'POPF', 0xF4: 'PUSHA', 0xF5: 'POPA', 0xF6: 'IDLPD', 0xF7: 'TRAP', 0xF8: 'CLRC', 0xF9: 'SETC', 0xFA: 'DI', 0xFB: 'EI', 0xFC: 'CLRVT', 0xFD: 'NOP', 0xFF: 'RST', 0x00: 'SKIP'}

def dis(p):
    o = d[p]
    if o in SIMPLE: return SIMPLE[o], (2 if o == 0x00 else 1)
    if o in UN: return '%s %s' % (UN[o], R(d[p+1])), 2
    if o in SH: return '%s %s,#%d' % (SH[o], R(d[p+1]), d[p+2]) if False else ('%s %s,%s' % (SH[o], R(d[p+1]), R(d[p+2]) if False else '#%02X' % d[p+2])), 3
    if o == 0x0F: return 'NORML %s,%s' % (R(d[p+1]), R(d[p+2])), 3
    if o in (0x04, 0x14): return 'XCH%s %s,%s' % ('B' if o == 0x14 else '', R(d[p+1]), R(d[p+2])), 3
    if o in (0x0B, 0x1B):
        t, n = operand(p+1, 3, 0); return 'XCH%s %s,%s' % ('B' if o == 0x1B else '', t, R(d[p+1+n])), 1 + n + 1
    if 0x20 <= o <= 0x27: v = ((o & 7) << 8 | d[p+1]); v = v - 2048 if v > 1023 else v; return 'SJMP %04X' % (base + p + 2 + v), 2
    if 0x28 <= o <= 0x2F: v = ((o & 7) << 8 | d[p+1]); v = v - 2048 if v > 1023 else v; return 'SCALL %04X' % (base + p + 2 + v), 2
    if 0x30 <= o <= 0x3F: return '%s %s.%d,%04X' % ('JBC' if o < 0x38 else 'JBS', R(d[p+1]), o & 7, base + p + 3 + s8(d[p+2])), 3
    if 0xD0 <= o <= 0xDF: return '%s %04X' % (CJ[o - 0xD0], base + p + 2 + s8(d[p+1])), 2
    if o == 0xE0: return 'DJNZ %s,%04X' % (R(d[p+1]), base + p + 3 + s8(d[p+2])), 3
    if o == 0xE1: return 'DJNZW %s,%04X' % (R(d[p+1]), base + p + 3 + s8(d[p+2])), 3
    if o == 0xE3: return 'BR [%s]' % R(d[p+1]), 2
    if o == 0xE7: return 'LJMP %04X' % ((base + p + 3 + s16(d[p+1] | d[p+2] << 8)) & 0xffff), 3
    if o == 0xEF: return 'LCALL %04X' % ((base + p + 3 + s16(d[p+1] | d[p+2] << 8)) & 0xffff), 3
    k = o & 0xfc; m = o & 3
    if k in ALU3:
        n, w = ALU3[k]; a, la = operand(p+1, m, w); l = 1 + la
        return '%s %s,%s,%s' % (n, R(d[p+l+1]), R(d[p+l]) if False else R(d[p+l]), a) if False else '%s %s,%s,%s' % (n, R(d[p+1+la+1]), R(d[p+1+la]), a), 1 + la + 2
    if k in ALU2:
        n, w = ALU2[k]; a, la = operand(p+1, m, w)
        return '%s %s,%s' % (n, R(d[p+1+la]), a), 1 + la + 1
    if k == 0xC0 and m != 1:
        a, la = operand(p+1, m if m != 1 else 0, 1); return 'ST %s,%s' % (R(d[p+1+la]) if False else R(d[p+1+la]), a), 1 + la + 1
    if k == 0xC4 and m != 1:
        a, la = operand(p+1, m, 0); return 'STB %s,%s' % (R(d[p+1+la]), a), 1 + la + 1
    if o == 0xC1: return 'BMOV %s,%s' % (R(d[p+1]), R(d[p+2])), 3
    if o == 0xC5: return 'CMPL %s,%s' % (R(d[p+1]), R(d[p+2])), 3
    if k == 0xC8: a, la = operand(p+1, m, 1); return 'PUSH %s' % a, 1 + la
    if k == 0xCC and m != 1: a, la = operand(p+1, m, 1); return 'POP %s' % a, 1 + la
    return '.DB %02X' % o, 1

p = start
while p < end:
    try: t, n = dis(p)
    except IndexError: break
    print('%04X  %-18s %s' % (base + p, d[p:p+n].hex(' '), t)); p += n
