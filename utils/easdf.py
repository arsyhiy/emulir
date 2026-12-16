from pathlib import Path

data = Path("work.dsk").read_bytes()

SECTOR_SIZE = 137
TRACK_SIZE = 32 * SECTOR_SIZE

# CP/M block 8 начинается на дорожке 10, секторе 0,
# если использовать последовательную нумерацию.
track = 10

for sector in range(32):
    offset = track * TRACK_SIZE + sector * SECTOR_SIZE
    raw = data[offset:offset + SECTOR_SIZE]
    payload = raw[3:131]

    print(
        f"Sector {sector:02}: "
        f"header={raw[:3].hex(' ')} "
        f"data={payload[:16].hex(' ')}"
    )
