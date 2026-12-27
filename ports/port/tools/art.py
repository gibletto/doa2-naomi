"""The port's icon and logo, made at build time from port/data/art (Tecmo's: NOTICE.md); from CvS2's port.

usage: art.py KIND OUT

KIND             OUT
win-ico          the Windows icon: 16, 24, 32, 48 and 64 as bitmaps, 256 as a PNG; the small ones of the face alone
png256           the icon as a 256x256 PNG, for the Linux package
c-logo           the logo, 112 high, as a C header for the front end's own screens (port/sdl/front_art.c)
"""
import os
import struct
import sys
import zlib

ART = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'data', 'art')
FACE = (196, 36, 312)                   # x, y and side of the face in doa2_icon.png
FACE_MOST = 32                          # the largest size with it


def png_read(path):
    """an 8-bit RGB or RGBA PNG's width, height and rows of (R, G, B, A), the colours times A"""
    d = open(path, 'rb').read()
    i, idat = 8, b''
    while i < len(d):
        n, t = struct.unpack_from('>I4s', d, i)
        if t == b'IHDR':
            w, h, depth, kind, _, _, lace = struct.unpack_from('>IIBBBBB', d, i + 8)
            assert depth == 8 and kind in (2, 6) and not lace, path
        elif t == b'IDAT':
            idat += d[i + 8:i + 8 + n]
        i += 12 + n
    n = 4 if kind == 6 else 3
    raw, stride, rows = zlib.decompress(idat), w * n, []
    prev = bytearray(stride)
    for y in range(h):
        f, line = raw[y * (stride + 1)], bytearray(raw[y * (stride + 1) + 1:(y + 1) * (stride + 1)])
        for x in range(stride):
            a = line[x - n] if x >= n else 0
            b = prev[x]
            c = prev[x - n] if x >= n else 0
            if f == 1:
                line[x] = (line[x] + a) & 255
            elif f == 2:
                line[x] = (line[x] + b) & 255
            elif f == 3:
                line[x] = (line[x] + (a + b) // 2) & 255
            elif f == 4:
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                line[x] = (line[x] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        prev = line
        row = []
        for x in range(0, stride, n):
            r, g, b = line[x:x + 3]
            a = line[x + 3] if n == 4 else 255
            row.append((r * a / 255, g * a / 255, b * a / 255, float(a)))
        rows.append(row)
    return w, h, rows


def png_bytes(w, h, px):
    """px: w*h (R, G, B, A) tuples"""
    raw = bytearray()
    for y in range(h):
        raw.append(0)
        for p in px[y * w:(y + 1) * w]:
            raw += bytes(p)

    def chunk(t, b):
        return struct.pack('>I', len(b)) + t + b + struct.pack('>I', zlib.crc32(t + b) & 0xFFFFFFFF)
    return (b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0)) +
            chunk(b'IDAT', zlib.compress(bytes(raw), 9)) + chunk(b'IEND', b''))


def smaller(rows, nw, nh):
    """rows to nw by nh, each new pixel the mean of the old ones it covers; plain RGBA bytes"""
    def weights(n, nn):
        out, s = [], n / nn
        for i in range(nn):
            a, b, ws = i * s, (i + 1) * s, []
            for j in range(int(a), min(n, int(b) + 1)):
                c = min(b, j + 1) - max(a, j)
                if c > 0:
                    ws.append((j, c / s))
            out.append(ws)
        return out
    wx, wy = weights(len(rows[0]), nw), weights(len(rows), nh)
    across = [[tuple(sum(line[j][k] * c for j, c in ws) for k in range(4)) for ws in wx] for line in rows]
    out = []
    for ws in wy:
        for x in range(nw):
            r, g, b, a = (sum(across[j][x][k] * c for j, c in ws) for k in range(4))
            out.append((0, 0, 0, 0) if a <= 0 else
                       tuple(max(0, min(255, round(v * 255 / a))) for v in (r, g, b)) + (max(0, min(255, round(a))),))
    return out


def icon(rows, size):
    if size <= FACE_MOST:
        x, y, n = FACE
        rows = [line[x:x + n] for line in rows[y:y + n]]
    return smaller(rows, size, size)


def ico(out):
    sizes, images = (16, 24, 32, 48, 64, 256), []
    _, _, rows = png_read(os.path.join(ART, 'doa2_icon.png'))
    for s in sizes:
        px = icon(rows, s)
        if s == 256:
            images.append(png_bytes(s, s, px))
            continue
        # a bottom-up BGRA bitmap twice as high as the picture, for its AND mask (all clear: the alpha decides)
        bits = bytearray()
        for y in range(s - 1, -1, -1):
            for r, g, b, a in px[y * s:(y + 1) * s]:
                bits += bytes((b, g, r, a))
        mask = b'\0' * (((s + 31) // 32 * 4) * s)
        images.append(struct.pack('<IiiHHIIiiII', 40, s, s * 2, 1, 32, 0, len(bits) + len(mask), 0, 0, 0, 0) +
                      bytes(bits) + mask)
    head = struct.pack('<HHH', 0, 1, len(sizes))
    at = len(head) + 16 * len(sizes)
    for s, im in zip(sizes, images):
        head += struct.pack('<BBBBHHII', s % 256, s % 256, 0, 0, 1, 32, len(im), at)
        at += len(im)
    open(out, 'wb').write(head + b''.join(images))


def c_logo(out, h):
    """the logo h high as a C header: its size and RGBA bytes"""
    lw, lh, rows = png_read(os.path.join(ART, 'doa2_logo.png'))
    w = round(lw * h / lh)
    flat = [v for p in smaller(rows, w, h) for v in p]
    lines = ['/* the logo, %dx%d RGBA, made by port/tools/art.py c-logo from port/data/art/doa2_logo.png */' % (w, h),
             '#define FRONT_LOGO_W %d' % w, '#define FRONT_LOGO_H %d' % h,
             'static const unsigned char front_logo_rgba[] = {']
    for i in range(0, len(flat), 32):
        lines.append(','.join(str(v) for v in flat[i:i + 32]) + ',')
    lines.append('};')
    open(out, 'w', newline='\n').write('\n'.join(lines) + '\n')


def main():
    kind, out = sys.argv[1:3] if len(sys.argv) == 3 else (None, None)
    if kind == 'win-ico':
        ico(out)
    elif kind == 'png256':
        _, _, rows = png_read(os.path.join(ART, 'doa2_icon.png'))
        open(out, 'wb').write(png_bytes(256, 256, icon(rows, 256)))
    elif kind == 'c-logo':
        c_logo(out, 112)
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    main()
