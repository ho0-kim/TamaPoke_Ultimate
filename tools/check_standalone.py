#!/usr/bin/env python3
"""Exercise only files in the Git index, with no sibling checkout or build directory."""
import argparse
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def check(folder, firmware):
    def run(*args):
        print("+", *args, flush=True)
        subprocess.run(args, cwd=folder, check=True)

    run("g++", "-std=c++17", "-Werror=missing-field-initializers", "-fsyntax-only",
        "-x", "c++", "-include", "dex.h", "/dev/null")
    run(sys.executable, "tools/gen_net_page.py", "--check")
    for generator in ("guide", "backs", "dex", "field_guide", "species_names", "move_names", "evolutions", "cjk"):
        run(sys.executable, f"tools/gen_{generator}.py", "--check")
    for generator in ("moves", "habitats"):
        header = folder / f"{generator}.h"
        expected = header.read_bytes()
        run(sys.executable, f"tools/gen_{generator}.py")
        if header.read_bytes() != expected:
            raise SystemExit(f"Regenerate {header.name}")
    cities = folder / "weather_places.h"
    expected = cities.read_bytes()
    run(sys.executable, "tools/gen_weather_places.py")
    if cities.read_bytes() != expected:
        raise SystemExit("Regenerate weather_places.h")
    # Time-zone schedules vary with the host tzdb. Do not swap them into a release build.
    zones = folder / "timezone_data.h"
    expected = zones.read_bytes()
    run(sys.executable, "tools/gen_timezones.py")
    if zones.read_bytes() != expected:
        print("Time-zone schedules differ. Check the host tzdb version.")
        zones.write_bytes(expected)
    run(sys.executable, "tools/check_installer.py")
    run(sys.executable, "tools/unpack_sd.py")
    run(sys.executable, "tools/pack_habitats.py", "--check")
    run(sys.executable, "tools/pack_shinies.py", "--check")
    run(sys.executable, "tools/pack_restored.py", "--check")
    run(sys.executable, "tools/gen_gym_portraits.py", "--check")
    run("bash", "tools/emu/build.sh")
    run("tools/emu/tamapoke-emu", "--shot", "gallery", "--out", "gallery.ppm")
    if firmware:
        for board in ("175", "206"):
            run("bash", "tools/build_web.sh", board)
        run(sys.executable, "tools/check_installer.py")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--firmware", action="store_true", help="also compile both ESP32 targets")
    args = parser.parse_args()
    subprocess.run([sys.executable, "tools/check_public.py"], cwd=ROOT, check=True)
    with tempfile.TemporaryDirectory(prefix="tamapoke-") as tmp:
        project = Path(tmp).resolve() / "project"
        project.mkdir()
        subprocess.run(["git", "checkout-index", "--all", f"--prefix={project}/"],
                       cwd=ROOT, check=True)
        check(project, args.firmware)
    print("Standalone checks passed")
