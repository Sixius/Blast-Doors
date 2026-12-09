"""Read data from Blast.exe 1.1b by virtual address.

Usage:
  python -I peek.py s ADDR...          C string at each address
  python -I peek.py d ADDR [N]         N dwords (default 8)
  python -I peek.py b ADDR [N]         N bytes hex (default 64)
Addresses are hex (0x prefix optional). Bytes past raw data (.bss) read as 0.
"""
import os, struct, sys

EXE = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'Blast Doors 1.1b', 'Blast.exe')

def load():
    b = open(EXE, 'rb').read()
    pe = struct.unpack_from('<I', b, 0x3C)[0]
    nsec = struct.unpack_from('<H', b, pe + 6)[0]
    opt = struct.unpack_from('<H', b, pe + 20)[0]
    base = struct.unpack_from('<I', b, pe + 24 + 28)[0]
    secs = []
    for i in range(nsec):
        o = pe + 24 + opt + i * 40
        name = b[o:o + 8].rstrip(b'\0').decode()
        vsz, va, rsz, rptr = struct.unpack_from('<IIII', b, o + 8)
        secs.append((name, base + va, vsz, rsz, rptr))
    return b, secs

B, SECS = load()

def read(va, n):
    out = bytearray()
    for i in range(n):
        a = va + i
        for name, sva, vsz, rsz, rptr in SECS:
            if sva <= a < sva + max(vsz, rsz):
                out.append(B[rptr + a - sva] if a - sva < rsz else 0)
                break
        else:
            raise SystemExit(f'0x{a:x} not mapped')
    return bytes(out)

def cstr(va):
    s = bytearray()
    while True:
        c = read(va + len(s), 1)[0]
        if c == 0 or len(s) > 400:
            return s.decode('latin-1')
        s.append(c)

def main():
    mode, args = sys.argv[1], [int(x, 16) for x in sys.argv[2:]]
    if mode == 's':
        for a in args:
            print(f'0x{a:x}: {cstr(a)!r}')
    elif mode == 'd':
        a, n = args[0], (args[1] if len(args) > 1 else 8)
        v = struct.unpack(f'<{n}I', read(a, 4 * n))
        for i in range(0, n, 4):
            print(f'0x{a + 4 * i:x}: ' + ' '.join(f'{x:08x}' for x in v[i:i + 4]))
    elif mode == 'b':
        a, n = args[0], (args[1] if len(args) > 1 else 64)
        d = read(a, n)
        for i in range(0, n, 16):
            print(f'0x{a + i:x}: ' + d[i:i + 16].hex(' '))

if __name__ == '__main__':
    main()
