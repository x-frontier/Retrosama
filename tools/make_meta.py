#!/usr/bin/env python3
"""Generate Wii U Menu icon/splash PNGs with only the Python stdlib.

The GitHub connector snapshot push is UTF-8 only, so the PNGs are
generated in CI instead of being committed as binaries.
"""
import os, struct, zlib

def png(path, w, h, pixel):
    rows = b""
    for y in range(h):
        rows += b"\x00" + b"".join(bytes(pixel(x, y)) for x in range(w))
    def chunk(tag, data):
        c = struct.pack(">I", len(data)) + tag + data
        return c + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)
    data = (b"\x89PNG\r\n\x1a\n"
            + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(rows, 9))
            + chunk(b"IEND", b""))
    with open(path, "wb") as f:
        f.write(data)

def art(w, h):
    def pixel(x, y):
        # deep purple rift sky, grid, sunset stripes, glowing portal ring
        r, g, b = 26, 16, 51
        if x % 64 == 0 or y % 64 == 0:
            r, g, b = 58, 36, 102
        cx, cy = w // 2, h // 2
        d2 = (x - cx) ** 2 + (y - cy) ** 2
        ring = (min(w, h) // 4) ** 2
        if abs(d2 - ring) < ring * 0.08:
            return (90, 230, 255)
        if d2 < ring * 0.55:
            return (40, 30, 110)
        stripe = (y - (cy + min(w, h) // 4)) // max(8, h // 36)
        if 0 <= stripe < 3 and abs(x - cx) < w // 5:
            return [(239, 71, 111), (255, 159, 28), (255, 209, 102)][stripe]
        if (x * 374761393 + y * 668265263) % 997 < 2:
            return (255, 255, 255)
        return (r, g, b)
    return pixel

base = os.path.join(os.path.dirname(__file__), "..", "meta")
os.makedirs(base, exist_ok=True)
png(os.path.join(base, "icon.png"), 128, 128, art(128, 128))
png(os.path.join(base, "splash-tv.png"), 1280, 720, art(1280, 720))
png(os.path.join(base, "splash-drc.png"), 854, 480, art(854, 480))
print("meta PNGs generated")
