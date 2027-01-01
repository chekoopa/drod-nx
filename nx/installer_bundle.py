"""Prepare an offline Windows distribution candidate with source and notices."""
from hashlib import sha256
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import io
import re
import sys
import tarfile
import urllib.request

HERE = Path(__file__).resolve().parent
OUT = HERE/'out'


def collect(cache):
    cache.mkdir(parents=True,exist_ok=True)
    docs = {}
    manifest = (HERE/'notice_sources.txt').read_bytes()
    docs['sources.txt'] = manifest
    for row in manifest.decode('ascii').splitlines():
        name,checksum,url = row.split()
        path = cache/(name+'.txt')
        if not path.exists():
            with urllib.request.urlopen(url,timeout=30) as response:
                body = response.read()
        else:
            body = path.read_bytes()
        if sha256(body).hexdigest()!=checksum:
            raise ValueError(f'Check upstream revision for {name}')
        if not path.exists():
            path.write_bytes(body)
        if name == 'Nouveau':
            notices = []
            with tarfile.open(fileobj=io.BytesIO(body), mode='r:gz') as archive:
                for member in archive:
                    if member.isfile() and member.name.endswith(('.c', '.h')):
                        header = archive.extractfile(member).read().split(b'*/',1)[0]
                        if header.startswith(b'/*') and b'Copyright' in header:
                            notices.append(member.name.encode()+b'\n'+header+b'*/\n')
            if len(notices) != 5:
                raise ValueError('Check Nouveau notices')
            body = b'\n'.join(notices)
        if name == 'newlibPatch':
            added = b'\n'.join(line[1:] for line in body.splitlines() if line.startswith(b'+'))
            notices = [block for block in re.findall(rb'/\*.*?\*/', added, re.S)
                       if b'Copyright' in block]
            if len(notices) != 6:
                raise ValueError('Check newlib patch notices')
            body = b'\n\n'.join(dict.fromkeys(notices))+b'\n'
        if name == 'mpdecimal':
            body = body[:body.index(b'*/')+2]+b'\n'
        if name=='libjpeg-SIMD':
            body=body.split(b'; ===',1)[0]
        docs[name+('.html' if name=='Mesa20' else '.txt')] = body
    docs['Python.txt'] = (Path(sys.base_prefix)/'LICENSE.txt').read_bytes()
    docs['Tk.txt'] = (Path(sys.base_prefix)/'tcl/tk8.6/license.terms').read_bytes()
    docs['MinGW-runtime.txt'] = Path('C:/msys64/mingw64/share/licenses/crt/COPYING.MinGW-w64-runtime.txt').read_bytes()
    docs['INDEX.md'] = (HERE/'NOTICES.md').read_bytes()
    return docs


def create(source, cache, destination, binaries=OUT):
    from verify_installer import verify_installer
    verify_installer(binaries/'DROD-NX-Setup.exe')
    docs=collect(cache)
    with ZipFile(source) as z:
        tree={name:z.read(name) for name in z.namelist() if name!='SHA256SUMS'}
    if tree.get('licenses/DROD-NX-MIT.txt') != (HERE.parent/'LICENSE-MIT').read_bytes():
        raise ValueError('Rebuild the source snapshot with the current DROD-NX MIT notice')
    for name,data in tree.items():
        if name.startswith('licenses/'):
            docs[name[9:]]=data
    for name in ('nx/installer.py','nx/build_installer.ps1','nx/verify_installer.py','nx/SETUP.md',
                 'nx/installer_bundle.py','nx/notice_sources.txt','nx/NOTICES.md','nx/KDD-EN.md',
                 'nx/audio.py','nx/package.py','nx/hold_styles.py','desktop/prepare.cpp',
                 'desktop/styles.h','desktop/stage_help.py','desktop/ru.tsv'):
        tree[name]=(HERE.parent/name).read_bytes()
    tree['SHA256SUMS']=''.join(f'{sha256(data).hexdigest()}  {name}\n'
                               for name,data in sorted(tree.items())).encode()
    buf=io.BytesIO()
    with ZipFile(buf,'w',ZIP_DEFLATED) as z:
        for name,data in tree.items():
            z.writestr(name,data)
    with ZipFile(destination,'x',ZIP_DEFLATED) as z:
        z.write(binaries/'DROD-NX-Setup.exe','DROD-NX-Setup.exe')
        z.write(HERE/'SETUP.md','README.md')
        z.write(HERE/'KDD-EN.md','KDD-EN.md')
        z.writestr('Source.zip',buf.getvalue())
        for name,data in sorted(docs.items()):
            z.writestr('licenses/'+name,data)
    with ZipFile(destination) as z:
        if z.testzip():
            raise ValueError('Archive CRC mismatch')
    print(destination,len(docs),'notice files including indexes')


if __name__=='__main__':
    create(*(Path(arg) for arg in sys.argv[1:]))
