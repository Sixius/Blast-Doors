"""Rewrite Ghidra pseudocode with the names already given in src/ and notes/symbols.json.

Usage: python -I names.py ADDR...      prints decomp/functions/0xADDR.c bodies, renamed
       python -I names.py --list       prints the address -> name table

Globals are named from `extern ... name...;  // 0xADDR` and definitions with a trailing
`// 0xADDR` comment in src/*.h and src/*.cpp; functions from symbols.json.
"""
import json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, '..')

def table():
    names = {}
    pat = re.compile(r'^\s*(?:extern\s+)?[\w\s\*]+?[\s\*](\w+)\s*(?:\[[^\]]*\])*\s*(?:=[^;]*)?;\s*//\s*0x([0-9a-fA-F]{6})')
    for d in ('src',):
        for fn in sorted(os.listdir(os.path.join(ROOT, d))):
            if not fn.endswith(('.h', '.cpp')):
                continue
            for line in open(os.path.join(ROOT, d, fn), encoding='utf-8', errors='replace'):
                m = pat.match(line)
                if m:
                    names.setdefault(int(m.group(2), 16), m.group(1))
    sy = json.load(open(os.path.join(ROOT, 'notes', 'symbols.json')))['functions']
    for a, v in sy.items():
        if v.get('name'):
            names.setdefault(int(a, 16), v['name'])
    return names

def rename(text, names):
    def sub(m):
        a = int(m.group(2), 16)
        n = names.get(a)
        return n if n else m.group(0)
    return re.sub(r'\b(DAT|FUN|PTR_\w*?|s_\w*?)_00([0-9a-f]{6})\b', sub, text)

def body(a):
    p = os.path.join(ROOT, 'decomp', 'functions', a + '.c')
    t = open(p, encoding='utf-8', errors='replace').read()
    i = t.find('// pseudocode')
    t = t[t.index('\n', i) + 1:] if i >= 0 else t
    t = re.sub(r'\n\s*\n+', '\n', t)
    t = re.sub(r'.*unaff_FS_OFFSET.*\n|.*puStack_8 = .*\n|.*local_4 = .*\n', '', t)
    return t

if __name__ == '__main__':
    names = table()
    if sys.argv[1:] == ['--list']:
        for a in sorted(names):
            print('0x%06x %s' % (a, names[a]))
    else:
        for a in sys.argv[1:]:
            a = a.lower()
            a = a if a.startswith('0x') else '0x' + a
            print('=== ' + a + ' ' + names.get(int(a, 16), ''))
            print(rename(body(a), names))
