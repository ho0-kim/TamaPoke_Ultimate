"""Extract the bundled installer packs into the emulator's microSD mirror."""
from pathlib import Path
import re
import struct
import tempfile


ROOT = Path(__file__).resolve().parent.parent
DEST = ROOT / "tools/sdcard/mons"


def unpack(pack, dest=DEST):
    with pack.open("rb") as stream:
        magic, count = struct.unpack("<4sH", stream.read(6))
        if magic != b"TPAK" or count == 0:
            raise ValueError(f"Invalid pack: {pack}")
        entries = []
        for _ in range(count):
            length, = struct.unpack("B", stream.read(1))
            name = stream.read(length).decode("ascii")
            size, = struct.unpack("<I", stream.read(4))
            if not re.fullmatch(r"mons/[a-zA-Z0-9_-]+\.bin", name) or not size:
                raise ValueError(f"Invalid entry: {name}")
            entries.append((dest / Path(name).name, size))
        if stream.tell() + sum(size for _, size in entries) != pack.stat().st_size:
            raise ValueError(f"Truncated pack: {pack}")
        for target, size in entries:
            data = stream.read(size)
            if target.exists() and target.read_bytes() == data:
                continue
            with tempfile.NamedTemporaryFile(dir=dest, delete=False) as tmp:
                tmp.write(data)
            Path(tmp.name).replace(target)


if __name__ == "__main__":
    DEST.mkdir(parents=True, exist_ok=True)
    for path in sorted((ROOT / "web").glob("sprites-*.pak")):
        unpack(path)
    print(f"{len(list(DEST.glob('*.bin')))} files in {DEST}")
