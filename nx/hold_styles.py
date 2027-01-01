"""Build the optional style index for rooms imported before 0.9.27."""
import base64
from pathlib import Path
import sys
import xml.etree.ElementTree as ET
import zlib

# CDbRoom::SetProperty(P_Style) uses distinct 1.6 and 2.x mappings.
OLD = ("Foundation", "Deep Spaces", "Aboveground", "Swamp", "Iceworks",
       "Caldera", "City", "Greenhouse", "Fortress")
NEW = ("Foundation", "Deep Spaces", "Iceworks", "Swamp", "Forest",
       "Caldera", "City", "Greenhouse", "Fortress")


def styles(path):
    if path.stat().st_size > 16 * 1024**2:
        return
    data = path.read_bytes()
    if data.startswith(b"\x87"):
        data = bytes(x ^ 255 for x in data)
    decoder = zlib.decompressobj(47)
    xml = decoder.decompress(data, 32 * 1024**2)
    if not decoder.eof or b"<!DOCTYPE" in xml:
        return
    root = ET.fromstring(xml)
    holds = root.findall(".//Holds")
    if len(holds) != 1:
        return
    h = holds[0].attrib
    dates = int(h["GID_Created"]), int(h["LastUpdated"])
    levels = {x.attrib["LevelID"]: int(x.attrib["GID_LevelIndex"]) for x in root.iter("Levels")}
    names = NEW if int(root.get("Version", "160")) >= 200 else OLD
    for room in root.iter("Rooms"):
        r = room.attrib
        if "Style" in r:
            index = int(r["Style"])
            style = names[index-1] if 1 <= index <= 9 else names[0]
        else:
            style = base64.b64decode(r["StyleName"]).decode("utf-16le").rstrip("\0")
        if style and style.isprintable() and len(style.encode()) <= 200:
            yield (*dates, levels[r["LevelID"]], int(r["RoomX"]), int(r["RoomY"]) % 100), style


def build(folder):
    entries = {}
    for path in sorted(folder.glob("*.hold")):
        try:
            rows = list(styles(path))
        except (ValueError, KeyError, ET.ParseError, zlib.error, LookupError) as error:
            print(f"Skipping optional style index for {path.name}: {error}")
            continue
        for key, style in rows:
            if entries.setdefault(key, style) != style:
                entries[key] = None  # Never guess when two versions disagree.
    lines = [" ".join(map(str, key)) + "\t" + style + "\n"
             for key, style in sorted(entries.items()) if style]
    if lines:
        (folder / "styles.tsv").write_text("".join(lines), encoding="utf-8", newline="\n")
    print(f"Indexed {len(lines)} room styles")


if __name__ == "__main__":
    build(Path(sys.argv[1]))
