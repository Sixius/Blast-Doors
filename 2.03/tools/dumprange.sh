#!/bin/sh
# dumprange.sh LO HI : every function start in [LO,HI) from notes/all-functions.txt, with
# Ghidra pseudocode when there is some, else the disassembly up to the next start.
cd "$(dirname "$0")/.."
starts=$(awk -v lo="$1" -v hi="$2" '$1>=lo && $1<hi {print $1}' notes/all-functions.txt)
nexts=$(awk -v lo="$1" '$1>lo {print $1}' notes/all-functions.txt | head -n $(($(echo "$starts" | wc -l)+1)) )
set -- $nexts
for a in $starts; do
  shift_to=$1; shift
  if [ -f decomp/functions/$a.c ]; then
    tools/show.sh $a | tr -d '\r' | grep -v "unaff_FS_OFFSET\|puStack_8\|local_c = \*\|local_4 = 0xffffffff\|undefined4 local_c;\|undefined1 \*puStack_8;\|undefined4 local_4;\|^ *$"
  else
    echo "=== $a (disassembly)"
    python -I tools/disasm.py $a $shift_to | grep -v "nop *$\|int3 *$"
  fi
done
