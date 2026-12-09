"""Find tables of code pointers (vtables, jump/handler tables) in Blast.exe's data sections.

Usage: python -I vtables.py [min_run]     (default min_run 2)

A table is a run of dwords that are each the start of a function known to the decompile index
(below GAME_END). For each table it prints the address, the entries and which functions refer
to the table's address (constructors store a vtable address with `mov [ecx], offset`).
"""
import json, os, struct, sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from peek import EXE

GAME_END = 0x43BD30


def sections(b):
    pe = struct.unpack_from('<I', b, 0x3c)[0]
    n = struct.unpack_from('<H', b, pe + 6)[0]
    opt = struct.unpack_from('<H', b, pe + 20)[0]
    base = struct.unpack_from('<I', b, pe + 24 + 28)[0]
    out = []
    for i in range(n):
        o = pe + 24 + opt + i * 40
        name = b[o:o + 8].rstrip(b'\0').decode()
        vsz, va, rsz, raw = struct.unpack_from('<IIII', b, o + 8)
        ch = struct.unpack_from('<I', b, o + 36)[0]
        out.append((name, base + va, rsz, raw, ch))
    return base, out


def main():
    minrun = int(sys.argv[1]) if len(sys.argv) > 1 else 2
    b = open(EXE, 'rb').read()
    base, secs = sections(b)
    idx = json.load(open(os.path.join(ROOT, 'decomp', 'decompile-index.json')))
    starts = {int(f['address'], 16) for f in idx['functions'] if f['status'] == 'written'}
    game = {a for a in starts if a < GAME_END}
    # who mentions each address (as a constant) in the code section
    code = [s for s in secs if s[4] & 0x20000000][0]
    tables = []
    for name, va, rsz, raw, ch in secs:
        if ch & 0x20000000:
            continue
        run = []
        for off in range(0, rsz - 3, 4):
            v = struct.unpack_from('<I', b, raw + off)[0]
            if v in game:
                run.append((va + off, v))
                continue
            if len(run) >= minrun:
                tables.append(run)
            run = []
        if len(run) >= minrun:
            tables.append(run)
    cb = b[code[3]:code[3] + code[2]]
    fstarts = sorted(starts)
    import bisect
    for t in tables:
        a = t[0][0]
        pat = struct.pack('<I', a)
        refs = []
        i = cb.find(pat)
        while i >= 0:
            va = code[1] + i
            j = bisect.bisect_right(fstarts, va) - 1
            refs.append('0x%x' % fstarts[j])
            i = cb.find(pat, i + 1)
        print('0x%x [%d] refs %s' % (a, len(t), ' '.join(sorted(set(refs))) or '-'))
        print('   ' + ' '.join('0x%x' % v for _, v in t))


if __name__ == '__main__':
    main()
