"""Disassemble Blast.exe 2.01 by virtual address (needs capstone: pip install capstone, or set BD_PYLIB to a folder holding it).

Usage: python disasm.py ADDR [END|+N]     from ADDR to END (or N bytes; default: to the next RET)
       python disasm.py ADDR -g PATTERN   only lines matching PATTERN, with 3 lines before them
Known global names from src/ are shown after each instruction that uses one.
"""
import os, re, sys
if os.environ.get('BD_PYLIB'):
    sys.path.insert(0, os.environ['BD_PYLIB'])   # optional: a folder holding capstone
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import capstone
from peek import read
from names import table
from iat import iat

def main():
    a = int(sys.argv[1], 16)
    end, pat = None, None
    args = sys.argv[2:]
    if args and args[0] == '-g':
        pat = re.compile(args[1], re.I)
    elif args:
        end = a + int(args[0][1:], 16) if args[0].startswith('+') else int(args[0], 16)
    names = table()
    names.update(iat())
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    code = read(a, (end - a) if end else 0x4000)
    lines = []
    for ins in md.disasm(code, a):
        s = '%06x: %-6s %s' % (ins.address, ins.mnemonic, ins.op_str)
        refs = [names[int(h, 16)] for h in re.findall(r'0x([0-9a-f]{6})\b', ins.op_str) if int(h, 16) in names]
        if refs:
            s += '    ; ' + ', '.join(refs)
        lines.append(s)
        if end is None and pat is None and ins.mnemonic == 'ret':
            break
        if end is not None and ins.address >= end:
            break
        if pat is not None and ins.mnemonic == 'ret' and ins.address > a + 0x3000:
            break
    if pat:
        keep = set()
        for i, l in enumerate(lines):
            if pat.search(l):
                keep.update(range(max(0, i - 3), i + 1))
        lines = [lines[i] for i in sorted(keep)]
    print('\n'.join(lines))

main()
