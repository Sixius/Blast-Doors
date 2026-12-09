# gen_items.py - print the supply, upgrade and weapon table builders of Blast.exe 2.01 as C++
# (the bodies of InitSupplies 0x40b2f0, InitUpgrades 0x40b810 and InitWeapons 0x40d7d0 in src/items.cpp
# and src/weapons.cpp). The original fills each table entry by entry with `new` and a constructor,
# so the arguments are read from the pushes before each constructor call.
# Usage: python -I tools/gen_items.py supplies|upgrades|weapons
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from peek import read  # noqa: E402

BS = chr(92)
RANGES = {
    'supplies': (0x40b2f0, 0x40b800),
    'upgrades': (0x40b810, 0x40c230),
    'weapons': (0x40d7d0, 0x40e840),
}
CTORS = {0x40c280: 'Supply', 0x40c320: 'Upgrade', 0x40e860: 'Weapon', 0x40e910: 'WeaponMulti',
         0x40e840: 'WeaponEmpty'}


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


def disasm(lo, hi):
    r = subprocess.run([sys.executable, '-I', os.path.join(HERE, 'disasm.py'), hex(lo), hex(hi)],
                       capture_output=True, text=True, check=True)
    return r.stdout.splitlines()


def imm(s):
    s = s.strip()
    neg = s.startswith('-')
    v = int(s.lstrip('-'), 16) if s.lstrip('-').startswith('0x') else int(s.lstrip('-'))
    return -v if neg else v


def entries(lo, hi):
    pushes = []
    out = []
    pending = None
    for ln in disasm(lo, hi):
        m = re.match(r'\s*([0-9a-f]+): (\S+)\s*(.*)', ln)
        if not m:
            continue
        op, arg = m.group(2), m.group(3)
        if op == 'call':
            tgt = int(arg.split()[0], 16)
            if tgt == 0x43c320:          # operator new
                pushes = []
            elif tgt in CTORS:
                pending = (CTORS[tgt], list(reversed(pushes)))
                pushes = []
        elif op == 'push':
            if re.match(r'^-?(0x[0-9a-f]+|\d+)$', arg):
                pushes.append(imm(arg))
            elif arg in ('ecx', 'edx', 'ebx', 'esi', 'edi', 'ebp'):
                pushes.append('END')     # mov reg, [0x461158]: the warhead-list terminator
            else:
                pushes.append(arg)
        elif op == 'mov' and pending and re.match(r'dword ptr \[0x4[0-9a-f]+\], eax', arg):
            slot = int(re.search(r'\[(0x[0-9a-f]+)\]', arg).group(1), 16)
            out.append((slot, pending[0], pending[1]))
            pending = None
    return out


def s(v):
    return 'NULL' if v == 0 else cesc(cstr_at(v))


def fmt(kind, a):
    if kind == 'Supply':            # (name, kind, value, desc)
        name, k, val, desc = a
        return 'new Supply(%s, %d, %d, %s)' % (s(name), k, val, s(desc))
    if kind == 'Upgrade':           # (name, cost, prestige, mask, limit, desc)
        name, cost, pres, mask, lim, desc = a
        return 'new Upgrade(%s, %d, %d, %d, %d, %s)' % (s(name), cost, pres, mask, lim, s(desc))
    if kind == 'Weapon':            # (name, type, speed, radius, damage, emp, crit, look, sound, desc)
        name = a[0]
        nums = ', '.join(str(x) for x in a[1:9])
        return 'new Weapon(%s, %s, %s)' % (s(name), nums, s(a[9]))
    if kind == 'WeaponMulti':       # (this, name, type, speed, look, sound, desc, warheads..., END)
        a = a[1:]
        name, typ, spd, look, snd, desc = a[:6]
        rest = []
        for w in a[6:]:
            if w == 'END':
                rest.append('g_nWarheadEnd')
            else:
                rest.append('WARHEAD(%d, %d, %d)' % (w >> 16, (w >> 8) & 0xff if (w >> 8) & 0xff < 0x80 else ((w >> 8) & 0xff) - 0x100,
                                                     (w & 0xff) if (w & 0xff) < 0x80 else (w & 0xff) - 0x100))
        return 'Weapon::NewMulti(%s, %d, %d, %d, %d, %s,\n        %s)' % (
            s(name), typ, spd, look, snd, s(desc), ', '.join(rest))
    if kind == 'WeaponEmpty':
        return 'new Weapon()'
    raise ValueError(kind)


def main():
    which = sys.argv[1]
    lo, hi = RANGES[which]
    base = {'supplies': 0x461078, 'upgrades': 0x4610c8, 'weapons': 0x461160}[which]
    arr = {'supplies': 'g_pSupply', 'upgrades': 'g_pUpgrade', 'weapons': 'g_pWeapon'}[which]
    for slot, kind, a in entries(lo, hi):
        print('    %s[%d] = %s;' % (arr, (slot - base) // 4, fmt(kind, a)))


if __name__ == '__main__':
    main()
