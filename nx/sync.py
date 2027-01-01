from pathlib import Path
import shutil
for src in Path(".").rglob("*"):
    if not src.is_file(): continue
    dst=Path("../src")/src
    if not dst.exists() or dst.read_bytes()!=src.read_bytes():
        dst.parent.mkdir(exist_ok=True,parents=True)
        shutil.copyfile(src,dst)
