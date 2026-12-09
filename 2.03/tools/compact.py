"""Compact a dump: drop allocation boilerplate (operator new, NULL checks, EH state) so that
static-initialiser functions read as one line per object.
Usage: python compact.py DUMP FROM_LINE TO_LINE"""
import re, sys
lines = open(sys.argv[1]).read().split('\n')[int(sys.argv[2]) - 1:int(sys.argv[3])]
drop = re.compile(r'local_4|FUN_0043c320\(|== \((void|int|undefined4) \*\)0x0\)|= \((void|int|undefined4) \*\)0x0;|^\s*[{}]\s*$|^\s*else\s*\{?\s*$|^\s*\}\s*else\s*\{\s*$|^\s*(void|int|undefined4) \*\w+;\s*$|WARNING')
for l in lines:
    if drop.search(l):
        continue
    l = re.sub(r'\(void \*\)|\(int \*\)|\(undefined4 \*\)', '', l)
    print(l.rstrip())
