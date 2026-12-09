"""Find every function start in the game code of Blast.exe 2.04 (0x401000-0x43bd30).

Ghidra misses functions that are only reached through vtables, static initializers or
tables. This combines:
  G  Ghidra functions (decomp/functions/*.c)
  C  targets of direct calls/jumps from anywhere in .text
  P  code that starts on a 16-byte boundary after a ret and nop/int3 padding
  V  pointers into game code found in .rdata/.data (vtables, initializer table, callbacks)
Usage: python -I tools/allfuncs.py > notes/all-functions.txt
"""
import os, re, struct, sys
if os.environ.get('BD_PYLIB'):
    sys.path.insert(0, os.environ['BD_PYLIB'])   # optional: a folder holding capstone
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import capstone
from peek import read, SECS

LO, HI = 0x401000, 0x43bd30
here = os.path.dirname(os.path.abspath(__file__))
G = set(int(f.split('.')[0], 16) for f in os.listdir(os.path.join(here, '..', 'decomp', 'functions')))
G = {a for a in G if LO <= a < HI}

code = read(LO, HI - LO)
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
C = set()
# linear sweep from each known start; good enough to collect direct call targets
starts = sorted(G)
P = set()
ends = []
for ins in md.disasm(read(0x401000, 0x4a200), 0x401000):
    if ins.mnemonic in ('call', 'jmp') and ins.op_str.startswith('0x'):
        t = int(ins.op_str, 16)
        if LO <= t < HI and ins.mnemonic == 'call':
            C.add(t)
# padding scan: a ret (c3 / c2 xx xx) followed by 0x90/0xcc up to a 16-byte boundary
i = 0
b = code
while i < len(b):
    a = LO + i
    if a % 16 == 0 and i > 0:
        # previous bytes: padding back to a ret?
        j = i - 1
        while j > 0 and b[j] in (0x90, 0xcc):
            j -= 1
        ok = b[j] == 0xc3 or (j >= 2 and b[j - 2] == 0xc2) or (j >= 4 and b[j - 4] == 0xe9)
        if ok and j < i - 1 and b[i] not in (0x90, 0xcc, 0x00):
            P.add(a)
    i += 1
V = set()
for name, sva, vsz, rsz, rptr in SECS:
    if name in ('.rdata', '.data'):
        d = read(sva, min(vsz, rsz))
        for k in range(0, len(d) - 3, 4):
            v = struct.unpack_from('<I', d, k)[0]
            if LO <= v < HI and v % 16 == 0:
                V.add(v)
allf = sorted((G | C | P | V))
print('# all function starts in 0x401000-0x43bd30: %d (Ghidra had %d)' % (len(allf), len(G)))
print('# flags: G Ghidra, C direct call target, P after ret+padding, V pointer in .rdata/.data')
for a in allf:
    f = ''.join(x for x, s in (('G', G), ('C', C), ('P', P), ('V', V)) if a in s)
    print('0x%06x %s' % (a, f))
