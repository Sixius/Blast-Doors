"""addrmap.py OLDEXE NEWEXE MATCH.tsv OLDFUNCS.txt NEWFUNCS.txt OUT.tsv

Builds an address map between two Blast.exe versions from the function pairing that
funcmatch.py wrote. For every paired function the two disassemblies are aligned (difflib on
the instructions with addresses blanked), and from every aligned instruction pair we vote:
  - the instruction's own address (code addresses, labels inside functions),
  - each address-sized constant in the operands (globals, strings, call/jump targets).
Each old address maps to the new address with the most votes. Written as
old<TAB>new<TAB>votes<TAB>share (share = votes for the winner / all votes for old).
"""
import difflib
import re
import struct
import os, sys
if os.environ.get('BD_PYLIB'):
    sys.path.insert(0, os.environ['BD_PYLIB'])   # optional: a folder holding capstone
import capstone

HEX = re.compile(r'0x([0-9a-f]{6,8})\b')


class PE:
    def __init__(self, path):
        b = open(path, 'rb').read()
        self.b = b
        pe = struct.unpack_from('<I', b, 0x3c)[0]
        nsec = struct.unpack_from('<H', b, pe + 6)[0]
        opt = struct.unpack_from('<H', b, pe + 20)[0]
        self.base = struct.unpack_from('<I', b, pe + 24 + 28)[0]
        self.secs = []
        s = pe + 24 + opt
        for i in range(nsec):
            vsize, va, rsize, raw = struct.unpack_from('<IIII', b, s + 8)
            self.secs.append((self.base + va, max(vsize, rsize), raw, rsize))
            s += 40
        self.lo = min(x[0] for x in self.secs)
        self.hi = max(x[0] + x[1] for x in self.secs)

    def read(self, va, n):
        for v, size, raw, rsize in self.secs:
            if v <= va < v + size:
                off = va - v
                return self.b[raw + off: raw + min(rsize, off + n)]
        return b''


def funcs(path):
    d = {}
    for l in open(path):
        p = l.split()
        if len(p) >= 2:
            d[int(p[0], 16)] = int(p[1])
    return d


def dis(pe, md, a, size):
    out = []
    for ins in md.disasm(pe.read(a, size), a):
        if ins.address >= a + size:
            break
        out.append(ins)
    return out


def main():
    oe, ne, mt, of, nf, outp = sys.argv[1:7]
    A, B = PE(oe), PE(ne)
    FA, FB = funcs(of), funcs(nf)
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    votes = {}

    def vote(o, n, w=1):
        d = votes.setdefault(o, {})
        d[n] = d.get(n, 0) + w

    for l in open(mt):
        p = l.rstrip('\n').split('\t')
        if p[0] in ('old', '-') or p[1] == '-':
            continue
        a, b = int(p[0], 16), int(p[1], 16)
        if a not in FA or b not in FB:
            continue
        ia, ib = dis(A, md, a, FA[a]), dis(B, md, b, FB[b])
        ka = [ins.mnemonic + ' ' + HEX.sub('X', ins.op_str) for ins in ia]
        kb = [ins.mnemonic + ' ' + HEX.sub('X', ins.op_str) for ins in ib]
        sm = difflib.SequenceMatcher(None, ka, kb, autojunk=False)
        for tag, i1, i2, j1, j2 in sm.get_opcodes():
            if tag != 'equal':
                continue
            for k in range(i2 - i1):
                x, y = ia[i1 + k], ib[j1 + k]
                vote(x.address, y.address, 2)
                hx = [int(h, 16) for h in HEX.findall(x.op_str)]
                hy = [int(h, 16) for h in HEX.findall(y.op_str)]
                if len(hx) == len(hy):
                    for u, v in zip(hx, hy):
                        if A.lo <= u < A.hi and B.lo <= v < B.hi:
                            vote(u, v)
    with open(outp, 'w') as w:
        for o in sorted(votes):
            d = votes[o]
            n, c = max(d.items(), key=lambda kv: kv[1])
            w.write('0x%x\t0x%x\t%d\t%.2f\n' % (o, n, c, c / sum(d.values())))
    print(len(votes), 'addresses mapped')


main()
