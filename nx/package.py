"""Package freshly prepared Switch trees and verify the completed ZIP."""
from pathlib import Path
import sys
import tempfile
import zipfile
import struct
import zlib

from verify import verify


def package(root, apps):
    output = root.with_name(root.name + ".zip")
    if output.exists():
        raise FileExistsError(output)
    files = []
    versions = set()
    for app in apps:
        folder = root / "switch" / app
        version = verify(folder / (app + ".nro"), app)
        if tuple(map(int, version.split("."))) < (0, 9, 30):
            raise ValueError("This package layout requires DROD-NX 0.9.30 or later")
        versions.add(version)
        if (folder / "Data/classic.flag").exists() != (app == "drod"):
            raise ValueError(f"Incorrect classic.flag for {app}")
        if {p.name for p in folder.iterdir()} != {"Data", app + ".nro"}:
            raise ValueError(f"Unexpected installation contents in {app}")
        data = folder / "Data"
        seed = data / "Initial"
        names = ("data.dat", "hold.dat", "text.dat")
        if {p.name for p in seed.iterdir()} != set(names):
            raise ValueError(f"Unexpected seed contents in {app}")
        if any(p.name.casefold() in {"ru.tsv", "ru-tss.tsv"} for p in data.iterdir()):
            raise ValueError("Data/ru.tsv and Data/ru-tss.tsv are reserved for user translations")
        for name in ("Data/drod5_0.dat", "Data/Fonts/times.ttf", "Data/ru.example.tsv"):
            if not (folder / name).stat().st_size:
                raise ValueError(f"Empty {app}/{name}")
        manifest = bytearray(b"NXI1" + struct.pack("<I", app == "drod-expanded"))
        for name in names:
            path = seed / name
            if not path.stat().st_size:
                raise ValueError(f"Empty {path}")
            crc = 0
            with path.open("rb") as source:
                for block in iter(lambda: source.read(65536), b""):
                    crc = zlib.crc32(block, crc)
            manifest.extend(struct.pack("<II", path.stat().st_size, crc))
        (data / "Initial.crc").write_bytes(manifest)
        files.extend(sorted(p for p in folder.rglob("*") if p.is_file()))
    if len(versions) != 1:
        raise ValueError("Classic and Expanded must have the same version")
    # Create the file directly in the destination directory. A rename from
    # a private temporary directory can retain its restrictive Windows ACL.
    with tempfile.NamedTemporaryFile(dir=root.parent, delete=False) as tmp:
        archive = Path(tmp.name)
    try:
        with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED, compresslevel=2) as z:
            for path in files:
                z.write(path, path.relative_to(root).as_posix())
        with zipfile.ZipFile(archive) as z:
            bad = z.testzip()
            if bad is not None:
                raise ValueError(f"Bad ZIP entry {bad}")
        archive.rename(output)
    finally:
        archive.unlink(missing_ok=True)
    print(f"Verified {len(files)} files for {versions.pop()}")
    print(output)


if __name__ == "__main__":
    package(Path(sys.argv[1]), sys.argv[2:])
