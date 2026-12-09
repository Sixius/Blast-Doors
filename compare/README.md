# Comparing versions

These scripts carried a reconstruction from one version to the next (2.01 → 2.03 → 2.04). They work on Ghidra's pseudocode of the two exes, one `.c` file per function (see `tools/ghidra/DecompAll.java` in a version folder), so you need both original exes to run them.

1. `funcmatch.py` pairs each function of the new exe with one in the old exe. Addresses are blanked out first, so a function that only moved still matches. The result is `match_*.tsv`.
2. `addrmap.py` aligns the disassembly of each pair and builds a map from old addresses to new ones, for code and data alike: `addrmap_*.tsv`.
3. `retag.py` copies the old version's source and rewrites every `// 0xADDR` comment through that map. Addresses it can't place are marked so they stand out.
4. `worklist.py` lists the changed and new functions, each with a diff of its pseudocode. That list was the to-do list for rewriting.

`files.txt` lists the data files that changed between versions, and `strings_*.txt` the strings that appeared or disappeared from the exe, which was a quick first hint of what each release changed.

`changes-1.1b-2.01.md` is different: 2.01 was a full rewrite, so nothing could be carried over. It's a hand-written comparison of the two games, from their reconstructed source.
