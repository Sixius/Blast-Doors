# gen_gamedata.py - print the store tables of Blast.exe 1.1b as C (src/gamedata.cpp body).
# Usage: python tools/gen_gamedata.py [check]
import struct
import sys
sys.path.insert(0, 'tools')
from peek import read

BS = chr(92)


def u32(a):
    return struct.unpack('<I', read(a, 4))[0]


def cstr_at(a):
    return read(a, 400).split(b'\0')[0]


def cesc(b):
    out = ''
    for c in b:
        if c == 34:
            out += BS + '"'
        elif c == 92:
            out += BS + BS
        elif 32 <= c < 127:
            out += chr(c)
        else:
            out += BS + 'x%02x' % c
    return '"' + out + '"'


def name_ok(b, n):
    nm = b.split(b'\0')[0]
    return nm, not any(b[len(nm):n])


def main():
    check = len(sys.argv) > 1
    lines = []
    ints = struct.unpack('<4i', read(0x42ae90, 16))
    lines.append('int g_nTankStatBase[4] = { %s };                // 0x42ae90' % ', '.join(map(str, ints)))
    ints = struct.unpack('<4i', read(0x42aea0, 16))
    lines.append('int g_nTankStat[4] = { %s };                    // 0x42aea0  g_nTankStatBase * (g_bNewGame + 49) / 50, copied into each Player at +0xb2' % ', '.join(map(str, ints)))
    lines.append('')
    lines.append('Weapon g_Weapons[20] = {                                // 0x42aeb0')
    for i in range(20):
        e = read(0x42aeb0 + i * 0x21, 0x21)
        nm, ok = name_ok(e, 0x15)
        assert ok, ('weapon padding', i)
        b = e[0x15:0x1d]
        v = struct.unpack('<i', e[0x1d:0x21])[0]
        lines.append('    { %-18s %3d, { %s }, %3d, %d, %d },' % (
            cesc(nm) + ',', b[0], ', '.join('%3d' % x for x in b[1:6]), b[6], b[7], v))
    lines.append('};')
    lines.append('')
    lines.append('Item g_Items[12] = {                                    // 0x42b148')
    for i in range(12):
        e = read(0x42b148 + i * 0x30, 0x30)
        nm, ok = name_ok(e, 0x20)
        assert ok, ('item padding', i)
        c, k, v, p = struct.unpack('<4i', e[0x20:])
        lines.append('    { %-16s %3d, %d, %3d, %3d },' % (cesc(nm) + ',', c, k, v, p))
    lines.append('};')
    lines.append('')
    lines.append('Upgrade g_Upgrades[6] = {                               // 0x42b388')
    for i in range(6):
        e = read(0x42b388 + i * 0x1d, 0x1d)
        nm, ok = name_ok(e, 0x15)
        assert ok, ('upgrade padding', i)
        c, p = struct.unpack('<2i', e[0x15:])
        lines.append('    { %-18s %4d, %3d },' % (cesc(nm) + ',', c, p))
    lines.append('};')
    for base, n, var in [(0x42b438, 12, 'g_pszWeaponText'), (0x42b4f8, 8, 'g_pszSupplyText'),
                         (0x42b578, 12, 'g_pszItemText'), (0x42b638, 6, 'g_pszUpgradeText')]:
        lines.append('')
        lines.append('const char* %s[%d][4] = {%s// 0x%x' % (var, n, ' ' * max(1, 36 - len(var)), base))
        for i in range(n):
            ss = [cesc(cstr_at(u32(base + i * 16 + 4 * k))) for k in range(4)]
            lines.append('    { ' + ',\n      '.join(ss) + ' },')
        lines.append('};')
    if check:
        print('gap after weapons', read(0x42b144, 4).hex(), 'after upgrades', read(0x42b436, 2).hex())
    print('\n'.join(lines))


main()
