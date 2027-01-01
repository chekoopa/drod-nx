"""Verify the frozen Windows payload against its build inputs."""
from pathlib import Path, PureWindowsPath
import sys

from PyInstaller.archive.readers import CArchiveReader


def verify_installer(exe):
    root = Path(sys.base_prefix)
    archive = CArchiveReader(str(exe))
    expected = {'vcruntime140.dll', 'python%d%d.dll' % sys.version_info[:2]}
    checked = 0
    for member in archive.toc:
        name = PureWindowsPath(member).name.lower()
        if not name.endswith(('.dll', '.pyd')):
            continue
        if name.startswith(('api-ms-', 'ext-ms-')) or name == 'ucrtbase.dll':
            raise ValueError(f'Unexpected Windows system component: {member}')
        data = archive.extract(member)
        if not any(p.is_file() and p.read_bytes() == data
                   for p in (root/name, root/'DLLs'/name)):
            raise ValueError(f'Binary differs from installed CPython: {member}')
        expected.discard(name)
        checked += 1
    if expected:
        raise ValueError(f'Missing runtime components: {sorted(expected)}')
    for name in ('prepare.exe', 'drod.nro', 'drod-expanded.nro'):
        if archive.extract(name) != (exe.parent/name).read_bytes():
            raise ValueError(f'Stale installer payload: {name}')
    print(f'Verified {checked} CPython binaries, converter and both NRO')


if __name__ == '__main__':
    verify_installer(Path(sys.argv[1]))
