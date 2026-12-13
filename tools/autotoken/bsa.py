import struct, zlib, os
import lz4.frame
def scripts(path):
    """-> {lowername: bytes} for scripts/*.pex in a Skyrim LE/SE BSA (v104/v105)"""
    b = open(path, "rb").read()
    if b[:4] != b"BSA\0": return {}
    ver, foff, flags, fcnt, filecnt, tfn, tfln, ffl = struct.unpack_from("<8I", b, 4)
    if ver not in (104, 105): return {}
    comp_default = bool(flags & 4); embed = bool(flags & 0x100) and ver >= 104
    i = foff; folders = []
    for _ in range(fcnt):
        if ver == 105:
            h, c, _p, o = struct.unpack_from("<QIIQ", b, i); i += 24
        else:
            h, c, o = struct.unpack_from("<QII", b, i); i += 16
        folders.append(c)
    recs = []
    for c in folders:
        n = b[i]; dname = b[i+1:i+n].decode("latin1").lower(); i += 1 + n
        for _ in range(c):
            h, sz, off = struct.unpack_from("<QII", b, i); i += 16
            recs.append((dname, sz, off))
    names = []
    for _ in range(filecnt):
        j = b.index(b"\0", i); names.append(b[i:j].decode("latin1").lower()); i = j + 1
    out = {}
    for (d, sz, off), nm in zip(recs, names):
        if not (d.startswith("scripts") and nm.endswith(".pex")): continue
        comp = comp_default != bool(sz & 0x40000000); size = sz & 0x3FFFFFFF
        p = off; 
        if embed:
            n = b[p]; p += 1 + n; size -= 1 + n
        if comp:
            orig, = struct.unpack_from("<I", b, p); p += 4; raw = b[p:p+size-4]
            data = lz4.frame.decompress(raw) if ver == 105 else zlib.decompress(raw)
        else: data = b[p:p+size]
        out[nm[:-4]] = data
    return out
