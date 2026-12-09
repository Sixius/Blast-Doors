"""funcmatch.py OLDDIR NEWDIR OUT.tsv

Pairs the functions of two Blast.exe versions from their Ghidra pseudocode (decomp/functions/
0xADDR.c). Addresses are normalised away (FUN_/DAT_/LAB_/PTR_/s_..._ADDR names, 0x4xxxxx
constants) so that a function that only moved matches exactly. Pairing order:
  1. identical normalised text (unique on both sides),
  2. identical text after also dropping numbers (constant tweaks),
  3. greedy best similarity (difflib ratio on token lists) above 0.6, restricted to the same
     neighbourhood (the functions are in the same order in every version).
Writes: old_addr, new_addr, kind (same / consts / changed / removed / added), similarity.
"""
import difflib
import os
import re
import sys

ADDR_NAME = re.compile(r'\b(FUN|DAT|LAB|PTR|UNK|switchD|caseD|thunk_FUN|_DAT)_[0-9a-fA-F]{6,8}\w*')
S_NAME = re.compile(r'\b(s|u|PTR_s)_(\w*?)_([0-9a-fA-F]{8})\b')
BIG_HEX = re.compile(r'0x4[0-9a-fA-F]{5}\b')
NUM = re.compile(r'\b(0x[0-9a-fA-F]+|\d+)\b')
TOKEN = re.compile(r'[A-Za-z_]\w*|0x[0-9a-fA-F]+|\d+|\S')


def load(d):
    out = {}
    for f in os.listdir(d):
        if not f.endswith('.c'):
            continue
        addr = int(f[:-2], 16)
        lines = open(os.path.join(d, f), encoding='utf-8', errors='replace').read().split('\n')
        body = '\n'.join(l for l in lines if not l.startswith('//'))
        body = S_NAME.sub(lambda m: 's_' + m.group(2), body)
        body = ADDR_NAME.sub(lambda m: m.group(1), body)
        body = BIG_HEX.sub('ADDR', body)
        body = re.sub(r'\b(local|param|iVar|uVar|pcVar|piVar|puVar|bVar|cVar|sVar|pbVar|fVar|dVar|lVar|in_stack|extraout|unaff|in)_?\w*', 'V', body)
        body = re.sub(r'\s+', ' ', body).strip()
        out[addr] = body
    return out


def main():
    old, new, outp = sys.argv[1:4]
    A, B = load(old), load(new)
    pairs = {}
    used_b = set()

    def unique_map(fa, fb, kind):
        ia, ib = {}, {}
        for a in A:
            if a not in pairs:
                ia.setdefault(fa(A[a]), []).append(a)
        for b in B:
            if b not in used_b:
                ib.setdefault(fb(B[b]), []).append(b)
        for k, la in ia.items():
            lb = ib.get(k)
            if lb and len(la) == 1 and len(lb) == 1:
                pairs[la[0]] = (lb[0], kind, 1.0)
                used_b.add(lb[0])

    unique_map(lambda s: s, lambda s: s, 'same')
    nonum = lambda s: NUM.sub('N', s)
    unique_map(nonum, nonum, 'consts')

    # neighbourhood-limited similarity for the rest, using matched anchors
    sa = sorted(A)
    sb = sorted(B)
    toks = {}
    def tk(side, k, s):
        key = (side, k)
        if key not in toks:
            toks[key] = TOKEN.findall(s)
        return toks[key]
    rest_a = [a for a in sa if a not in pairs]
    cands = []
    for a in rest_a:
        # anchors: nearest matched function before and after a
        prev = max((x for x in pairs if x < a), default=None)
        nxt = min((x for x in pairs if x > a), default=None)
        lo = pairs[prev][0] if prev is not None else 0
        hi = pairs[nxt][0] if nxt is not None else 1 << 32
        ta = tk('a', a, A[a])
        for b in sb:
            if b in used_b or b < lo or b > hi:
                continue
            tb = tk('b', b, B[b])
            if abs(len(ta) - len(tb)) > max(len(ta), len(tb)) * 0.6 + 20:
                continue
            sm = difflib.SequenceMatcher(None, ta, tb, autojunk=False)
            if sm.real_quick_ratio() < 0.6 or sm.quick_ratio() < 0.6:
                continue
            r = sm.ratio()
            if r >= 0.6:
                cands.append((r, a, b))
    for r, a, b in sorted(cands, reverse=True):
        if a in pairs or b in used_b:
            continue
        pairs[a] = (b, 'changed', r)
        used_b.add(b)

    with open(outp, 'w') as w:
        w.write('old\tnew\tkind\tsimilarity\n')
        for a in sa:
            if a in pairs:
                b, k, r = pairs[a]
                w.write('0x%x\t0x%x\t%s\t%.3f\n' % (a, b, k, r))
            else:
                w.write('0x%x\t-\tremoved\t0\n' % a)
        for b in sb:
            if b not in used_b:
                w.write('-\t0x%x\tadded\t0\n' % b)
    kinds = {}
    for a in sa:
        kinds[pairs[a][1] if a in pairs else 'removed'] = kinds.get(pairs[a][1] if a in pairs else 'removed', 0) + 1
    kinds['added'] = len([b for b in sb if b not in used_b])
    print(kinds)


main()
