# gen_inits.py - turn static-initializer pseudocode (decomp/functions/<addr>.c) that builds
# widgets with `new` into C++ definitions, one per global:
#   static Mover* g_49d780 = new Mover(new Sprite(&g_49d598, 0, 0, 0x2d0, 0x21c), -40, -30, 200);
# Names are placeholders (g_<addr>); rename by hand. Unknown calls are printed as comments.
# Usage: python -I tools/gen_inits.py ADDR...
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
FN = os.path.join(HERE, '..', 'decomp', 'functions')

CTORS = {
    '0041a530': 'Sprite',
    '00401d90': 'Container', '00401e00': 'Container', '00401e80': 'Container',
    '00401f10': 'Container', '00401fb0': 'Container', '00402060': 'Container',
    '00402ea0': 'Label', '00402f50': 'Label', '00402ff0': 'Label',
    '00403450': 'Mover', '00403490': 'Mover', '004034d0': 'Mover',
    '00403700': 'Button', '00403770': 'Button', '004037d0': 'Button', '00403840': 'Button',
    '00403cd0': 'List', '00405070': 'ImageList', '00403f30': 'RectList', '00404280': 'ScrollList',
    '00405120': 'ScrollBox', '00404950': 'Slider', '004057c0': 'Gauge', '00404f90': 'ImageButton',
}


def num(s):
    s = s.strip()
    m = re.fullmatch(r'0x([0-9a-f]+)', s)
    if m:
        v = int(m.group(1), 16)
        if v >= 0x80000000:
            return str(v - 0x100000000)
        return s
    return s


def arg(s, env):
    s = s.strip()
    s = re.sub(r'^\((?:undefined\d?|int|char|void|uint) ?\**\)', '', s).strip()
    if s in env:
        return env[s]
    m = re.fullmatch(r'&?(?:DAT|PTR)_00([0-9a-f]{6})', s.lstrip('&_'))
    if s.startswith('&DAT_') or s.startswith('&_DAT_'):
        return '&g_' + re.search(r'00([0-9a-f]{6})', s).group(1)
    if re.fullmatch(r'_?DAT_00[0-9a-f]{6}', s):
        return 'g_' + re.search(r'00([0-9a-f]{6})', s).group(1)
    if s.startswith('&LAB_00') or s.startswith('FUN_00') or s.startswith('LAB_00'):
        return 'Fn_' + re.search(r'00([0-9a-f]{6})', s).group(1)
    if s.startswith('s_') and re.search(r'_00([0-9a-f]{6})$', s):
        return 'S_' + re.search(r'_00([0-9a-f]{6})$', s).group(1)
    if s == '(void *)0x0' or s == '0x0':
        return 'NULL'
    return num(s)


def split_args(s):
    out, depth, cur = [], 0, ''
    for c in s:
        if c == '(':
            depth += 1
        elif c == ')':
            depth -= 1
        if c == ',' and depth == 0:
            out.append(cur)
            cur = ''
        else:
            cur += c
    if cur.strip():
        out.append(cur)
    return out


def convert(addr):
    path = os.path.join(FN, addr + '.c')
    text = open(path).read()
    env = {}
    lines = []
    for raw in text.splitlines():
        ln = raw.strip()
        m = re.match(r'(\S+) = (?:\([^)]*\))?FUN_([0-9a-f]{8})\((.*)\);$', ln)
        if m:
            lhs, fn, args = m.group(1), m.group(2), split_args(m.group(3))
            if fn == '0043c320':            # operator new
                env[lhs] = None
                continue
            if fn in CTORS:
                a = [arg(x, env) for x in args[1:]]
                env[lhs] = 'new %s(%s)' % (CTORS[fn], ', '.join(a))
                env[args[0].strip()] = env[lhs]
                if re.fullmatch(r'_?DAT_00[0-9a-f]{6}', lhs):
                    lines.append((lhs, env[lhs]))
                continue
        m = re.match(r'FUN_([0-9a-f]{8})\((\w+),(.*)\);$', ln)
        if m and m.group(1) in CTORS:   # constructor called for effect: this is the object
            a = [arg(x, env) for x in split_args(m.group(3))]
            env[m.group(2)] = 'new %s(%s)' % (CTORS[m.group(1)], ', '.join(a))
            continue
        m = re.match(r'\*(\w+) = &PTR_FUN_00([0-9a-f]{6});$', ln)
        if m:
            env[m.group(1)] = (env.get(m.group(1)) or '') + ' /* vtable 0x%s */' % m.group(2)
            continue
        m = re.match(r'(_?DAT_00[0-9a-f]{6}) = (\w+);$', ln)
        if m and env.get(m.group(2)):
            lines.append((m.group(1), env[m.group(2)]))
            continue
        m = re.match(r'(\w+) = (\w+);$', ln)
        if m and m.group(2) in env and not m.group(1).startswith(('DAT', '_DAT')):
            env[m.group(1)] = env[m.group(2)]
            continue
        m = re.match(r'FUN_([0-9a-f]{8})\((.*)\);$', ln)
        if m and m.group(1) not in ('0043c320',):
            lines.append((None, '// call 0x%s(%s)' % (m.group(1).lstrip('0'), m.group(2))))
    print('// %s' % addr)
    for lhs, expr in lines:
        if lhs is None:
            print(expr)
        else:
            a = re.search(r'00([0-9a-f]{6})', lhs).group(1)
            if '/* vtable 0x44c578 */' in expr:
                expr = expr.replace('new Container(', 'new Panel(', 1).replace(' /* vtable 0x44c578 */', '')
            cls = re.match(r'new (\w+)', expr)
            cls = cls.group(1) if cls else 'void'
            print('static %s* g_%s = %s;' % (cls, a, expr))


for a in sys.argv[1:]:
    convert(a)
