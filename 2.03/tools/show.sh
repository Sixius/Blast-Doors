#!/bin/sh
# show.sh ADDR... : print the Ghidra pseudocode bodies
d="$(dirname "$0")/../decomp/functions"
for a in "$@"; do echo "=== $a"; sed -n '/^\/\/ pseudocode/,$p' "$d/$a.c" | sed '1,2d' | sed '/^$/N;/^\n$/D'; done
