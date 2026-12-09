"""worklist.py OLDVER NEWVER OLDDECOMP NEWDECOMP MATCH.tsv MAP.tsv OLDSRC OUTDIR

For each changed or added function of NEWVER: a unified diff of the pseudocode (old addresses
rewritten through the map, so moved globals and callees do not show) in OUTDIR/diffs/, and
OUTDIR/worklist.md listing them with the old source file that holds the old function.
"""
import difflib
import glob
import os
import re
import sys

oldver, newver, od, nd, mt, mp, osrc, out = sys.argv[1:9]
m = {}
for l in open(mp):
    a, b, c, s = l.split('\t')
    m[int(a, 16)] = int(b, 16)

# which old source file implements each old address (the // 0xADDR tags)
where = {}
for f in glob.glob(os.path.join(osrc, '*.cpp')):
    for l in open(f, errors='replace'):
        mo = re.match(r'\s*//\s*0x(4[0-9a-f]{5})\b', l)
        if mo:
            where.setdefault(int(mo.group(1), 16), os.path.basename(f))

NAME = re.compile(r'\b(FUN|DAT|LAB|PTR|s_\w*?|u_\w*?|_DAT)_([0-9a-fA-F]{8})\b')


def body(d, a, remap):
    p = os.path.join(d, '0x%x.c' % a)
    if not os.path.exists(p):
        return []
    lines = [l for l in open(p, errors='replace').read().split('\n') if not l.startswith('//') and l.strip()]
    if remap:
        def r(mo):
            x = int(mo.group(2), 16)
            return '%s_%08x' % (mo.group(1), m.get(x, x)) if x in m else mo.group(0) + '?'
        lines = [NAME.sub(r, l) for l in lines]
    return lines


os.makedirs(os.path.join(out, 'diffs'), exist_ok=True)
rows = []
for l in open(mt):
    p = l.rstrip('\n').split('\t')
    if p[0] == 'old':
        continue
    kind = p[2]
    if kind in ('same', 'removed'):
        if kind == 'removed':
            a = int(p[0], 16)
            rows.append((a, 'removed', p[0], where.get(a, '?'), 0))
        continue
    b = int(p[1], 16)
    if kind == 'added':
        nb = body(nd, b, False)
        rows.append((b, 'added', '-', '-', len(nb)))
        continue
    a = int(p[0], 16)
    ob, nb = body(od, a, True), body(nd, b, False)
    diff = list(difflib.unified_diff(ob, nb, '%s 0x%x' % (oldver, a), '%s 0x%x' % (newver, b), lineterm='', n=2))
    changed = sum(1 for x in diff if x[:1] in '+-' and x[:3] not in ('+++', '---'))
    if changed == 0:
        continue
    with open(os.path.join(out, 'diffs', '0x%x.diff' % b), 'w') as w:
        w.write('\n'.join(diff) + '\n')
    rows.append((b, kind, p[0], where.get(a, '?'), changed))

with open(os.path.join(out, 'worklist.md'), 'w') as w:
    w.write('# %s -> %s work list\n\nnew address | kind | old address | old source | changed lines\n---|---|---|---|---\n' % (oldver, newver))
    for r in sorted(rows, key=lambda r: (r[1] == 'removed', r[0])):
        w.write('0x%x | %s | %s | %s | %d\n' % r)
print(len(rows), 'entries;', sum(1 for r in rows if r[1] == 'added'), 'added,', sum(1 for r in rows if r[1] == 'removed'), 'removed')
