"""Pack the release downloads into dist/ and check the archived originals.

  python tools/make_release.py --check    only compare original/ with original/MANIFEST.tsv
  python tools/make_release.py            check, then write the zips (build 2.1 first)
  python tools/make_release.py --draft    the same, while NOTICE still has an open question

dist/ gets BlastDoors-2.1.zip (the fan patch, ready to play), one zip for each original
release exactly as archived, and SHA256SUMS.txt. The files in the zips carry the dates in
the manifest, because git doesn't keep file dates.
"""
import argparse
import hashlib
import sys
import zipfile
from datetime import datetime
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ORIGINAL = ROOT / "original"
DIST = ROOT / "dist"
OPEN_QUESTION = "TO BE CONFIRMED"
VERSIONS = ["1.0", "1.1a", "1.1b", "2.01", "2.03", "2.04"]
FAN = "2.1"
FAN_DATA = "2.04"       # 2.1 plays with 2.04's art, music, sounds and texts


def read_manifest():
    files = {}
    for line in (ORIGINAL / "MANIFEST.tsv").read_text(encoding="utf-8").splitlines():
        if line.startswith("#") or not line:
            continue
        sha, size, date, path = line.split("\t")
        files[path] = (sha, int(size), datetime.strptime(date, "%Y-%m-%d %H:%M:%S"))
    return files


def check(files):
    """Every archived file must be there, unchanged, with nothing added."""
    bad = []
    for path, (sha, size, _) in files.items():
        f = ORIGINAL / path
        if not f.is_file():
            bad.append(f"missing: {path}")
        elif f.stat().st_size != size or hashlib.sha256(f.read_bytes()).hexdigest() != sha:
            bad.append(f"changed: {path}")
    for version in VERSIONS:
        for f in (ORIGINAL / version).rglob("*"):
            if f.is_file() and f.relative_to(ORIGINAL).as_posix() not in files:
                bad.append(f"not in the manifest: {f.relative_to(ORIGINAL).as_posix()}")
    return bad


def add(z, name, data, date):
    info = zipfile.ZipInfo(name, date.timetuple()[:6])
    info.compress_type = zipfile.ZIP_DEFLATED
    info.external_attr = 0o644 << 16
    z.writestr(info, data)


def crlf(path):
    """A text file with Windows line ends, for Notepad on older systems."""
    return path.read_bytes().replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")


def pack_original(version, files):
    out = DIST / f"BlastDoors-{version}-original.zip"
    with zipfile.ZipFile(out, "w") as z:
        for path, (_, _, date) in files.items():
            if path.startswith(version + "/"):
                name = path[len(version) + 1:]
                add(z, f"Blast Doors {version}/{name}", (ORIGINAL / path).read_bytes(), date)
    return out


def pack_fan(files, exe):
    out = DIST / f"BlastDoors-{FAN}.zip"
    top = f"Blast Doors {FAN}/"
    now = datetime.fromtimestamp(exe.stat().st_mtime)
    with zipfile.ZipFile(out, "w") as z:
        add(z, top + "Blast.exe", exe.read_bytes(), now)
        add(z, top + "How to play.txt", crlf(ROOT / FAN / "How to play.txt"), now)
        add(z, top + "A letter from Fred.txt", crlf(ROOT / "docs" / "letter-from-fred.txt"), now)
        add(z, top + "LICENSE.txt", crlf(ROOT / "LICENSE"), now)
        add(z, top + "NOTICE.txt", crlf(ROOT / "NOTICE"), now)
        for path, (_, _, date) in files.items():
            name = path[len(FAN_DATA) + 1:]
            if path.startswith(FAN_DATA + "/") and name != "Blast.exe":
                add(z, top + name, (ORIGINAL / path).read_bytes(), date)
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--check", action="store_true", help="only check original/")
    ap.add_argument("--draft", action="store_true", help="pack although NOTICE isn't final")
    ap.add_argument("--exe", type=Path, default=ROOT / FAN / "build" / "Blast.exe",
                    help="the 2.1 exe to pack (default: 2.1/build/Blast.exe)")
    args = ap.parse_args()

    files = read_manifest()
    bad = check(files)
    if bad:
        sys.exit("original/ doesn't match the manifest:\n  " + "\n  ".join(bad))
    print(f"original/ matches the manifest ({len(files)} files)")
    if args.check:
        return

    if OPEN_QUESTION in (ROOT / "NOTICE").read_text(encoding="utf-8"):
        if not args.draft:
            sys.exit(f"NOTICE still says '{OPEN_QUESTION}' about the rights to the game's files.\n"
                     "Settle that first, or use --draft to pack zips for testing.")
        print("DRAFT: NOTICE isn't final, don't publish these zips")
    if not args.exe.is_file():
        sys.exit(f"{args.exe} not found: run 2.1\\build.bat first")

    DIST.mkdir(exist_ok=True)
    zips = [pack_fan(files, args.exe)] + [pack_original(v, files) for v in VERSIONS]
    sums = "".join(f"{hashlib.sha256(z.read_bytes()).hexdigest()}  {z.name}\n" for z in zips)
    (DIST / "SHA256SUMS.txt").write_text(sums, encoding="ascii", newline="\n")
    for z in zips:
        print(f"dist/{z.name}  {z.stat().st_size:,} bytes")


if __name__ == "__main__":
    main()
