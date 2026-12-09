"""List the CRT __xc static-initializer table (0x450004-0x4502d8) of Blast.exe 2.01.

Each entry is a 5-10 byte stub that jumps to (or calls, then jumps to) the real body.
For every stub the bodies it reaches are disassembled to their first ret, and the calls,
imported-API calls and global stores are listed. "*" marks a body without a Ghidra function.
Usage: python -I tools/initializers.py > notes/initializers.txt
"""
import os, re, struct, sys
if os.environ.get('BD_PYLIB'):
    sys.path.insert(0, os.environ['BD_PYLIB'])   # optional: a folder holding capstone
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import capstone
from peek import read

from iat import iat
API = iat()

md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
have = set(int(f.split('.')[0], 16) for f in os.listdir(os.path.join(os.path.dirname(__file__), '..', 'decomp', 'functions')))

def body(a, depth=0):
    out, nxt = [], []
    for ins in md.disasm(read(a, 0x400), a):
        op = ins.op_str
        if ins.mnemonic == 'call':
            m = re.match(r'dword ptr \[(0x[0-9a-f]+)\]', op)
            out.append('call ' + (API.get(int(m.group(1), 16), op) if m else op))
        elif ins.mnemonic == 'jmp':
            if op.startswith('0x') and depth < 2:
                nxt.append(int(op, 16))
            else:
                out.append('jmp ' + op)
            break
        elif ins.mnemonic == 'mov' and re.match(r'(dword|byte|word) ptr \[0x4[0-9a-f]{5}\],', op):
            out.append('st ' + op)
        if ins.mnemonic == 'ret':
            break
    lines = ['  %s%s: %s' % (hex(a), '' if a in have else '*', '; '.join(out))]
    for n in nxt:
        lines += body(n, depth + 1)
    return lines

d = read(0x450004, 0x4502d8 - 0x450004)
ptrs = [p for p in struct.unpack('<%dI' % (len(d) // 4), d) if p]
print('# CRT __xc static initializers (0x450004-0x4502d8): %d entries' % len(ptrs))
print('# each stub, then the bodies it jumps to; "*" = no Ghidra function')
for p in ptrs:
    print(hex(p))
    print('\n'.join(body(p)))
