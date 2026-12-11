# Contributing

Five programs share this repository. Please help keep them apart.

## Faithful versions and the fan patch

`1.1b`, `2.01`, `2.03` and `2.04` are reconstructions of the shipped games. Changes there should bring the code closer to the original, or fix something that breaks on modern Windows (a crash, a hang, an overflow). Please don't add features, rebalance or tidy up the style there. If the original had a bug, the reconstruction keeps it and marks it `QUIRK:`.

Every deliberate difference from the original goes behind a `WIN11:` comment, with the original code under `#ifdef BD_ORIGINAL`, so that `build.bat original` still builds the game as it was.

`2.1` is the fan patch, and that's where new features and fixes go. Mark them `FAN:` and add them to `2.1/CHANGES.md`.

## Commits

- One commit touches one version folder. Start the subject with the folder: `[2.1] Enter fires in battle`, `[2.04] Fix the store scroll bar`.
- Changes to the shared files (the top-level docs, `vcenv.bat`, `mkplay.bat`, `original/`, `tools/`, `compare/`, `.github/`) get their own commits, without a prefix.
- The versions don't share code, even where files are identical. If a fix belongs in several versions, make one commit per version and mention the others in the message.
- 2.03, 2.04 and 2.1 each began as a copy of the version before. History shows that as a "Start from the ... source" commit, so `git diff` between a version and its parent shows only real changes.

## The original files

`original/` is an archive of the shipped games. Please don't edit, convert or tidy up anything in it. CI compares it with `original/MANIFEST.tsv`. The same goes for the resources in the `src/res` folders, which come from the original exes.

Don't add art, music or sounds from other games or films. Raw decompiler output doesn't belong here either; `.gitignore` covers the usual places.

## Before you send a change

- `build.bat` in the folder you changed should build with no new warnings.
- For a faithful version, compare the behaviour with the original exe of that version.
- CI builds every version on each push and pull request. It can't play the game, so please do that yourself, from the `play` folder the build makes.

## Licence

The repository is released under the [Apache License 2.0](LICENSE). Contributions are accepted under the same licence (section 5).
