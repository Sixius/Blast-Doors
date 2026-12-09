"""retag.py MAP.tsv SRCDIR DSTDIR OLDVER

Copies a version's source tree, rewriting the addresses in comments (text after //) through
an addrmap.py map. Range ends like 0x40180f map through end+1. An address the map does not
know is written as OLDVER:0x...... so it stands out for review. Prints the counts and writes
DSTDIR/../notes/retag-unmapped.txt.
"""
import os
import re
import shutil
import sys

mp, src, dst, oldver = sys.argv[1:5]
m = {}
for l in open(mp):
    a, b, c, s = l.split('\t')
    if float(s) >= 0.5:
        m[int(a, 16)] = int(b, 16)

HEX = re.compile(r'(?<![\w:])0x(4[0-9a-fA-F]{5})\b')
unm = {}
done = 0


def sub(mo, fname):
    global done
    a = int(mo.group(1), 16)
    if a in m:
        done += 1
        return '0x%x' % m[a]
    if (a + 1) in m:
        done += 1
        return '0x%x' % (m[a + 1] - 1)
    unm.setdefault(a, set()).add(fname)
    return '%s:0x%x' % (oldver, a)


os.makedirs(dst, exist_ok=True)
for f in sorted(os.listdir(src)):
    p = os.path.join(src, f)
    if os.path.isdir(p):
        shutil.copytree(p, os.path.join(dst, f), dirs_exist_ok=True)
        continue
    if not f.endswith(('.cpp', '.h')):
        shutil.copy2(p, os.path.join(dst, f))
        continue
    data = open(p, newline='', encoding='latin1').read()
    out = []
    for line in data.splitlines(keepends=True):
        i = line.find('//')
        if i >= 0:
            line = line[:i] + HEX.sub(lambda mo: sub(mo, f), line[i:])
        out.append(line)
    open(os.path.join(dst, f), 'w', newline='', encoding='latin1').write(''.join(out))

notes = os.path.join(dst, '..', 'notes')
os.makedirs(notes, exist_ok=True)
with open(os.path.join(notes, 'retag-unmapped.txt'), 'w') as w:
    for a in sorted(unm):
        w.write('0x%x\t%s\n' % (a, ' '.join(sorted(unm[a]))))
print(done, 'rewritten,', len(unm), 'unmapped')
