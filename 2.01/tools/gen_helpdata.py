"""Generates src/helpdata.h: the help dialog's page table (original .data 0x428050-0x42ab83,
35 pages of 0x13c bytes) as C, read from the original Blast.exe.

Usage: python tools/gen_helpdata.py > src/helpdata.h
"""
import os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import peek

BASE, SIZE, COUNT = 0x428050, 0x13c, 35


def cstr(p):
    if p == 0:
        return 'NULL'
    s = peek.read(p, 64).split(b'\0')[0].decode('latin-1')
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'


out = []
out.append('// helpdata.h - the help dialog\'s pages (original .data 0x428050-0x42ab83).')
out.append('// Generated from the original Blast.exe by tools/gen_helpdata.py; included by blast.cpp only.')
out.append('')
out.append('static HelpPage s_HelpPages[%d] = {                     // 0x428050' % COUNT)
for n in range(COUNT):
    d = peek.read(BASE + n * SIZE, SIZE)
    pic, = struct.unpack_from('<I', d, 0)
    text, cnt = struct.unpack_from('<hh', d, 4)
    tx, ty = struct.unpack_from('<ii', d, 8)
    rects = [struct.unpack_from('<4i', d, 0x10 + 16 * i) for i in range(10)]
    labels = [struct.unpack_from('<I', d, 0xb0 + 4 * i)[0] for i in range(10)]
    lines = [struct.unpack_from('<2i', d, 0xd8 + 8 * i) for i in range(10)]
    targets = struct.unpack_from('<10h', d, 0x128)
    used = max([i + 1 for i in range(10) if rects[i] != (0, 0, 0, 0) or labels[i] or
                lines[i] != (0, 0) or targets[i]] + [0])
    out.append('    { %s, %d, %d, %d, %d,     // page %d' % (cstr(pic), text, cnt, tx, ty, n))
    out.append('      { ' + ', '.join('{ %d, %d, %d, %d }' % r for r in rects[:used]) + ' },')
    out.append('      { ' + ', '.join(cstr(p) for p in labels[:used]) + ' },')
    out.append('      { ' + ', '.join('{ %d, %d }' % l for l in lines[:used]) + ' },')
    out.append('      { ' + ', '.join(str(t) for t in targets[:used]) + ' } },')
out.append('};')
print('\n'.join(out).replace('{  }', '{ 0 }'))
