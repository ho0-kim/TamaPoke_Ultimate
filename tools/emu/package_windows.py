"""Package only release inputs. Never copy a player's local microSD or saves."""
from pathlib import Path
import sys
import tempfile
import zipfile

EMU = Path(__file__).resolve().parent
ROOT = EMU.parent.parent
sys.path.insert(0, str(EMU.parent))
from check_installer import check_assets
from unpack_sd import unpack


def package(sdl):
    check_assets()
    output = ROOT / "build/TamaPoke-Ultimate-Windows.zip"
    with tempfile.TemporaryDirectory(dir=output.parent) as tmp:
        work = Path(tmp)
        mons = work / "mons"
        mons.mkdir()
        for pack in sorted((ROOT / "web").glob("sprites-*.pak")):
            unpack(pack, mons)
        archive = work / output.name
        with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as z:
            z.write(output.parent / "windows/TamaPoke.exe", "TamaPoke.exe")
            z.write(sdl / "bin/SDL2.dll", "SDL2.dll")
            z.write(sdl.parent / "LICENSE.txt", "licenses/SDL2.txt")
            for src, dst in (("Play.bat", "Play.bat"), ("windows-readme.txt", "README.txt")):
                text = (EMU / src).read_text(encoding="ascii")
                z.writestr(dst, text.replace("\n", "\r\n"))
            for name in ("LICENSE", "LICENSE-Precious", "LICENSE-Dragon-Detector", "CREDITS.md"):
                z.write(ROOT / name, name)
            for name in ("fredoka/OFL.txt", "pokeapi/LICENSE.md", "tz-lookup/LICENSE"):
                z.write(ROOT / "third_party" / name, "licenses/" + name)
            for path in sorted((ROOT / "third_party/fusion-pixel").rglob("*.txt")):
                z.write(path, "licenses/" + path.relative_to(ROOT / "third_party").as_posix())
            notice = (EMU / "font.cpp").read_text(encoding="utf-8").split("#include", 1)[0]
            z.writestr("licenses/Adafruit-GFX.txt", notice)
            for path in sorted(mons.glob("*.bin")):
                z.write(path, "mons/" + path.name)
        archive.replace(output)
    print(f"Built {output}")


if __name__ == "__main__":
    package(Path(sys.argv[1]))
