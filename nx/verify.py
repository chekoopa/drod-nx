"""Check libnx NRO segment boundaries and embedded hbmenu metadata."""
from pathlib import Path
from struct import unpack_from
import sys

def verify(path, app="drod", *, check_icon=False):
    b = Path(path).read_bytes()
    def require(ok, label):
        if not ok:
            raise ValueError(f"Bad NRO {label}")
    require(b[16:20] == b"NRO0", "signature")
    mod = unpack_from("<I",b,4)[0]
    require(b[mod:mod+4] == b"MOD0", "module header")
    size = unpack_from("<I",b,24)[0]
    end = 0
    for i in range(3):
        start, length = unpack_from("<II",b,32+i*8)
        require(start == end and length > 0 and length%4096 == 0, f"segment {i}")
        end = start+length
    require(end == size and b[size:size+4] == b"ASET","asset offset")
    icon, ilen, nacp, nlen = unpack_from("<4Q", b,size+8)
    require(icon >= 56 and icon+ilen <= nacp and b[size+icon:size+icon+2] == b"\xff\xd8","icon")
    require(nlen == 16384 and size+nacp+nlen <= len(b),"NACP bounds")
    if check_icon:
        expected = Path(__file__).with_name(app + ".jpg").read_bytes()
        require(b[size+icon:size+icon+ilen] == expected, "hbmenu icon for " + app)
    title = {"drod": b"DROD", "drod-expanded": b"DROD Expanded"}[app]
    require(b[size+nacp:].startswith(title + b"\0"), "hbmenu entry")
    require(f"sdmc:/switch/{app}/{app}.nro".encode("utf-16le") in b[:size], "SD directory")
    print(f"Verified {path}, {len(b)} bytes, MOD0, NRO0, ASET and NACP")
    offset = size + nacp + 0x3060
    version = b[offset:offset+16].split(b"\0", 1)[0].decode("ascii")
    require(version, "empty display version")
    return version

if __name__ == "__main__":
    verify(*sys.argv[1:], check_icon=True)
