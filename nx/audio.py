"""Stage the supplied Russian KDD sound bank and map its INI keys to DROD 5."""
from pathlib import Path
import configparser
import shutil
import sys


def stage(legacy, dest):
    src = configparser.ConfigParser(interpolation=None)
    src.optionxform = str
    with (legacy / "drod.ini").open(encoding="cp1251") as f:
        src.read_file(f)
    files = {p.name.casefold(): p for p in (legacy / "Sounds").glob("*.ogg")}
    waves = {"OrbHitMimic": "OrbHitQuiet"}
    for key in ("Clear", "Die", "Oof", "Scared"):
        waves[key] = "Beethro" + key
    selected = {}
    lines = ["[Waves]"]
    for key, value in src["Waves"].items():
        paths = [files[name.strip().casefold()] for name in value.split(";") if name.strip()]
        selected.update((p.name, p) for p in paths)
        lines.append(waves.get(key, key) + "=" + ";".join(p.name for p in paths))
    # DROD 5 separates actions that shared a clip in KDD.
    for key, original in (("Run", "Walk"), ("SwingLow", "Swing"), ("SoftSwing", "Swing")):
        clips = next(line.split("=", 1)[1] for line in lines if line.startswith(original + "="))
        lines.append(key + "=" + clips)
    lines.append("[Songs]")
    songs = src["Songs"]
    for key in ("Intro", "Credits", "Exit", "WinGame"):
        lines.append(key + "_KDD=" + songs[key])
    for n, style in enumerate(("Foundation", "Deep Spaces", "Iceworks"), 1):
        for mood in ("Ambient", "Attack", "Puzzle", "Exit"):
            key = f"WinLevel{n}" if mood == "Exit" else f"Game{n}{mood}"
            lines.append(style + mood + "=" + songs[key])
    out = dest / "Sounds"
    out.mkdir(parents=True, exist_ok=True)
    for name, path in selected.items():
        shutil.copyfile(path, out / name)
    (dest / "KDD-audio.ini").write_bytes(("\n".join(lines) + "\n").encode("utf-8"))
    print(f"KDD audio: {len(selected)} sound files, {len(lines)-2} mappings")


if __name__ == "__main__":
    stage(Path(sys.argv[1]), Path(sys.argv[2]))
