"""Crea i due ZIP Windows x64 dai binari Release già provati da CTest."""

import hashlib
import re
import shutil
import zipfile
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
STAGE = ROOT / "build/stage/Release"
OUTPUT = ROOT / "build/release"


def package(name, entries):
    dest = OUTPUT / name
    with zipfile.ZipFile(dest, "w", compression=zipfile.ZIP_DEFLATED) as archive:
        for path, source in sorted(entries.items()):
            if not source.is_file() or source.stat().st_size == 0:
                raise ValueError(f"File mancante o vuoto: {source}")
            archive.write(source, path)
    with zipfile.ZipFile(dest) as archive:
        if sorted(archive.namelist()) != sorted(entries) or archive.testzip() is not None:
            raise ValueError(f"Archivio non valido: {name}")
        for path, source in entries.items():
            if archive.read(path) != source.read_bytes():
                raise ValueError(f"Contenuto diverso dalla build: {path}")
    return f"{hashlib.sha256(dest.read_bytes()).hexdigest()}  {name}\n"


def main():
    version = (STAGE / "VERSION.txt").read_text().strip()
    if not re.fullmatch(r"\d+\.\d+\.\d+", version):
        raise ValueError("Versione CMake non valida")
    OUTPUT.mkdir(parents=True, exist_ok=True)
    common = {
        "VERSION.txt": STAGE / "VERSION.txt",
        "LICENSE": ROOT / "LICENSE",
        "licenses/AGPL-3.0.txt": ROOT / "licenses/AGPL-3.0.txt",
        "licenses/JUCE.md": ROOT / "build/_deps/juce-src/LICENSE.md",
        "LEGGIMI.md": ROOT / "docs/inizia.md",
        "live.md": ROOT / "docs/live.md",
        "scena-3d.md": ROOT / "docs/scena-3d.md",
        "parametri.md": ROOT / "docs/parametri.md",
        "prodotto.md": ROOT / "docs/prodotto.md",
    }
    vst2 = {path: STAGE / "VST2" / path for path in (
        "Parallax.dll", "LICENSE-Xaymar.txt", "Voicemeeter/README.md",
        "Voicemeeter/Parallax-B1.txt", "Voicemeeter/Parallax-B2.txt",
        "Voicemeeter/XT/Parallax-B1.txt", "Voicemeeter/XT/Parallax-B2.txt",
    )}
    full = {**common, **{f"VST2/{k}": v for k, v in vst2.items()}}
    for path in ("Standalone/Parallax.exe", "Mic/ParallaxMic.exe",
                 "Mic/ParallaxRemoveMic.exe", "Mic/microfono.md"):
        full[path] = STAGE / path
    bundle = STAGE / "VST3/Parallax.vst3"
    for file in bundle.rglob("*"):
        if file.is_file():
            full[file.relative_to(STAGE).as_posix()] = file
    if "VST3/Parallax.vst3/Contents/x86_64-win/Parallax.vst3" not in full:
        raise ValueError("Modulo VST3 x64 assente")

    hashes = package(f"Parallax-{version}-Windows-x64.zip", full)
    hashes += package(f"Parallax-{version}-Voicemeeter-x64.zip", {**common, **vst2})
    (OUTPUT / "SHA256SUMS.txt").write_bytes(hashes.encode("ascii"))
    shutil.copyfile(ROOT / "CHANGELOG.md", OUTPUT / "CHANGELOG.md")
    print(hashes, end="")


if __name__ == "__main__":
    main()
