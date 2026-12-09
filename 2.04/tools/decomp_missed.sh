#!/bin/sh
# decomp_missed.sh : decompile every function start in notes/all-functions.txt that has no
# decomp/functions/<addr>.c yet, with Ghidra headless and tools/ghidra/DecompMissed.java.
# Runs a fresh import and auto-analysis in a scratch project (a few minutes).
cd "$(dirname "$0")/.."
here=$(pwd -W)
list="$TEMP/bd_missed.txt"
: > "$list"
for a in $(awk '/^0x/ {print $1}' notes/all-functions.txt); do
  [ -f decomp/functions/$a.c ] || echo $a >> "$list"
done
echo "$(wc -l < "$list") starts to decompile"
proj="$TEMP/bd_ghidra_proj"; rm -rf "$proj"; mkdir -p "$proj"
: "${JAVA_HOME:?set JAVA_HOME to a JDK (21 or later)}"
"${GHIDRA_HOME:?set GHIDRA_HOME to the Ghidra folder}/support/analyzeHeadless.bat" "$(cygpath -w "$proj")" bd \
  -import "$here/../../blast doors 2.03/Blast.exe" \
  -scriptPath "$here/tools/ghidra" -postScript DecompMissed.java "$(cygpath -w "$list")" "$here/decomp/functions" \
  -deleteProject 2>&1 | grep -E "DecompMissed|ERROR|Exception" 
