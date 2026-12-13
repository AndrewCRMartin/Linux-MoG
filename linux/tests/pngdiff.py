"""Number of pixels that differ between two PNG pictures of the same size
(8-bit RGB or RGBA, as cairo and GTK write them), with no libraries.
    python3 pngdiff.py a.png b.png
"""
import struct, sys, zlib


def pixels(path):
    d = open(path, 'rb').read()
    assert d[:8] == b'\x89PNG\r\n\x1a\n', path
    i, idat = 8, b''
    while i < len(d):
        n, t = struct.unpack('>I4s', d[i:i+8])
        if t == b'IHDR':
            w, h, depth, ctype = struct.unpack('>IIBB', d[i+8:i+18])
        if t == b'IDAT':
            idat += d[i+8:i+8+n]
        i += n + 12
    bpp = {2: 3, 6: 4}[ctype]
    raw, stride, prev, rows = zlib.decompress(idat), w * bpp, None, []
    for y in range(h):
        f = raw[y * (stride + 1)]
        line = bytearray(raw[y * (stride + 1) + 1:(y + 1) * (stride + 1)])
        for x in range(stride):
            a = line[x - bpp] if x >= bpp else 0
            b = prev[x] if prev else 0
            c = prev[x - bpp] if prev and x >= bpp else 0
            if f == 1:
                line[x] = (line[x] + a) & 255
            elif f == 2:
                line[x] = (line[x] + b) & 255
            elif f == 3:
                line[x] = (line[x] + (a + b) // 2) & 255
            elif f == 4:
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                line[x] = (line[x] + (a if pa <= pb and pa <= pc
                                      else b if pb <= pc else c)) & 255
        rows.append([bytes(line[x:x+3]) for x in range(0, stride, bpp)])
        prev = line
    return w, h, rows


(w1, h1, a), (w2, h2, b) = pixels(sys.argv[1]), pixels(sys.argv[2])
if (w1, h1) != (w2, h2):
    print(w1 * h1)
else:
    print(sum(p != q for ra, rb in zip(a, b) for p, q in zip(ra, rb)))
