#!/usr/bin/env python3
"""Check local assets, serial transfers and preservation of NVS during installation.

Inspect both firmware partition tables and the erase prompt used by ESP Web Tools.
Run with python3 tools/check_installer.py.
"""
import base64
import hashlib
from pathlib import Path
import re
import subprocess
import json
import os
import struct
import sys

from dex_data import DEX, REGIONS

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
WEB = os.path.join(ROOT, "web")


def partitions(path):
    """The partition table as (label, offset, size), read from the .bin."""
    out = []
    with open(path, "rb") as f:
        blob = f.read()
    for i in range(0, len(blob), 32):
        e = blob[i:i + 32]
        if len(e) < 32 or e[:2] != b"\xAA\x50":
            break
        off, size = struct.unpack("<II", e[4:12])
        label = e[12:28].rstrip(b"\x00").decode("ascii", "replace")
        out.append((label, off, size))
    return out


def main(manifest_name="manifest.json"):
    print("=== %s ===" % manifest_name)
    manifest_path = os.path.join(WEB, manifest_name)
    manifest = json.load(open(manifest_path))

    parts = []
    for build in manifest.get("builds", []):
        for p in build.get("parts", []):
            path = os.path.join(WEB, p["path"])
            if not os.path.exists(path):
                print("MISSING: %s (named by the manifest)" % p["path"])
                return 1
            parts.append((p["path"], int(p["offset"]), os.path.getsize(path)))

    if not parts:
        print("the manifest lists no parts at all")
        return 1

    # The partition table is one of the parts we ship, so the layout is read
    # from the same bytes the board will be given.
    table = None
    for path, off, _ in parts:
        if off == 0x8000:
            table = partitions(os.path.join(WEB, path))
    if table is None:
        # a single merged image carries the table inside it at 0x8000
        for path, off, size in parts:
            if off == 0 and size > 0x9000:
                blob = open(os.path.join(WEB, path), "rb").read()
                tmp = os.path.join(WEB, ".ptable.tmp")
                open(tmp, "wb").write(blob[0x8000:0x9000])
                table = partitions(tmp)
                os.remove(tmp)
    if not table:
        print("could not find a partition table in anything the manifest ships")
        return 1

    keep = [(l, o, s) for (l, o, s) in table if l in ("nvs", "ffat")]
    print("what the installer writes:")
    for path, off, size in sorted(parts, key=lambda p: p[1]):
        print("  0x%06X..0x%06X  %s" % (off, off + size, path))
    print("what must survive it:")
    for label, off, size in keep:
        print("  0x%06X..0x%06X  %s" % (off, off + size, label))

    bad = 0
    for label, poff, psize in keep:
        for path, off, size in parts:
            if off < poff + psize and poff < off + size:
                print("\nFAIL: %s (0x%06X..0x%06X) is written over by %s "
                      "(0x%06X..0x%06X)" % (label, poff, poff + psize, path,
                                            off, off + size))
                if label == "nvs":
                    print("      That is the save. Every update would destroy "
                          "the player's pet.")
                bad += 1

    # The name lies. In esp-web-tools' no-Improv path (ours), the Install button
    # is `new_install_prompt_erase ? ASK_ERASE : _startInstall(true)` -- so
    # FALSE means erase the whole chip without asking, and TRUE means show a
    # checkbox that defaults to not erasing. Setting it false to "stop it
    # erasing" is what destroyed two real saves.
    if not manifest.get("new_install_prompt_erase"):
        print("\nFAIL: new_install_prompt_erase is false, which in the "
              "no-Improv path means a SILENT full chip erase -- it must be "
              "true, which offers an unchecked 'Erase device' box instead")
        bad += 1

    # The page shows these two straight from the manifest, so they must be right.
    root = os.path.join(WEB, "..")
    ino = open(os.path.join(root, "TamaPoke.ino"), encoding="utf-8").read()
    fw = re.search(r'#define FW_VERSION "([^"]+)"', ino).group(1)
    if manifest.get("version") != fw:
        print("\nFAIL: the manifest says %s, the firmware says %s" % (manifest.get("version"), fw))
        bad += 1
    dex = int(re.search(r"#define DEX_COUNT (\d+)", open(os.path.join(root, "dex.h"), encoding="utf-8").read()).group(1))
    if manifest.get("dex_count") != dex:
        print("\nFAIL: the manifest says %s Pokemon, dex.h says %d" % (manifest.get("dex_count"), dex))
        bad += 1
    print("\n%s" % ("FAILURES" if bad else "the save is out of the blast radius"))
    return 1 if bad else 0


