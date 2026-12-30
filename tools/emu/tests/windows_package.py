"""Test the shipped executable from a different working directory."""
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
from zipfile import ZipFile


def verify_archive(z):
    if any(not name.isascii() for name in z.namelist()):
        raise RuntimeError("Use ASCII file and folder names in the Windows package")
    z.read("README.txt").decode("ascii")
    required = {"TamaPoke.exe", "SDL2.dll", "Play.bat", "README.txt",
                "mons/thumbs.bin", "mons/p1025.bin", "licenses/SDL2.txt"}
    missing = required.difference(z.namelist())
    if missing or any(".nvs" in name.lower() for name in z.namelist()):
        raise RuntimeError(f"Missing {missing} or found a personal save")
    for name in ("TamaPoke.exe", "SDL2.dll"):
        image = z.read(name)
        pe = struct.unpack_from("<I", image, 0x3C)[0]
        signature, machine = struct.unpack_from("<4sH", image, pe)
        magic = struct.unpack_from("<H", image, pe + 24)[0]
        if image[:2] != b"MZ" or signature != b"PE\0\0" or machine != 0x8664 or magic != 0x20B:
            raise RuntimeError(f"Expected an x64 Windows binary in {name}")
        if name == "TamaPoke.exe" and struct.unpack_from("<H", image, pe + 24 + 68)[0] != 2:
            raise RuntimeError("Link TamaPoke.exe with -mwindows for GUI startup")


def check_package(archive):
    with tempfile.TemporaryDirectory() as tmp:
        cwd = Path(tmp)
        # Exercise a Unicode install path without requiring a particular code page.
        game = cwd / "TamaPoke \ud55c\uae00"
        with ZipFile(archive) as z:
            verify_archive(z)
            z.extractall(game)

        def run(*args):
            cmd = [str(game / "TamaPoke.exe"), *args]
            if sys.platform != "win32":
                cmd.insert(0, os.environ.get("WINE", "wine"))
            driver = "windows" if sys.platform == "win32" else "dummy"
            env = dict(os.environ, SDL_VIDEODRIVER=driver, SDL_RENDER_DRIVER="software")
            # Keep the build toolchain off the DLL search path.
            if sys.platform == "win32":
                env = {k.upper(): v for k, v in env.items()}
                env["PATH"] = os.path.join(env["SYSTEMROOT"], "System32")
            subprocess.run(cmd, cwd=cwd, env=env, check=True, timeout=60)

        run("--shot", "galar", "--out", "default.ppm")
        run("--lang", "1", "--shot", "galar", "--out", "english.ppm")
        pixels = (cwd / "default.ppm").read_bytes()
        if pixels != (cwd / "english.ppm").read_bytes():
            raise RuntimeError("A new game must default to English")
        header = b"P6\n466 466\n255\n"
        if not pixels.startswith(header) or len(pixels) != len(header) + 466 * 466 * 3:
            raise RuntimeError("Incorrect framebuffer size")
        if len(set(pixels[len(header):])) < 8:
            raise RuntimeError("Empty framebuffer")
        save = game / "tamapoke.nvs"
        for args in [("--lang", "7"), ()]:
            run("--smoke-test", *args)
            # NVS records encode key size, key, value size and value.
            if b"\x04\0\0\0lang\x01\0\0\0\x07" not in save.read_bytes():
                raise RuntimeError("Selected language did not persist across launches")
        print("Windows package passed English default, sprite, display, save and reload checks")


if __name__ == "__main__":
    check_package(sys.argv[1])
