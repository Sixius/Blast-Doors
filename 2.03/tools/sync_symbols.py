"""Adds every function tagged '// 0xADDR' in src/*.cpp to notes/symbols.json (name and source).

A tag is a line that is only '// 0x...' (optionally followed by text); the function is the
next line that looks like a definition. Existing entries keep their status; their name and
source are updated to match the code.
Usage: python tools/sync_symbols.py
"""
import json, os, re, glob

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
path = os.path.join(ROOT, 'notes', 'symbols.json')
sym = json.load(open(path))
funcs = sym.setdefault('functions', {})
tag = re.compile(r'^// (0x4[0-9a-f]{5})\b')
defn = re.compile(r'^[A-Za-z_][\w\s\*&:<>,]*?\b([A-Za-z_]\w*(?:::~?\w+)?)\s*\(')
added = changed = 0
for f in sorted(glob.glob(os.path.join(ROOT, 'src', '*.cpp'))):
    lines = open(f, encoding='latin-1').read().split('\n')
    for i, l in enumerate(lines):
        m = tag.match(l)
        if not m:
            continue
        addr = m.group(1)
        for l2 in lines[i + 1:i + 12]:
            if l2.startswith('//') or not l2.strip():
                continue
            d = defn.match(l2)
            if d and not l2.rstrip().endswith(';'):
                name = d.group(1)
                src = 'src/' + os.path.basename(f)
                e = funcs.get(addr)
                if e is None:
                    funcs[addr] = {'name': name, 'status': 'confirmed', 'source': src}
                    added += 1
                elif e.get('name') != name or e.get('source') != src:
                    e['name'] = name
                    e['source'] = src
                    changed += 1
            break
sym['functions'] = dict(sorted(funcs.items()))
json.dump(sym, open(path, 'w'), indent=1)
print(f'{added} added, {changed} updated, {len(funcs)} functions')
