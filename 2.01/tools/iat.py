"""Print the import address table of Blast.exe 2.01 as 'VA dll!name' (no pefile needed)."""
import os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from peek import read, cstr, B

def iat():
    # optional header data directory 1 = imports
    pe = struct.unpack_from('<I', B, 0x3c)[0]
    rva = struct.unpack_from('<I', B, pe + 0x18 + 0x68)[0]
    names = {}
    d = 0x400000 + rva
    while True:
        oft, _, _, name, ft = struct.unpack('<5I', read(d, 20))
        if not name:
            break
        dll = cstr(0x400000 + name)
        i = 0
        while True:
            thunk = struct.unpack('<I', read(0x400000 + (oft or ft) + 4 * i, 4))[0]
            if not thunk:
                break
            n = ('#%d' % (thunk & 0xffff)) if thunk & 0x80000000 else cstr(0x400000 + thunk + 2)
            names[0x400000 + ft + 4 * i] = dll.split('.')[0].upper() + '!' + n
            i += 1
        d += 20
    return names

if __name__ == '__main__':
    for a, n in sorted(iat().items()):
        print(hex(a), n)
