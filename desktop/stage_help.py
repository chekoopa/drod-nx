"""Stage the player's English and Russian KDD manuals, when available."""
from pathlib import Path
import re
import shutil
import sys


def stage_help(legacy, data):
    for code in ('1', '3'):
        stage_manual(legacy / 'Help' / code, data / 'Help' / code)


def stage_manual(source, target):
    if not (source / 'contents.html').is_file():
        return
    target.mkdir(parents=True, exist_ok=True)
    for page in source.glob('*.html'):
        content = page.read_bytes()
        if page.name == 'creditsKDD.html':
            # The 5.2 reader parses XML. KDD 2.0 left breaks and two credits open.
            content = content.replace(b'<br>', b'<br />')
            content = re.sub(rb'(<b>(?:Erik Hermansen|Mike Rimer))[ \t]*(?=\r?\n\r?\n<p>)',
                             rb'\1</b></p>', content)
        (target / page.name).write_bytes(content)
    if (source / 'images').is_dir():
        shutil.copytree(source / 'images', target / 'images', dirs_exist_ok=True)


if __name__ == '__main__':
    stage_help(Path(sys.argv[1]), Path(sys.argv[2]))
