#!/usr/bin/env python3
"""
Put files into a CP/M disk image and convert it to physical Altair format.

Pipeline:
  1. cpmcp  -f <format> <logical.img> <file> 0:<NAME>   (add files, CP/M level)
  2. wrap each 128-byte sector with Altair 88-DCDD framing
       [0x80+track, 0x0E, 0xD2] + data + [B7 C8 CD A5 2B 00]
     and pad extra tracks with 0xE5
  3. cpmls  -f <format> -l <logical.img>                (show directory)

Examples:
  python3 dskput.py rogue-game-70.dsk hello.txt
  python3 dskput.py work.dsk hello.txt readme.md -o work-altair.dsk
  python3 dskput.py work.dsk hello.txt --format altair70 --total-tracks 77
"""

import argparse
import shutil
import subprocess
import sys
from pathlib import Path

# ---- defaults (override via CLI) ----
DEFAULT_FORMAT       = "altair70"   # diskdefs format name for cpmtools
DEFAULT_CPM_TRACKS   = 70           # logical CP/M image track count
DEFAULT_TOTAL_TRACKS = 77           # physical Altair image track count
DEFAULT_SECTORS      = 32           # sectors per track
DEFAULT_SECTOR_SIZE  = 128          # bytes per sector
DEFAULT_FILL         = 0xE5         # byte used to pad extra tracks

# Altair physical sector markers
SECTOR_HEADER  = bytes([0x0E, 0xD2])
SECTOR_TRAILER = bytes([0xB7, 0xC8, 0xCD, 0xA5, 0x2B, 0x00])


def parse_int(v: str) -> int:
    """Accept 0xE5, 229, 0b11100101, 0o345."""
    try:
        return int(v, 0)
    except ValueError:
        raise argparse.ArgumentTypeError(f"not an integer: {v!r}")


def check_tools() -> None:
    missing = [t for t in ("cpmcp", "cpmls") if shutil.which(t) is None]
    if missing:
        sys.exit(f"ERROR: not found: {', '.join(missing)}. "
                 f"Install cpmtools (apt install cpmtools).")


def check_format(fmt: str) -> None:
    """Make sure cpmtools knows the requested format."""
    r = subprocess.run(["cpmls", "-f", fmt, "/dev/null"],
                       capture_output=True, text=True)
    # cpmls may fail on empty file, but "unknown format" is fatal
    if "unknown" in (r.stderr or "").lower():
        sys.exit(f"ERROR: unknown CP/M format {fmt!r}.\n"
                 f"Check /etc/cpmtools/diskdefs or ~/.cpmtools/diskdefs "
                 f"for a '{fmt}' entry.\nstderr: {r.stderr.strip()}")


def add_files(image: Path, files: list[Path], fmt: str) -> None:
    for source in files:
        if not source.is_file():
            sys.exit(f"ERROR: file not found: {source}")

        # CP/M 8.3 names are uppercase; cpmcp will truncate if needed
        target = source.name.upper()
        print(f"Adding: {source} -> 0:{target}")

        r = subprocess.run(
            ["cpmcp", "-f", fmt, str(image), str(source), f"0:{target}"],
            capture_output=True, text=True,
        )
        if r.returncode != 0:
            sys.exit(f"ERROR: cpmcp failed for {source}:\n{r.stderr.strip()}")
        if r.stderr.strip():
            # cpmcp prints warnings (e.g. truncated name) to stderr
            print(f"  warning: {r.stderr.strip()}")


def convert_to_altair(src: Path, dst: Path, *,
                      cpm_tracks: int, total_tracks: int,
                      sectors: int, sector_size: int, fill: int) -> None:
    data = src.read_bytes()
    expected = cpm_tracks * sectors * sector_size
    if len(data) != expected:
        sys.exit(
            f"ERROR: {src} is {len(data)} bytes, expected {expected} "
            f"({cpm_tracks} trk x {sectors} sec x {sector_size} B).\n"
            f"Hint: does format '{DEFAULT_FORMAT}' match the image size? "
            f"Try another -f / diskdefs entry."
        )

    fill_sector = bytes([fill]) * sector_size
    out = bytearray()

    for track in range(total_tracks):
        track_byte = 0x80 + track
        for sector in range(sectors):
            if track < cpm_tracks:
                off = (track * sectors + sector) * sector_size
                payload = data[off:off + sector_size]
            else:
                payload = fill_sector

            out.append(track_byte)
            out.extend(SECTOR_HEADER)
            out.extend(payload)
            out.extend(SECTOR_TRAILER)

    dst.write_bytes(out)
    per_sector = 1 + len(SECTOR_HEADER) + sector_size + len(SECTOR_TRAILER)
    print(f"\nCreated: {dst}  ({len(out)} B, "
          f"{total_tracks} trk, {per_sector} B/sector framed)")


def show_directory(image: Path, fmt: str) -> None:
    print("\nCP/M directory:")
    r = subprocess.run(["cpmls", "-f", fmt, "-l", str(image)],
                       capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stderr.strip(), file=sys.stderr)
        sys.exit(1)
    print(r.stdout, end="")


def main(argv=None) -> None:
    p = argparse.ArgumentParser(
        description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )
    p.add_argument("image", type=Path,
                   help="logical CP/M image (modified in place)")
    p.add_argument("files", nargs="+", type=Path,
                   help="files to add, e.g. hello.txt readme.md")
    p.add_argument("-o", "--output", type=Path, default=None,
                   help="output physical image (default: <image>-altair.dsk)")
    p.add_argument("-f", "--format", default=DEFAULT_FORMAT,
                   help="cpmtools diskdefs format (default %(default)s)")
    p.add_argument("--cpm-tracks", type=int, default=DEFAULT_CPM_TRACKS,
                   help="logical track count (default %(default)s)")
    p.add_argument("--total-tracks", type=int, default=DEFAULT_TOTAL_TRACKS,
                   help="physical track count (default %(default)s)")
    p.add_argument("--sectors", type=int, default=DEFAULT_SECTORS,
                   help="sectors per track (default %(default)s)")
    p.add_argument("--sector-size", type=int, default=DEFAULT_SECTOR_SIZE,
                   help="bytes per sector (default %(default)s)")
    p.add_argument("--fill", type=parse_int, default=DEFAULT_FILL,
                   help="pad byte for extra tracks (default %(default)#04x)")
    p.add_argument("-q", "--quiet", action="store_true",
                   help="no directory listing at the end")
    args = p.parse_args(argv)

    check_tools()

    if not args.image.is_file():
        sys.exit(f"ERROR: image not found: {args.image}")

    check_format(args.format)
    add_files(args.image, args.files, args.format)

    out = args.output or args.image.with_name(args.image.stem + "-altair.dsk")
    convert_to_altair(
        args.image, out,
        cpm_tracks=args.cpm_tracks,
        total_tracks=args.total_tracks,
        sectors=args.sectors,
        sector_size=args.sector_size,
        fill=args.fill,
    )

    if not args.quiet:
        show_directory(args.image, args.format)


if __name__ == "__main__":
    main()
