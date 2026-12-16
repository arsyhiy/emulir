

from pathlib import Path
from collections import Counter

data = Path("work.dsk").read_bytes()

SECTOR_SIZE = 137
TRACKS = 77
SECTORS = 32

print("Track | Non-E5 sectors | Unique bytes")

for track in range(TRACKS):
    non_empty = []
    for sector in range(SECTORS):
        offset = (track * SECTORS + sector) * SECTOR_SIZE
        payload = data[offset + 3:offset + 131]

        if any(b != 0xE5 for b in payload):
            non_empty.append(sector)

    if non_empty:
        print(f"{track:5} | {non_empty} | ", end="")
        print("data found")
