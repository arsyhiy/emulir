from pathlib import Path

src = Path("work.dsk")
dst = Path("work-128.dsk")

sector_size = 137
payload_offset = 3
payload_size = 128

data = src.read_bytes()

if len(data) != 77 * 32 * sector_size:
    raise SystemExit("Unexpected disk image size")

with dst.open("wb") as out:
    for offset in range(0, len(data), sector_size):
        sector = data[offset:offset + sector_size]
        out.write(sector[payload_offset:payload_offset + payload_size])

print(f"Created {dst}: {dst.stat().st_size} bytes")