def check_regional_packs(web):
    """Any one region must work on its own, with the same national thumbnails."""
    shared = None
    for region, lo, hi, _ in REGIONS:
        path = web / f"sprites-{region.lower()}.pak"
        with path.open("rb") as pack:
            magic, count = struct.unpack("<4sH", pack.read(6))
            if magic != b"TPAK":
                raise ValueError(f"Bad header in {path.name}")
            entries = {}
            for _ in range(count):
                name = pack.read(pack.read(1)[0]).decode("ascii")
                size, = struct.unpack("<I", pack.read(4))
                if name in entries or not size:
                    raise ValueError(f"Duplicate or empty {name} in {path.name}")
                entries[name] = size
            required = {f"mons/p{d:03}.bin" for d in range(lo, hi + 1)} | {"mons/thumbs.bin"}
            required.update(f"mons/ps{d:03}.bin" for d in range(lo, hi + 1))
            if required != entries.keys():
                raise ValueError(f"Check species range and thumbnails in {path.name}")
            if pack.tell() + sum(entries.values()) != path.stat().st_size:
                raise ValueError(f"Incorrect length for {path.name}")
            for name, size in entries.items():
                if name == "mons/thumbs.bin":
                    data = pack.read(size)
                    if data[:6] != struct.pack("<4sH", b"TPTH", len(DEX)) or (shared and data != shared):
                        raise ValueError(f"Inconsistent thumbnails in {path.name}")
                    shared = data
                else:
                    if size < 7 or pack.read(4) != b"TPK2":
                        raise ValueError(f"Invalid {name} in {path.name}")
                    pack.seek(size - 4, 1)
    print(f"Verified {len(DEX)} species and shared thumbnails in {len(REGIONS)} regions")


def check_assets():
    """Follow static and lazy module imports, including the ESP32-S3 flash stub."""
    web = Path(WEB).resolve()
    page = (web / "index.html").read_text(encoding="utf-8")
    scripts = re.findall(r'<script\b[^>]*\bsrc="([^"]+)"', page)
    button = next((s for s in scripts if re.fullmatch(
        r"vendor/esp-web-tools@\d+\.\d+\.\d+/install-button\.js", s)), None)
    if not button:
        raise ValueError("Expected a local, versioned ESP Web Tools installer")
    digest = hashlib.sha384((web / button).read_bytes()).digest()
    integrity = "sha384-" + base64.b64encode(digest).decode()
    if not re.search(r'<script[^>]+src="' + re.escape(button) + r'"[^>]+integrity="' +
                     re.escape(integrity) + r'"', page):
        raise ValueError("Installer script integrity mismatch")
    pending = [web / src for src in scripts]
    visited = set()
    while pending:
        path = pending.pop().resolve()
        if path in visited:
            continue
        if web not in path.parents or not path.is_file():
            raise ValueError(f"Missing or external installer script: {path.name}")
        visited.add(path)
        code = path.read_text(encoding="utf-8")
        for dep in re.findall(r"""(?:\bfrom\s*|\bimport\s*\(?\s*)["']([^"']+\.js)["']""", code):
            pending.append(path.parent / dep)
    regions = set(re.findall(r'data-region="([a-z]+)"', page))
    if not regions or {f"sprites-{r}.pak" for r in regions} != {p.name for p in web.glob("sprites-*.pak")}:
        raise ValueError("The installer buttons and bundled sprite packs differ")
    for region in regions:
        with (web / f"sprites-{region}.pak").open("rb") as pack:
            if pack.read(4) != b"TPAK":
                raise ValueError(f"Invalid sprite pack: {region}")
    check_regional_packs(web)
    print(f"Local installer assets verified: {len(visited)} scripts and {len(regions)} packs")


if __name__ == "__main__":
    check_assets()
    subprocess.run([sys.executable, os.path.join(ROOT, "tools", "check_send_sd.py")], check=True)
    for suite in ("check_guide.mjs", "check_savefile.mjs", "check_transfer.mjs", "check_wifi.mjs"):
        subprocess.run(["node", os.path.join(ROOT, "tools", suite)], check=True)
    # Check every board offered by the installer, even if a manifest is missing.
    sys.exit(1 if any(main(n) for n in ("manifest.json", "manifest-206.json")) else 0)
