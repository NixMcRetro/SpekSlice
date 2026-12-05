#!/usr/bin/env python3
"""Generate original SpekSlice artwork with only Python's standard library.

The stylised spectrogram and highlighted time slice are drawn procedurally.
No inherited icons, fonts, external images, or other artwork are imported.
The artwork source is distributed under the project's inherited licence.
"""
import math
import struct
import sys
import zlib
from pathlib import Path

SIZE = 1024


def clamp(value):
    return min(1.0, max(0.0, value))


def rounded(x, y, left, top, right, bottom, radius):
    dx = max(left + radius - x, x - right + radius, 0.0)
    dy = max(top + radius - y, y - bottom + radius, 0.0)
    return clamp(0.5 + (radius - math.hypot(dx, dy)) * SIZE)


def blend(colour, target, amount):
    return tuple(a + (b - a) * amount for a, b in zip(colour, target))


def pixel(x, y):
    # A dark rounded tile, with a small clear margin around the icon.
    alpha = rounded(x, y, 0.09, 0.09, 0.91, 0.91, 0.185)
    if alpha == 0:
        return (0, 0, 0, 0)
    colour = blend((28, 37, 55), (12, 16, 31), y)
    # Subtle plot panel and frame.
    panel = rounded(x, y, 0.205, 0.245, 0.795, 0.755, 0.055)
    colour = blend(colour, (68, 82, 108), panel)
    inner = rounded(x, y, 0.216, 0.256, 0.784, 0.744, 0.044)
    colour = blend(colour, (19, 18, 38), inner)
    if inner:
        # Horizontal spectral bands: warm lower frequencies, purple above.
        bands = (
            (0.325, 0.016, (127, 83, 210), 0.70),
            (0.405, 0.021, (221, 66, 150), 1.20),
            (0.495, 0.030, (247, 108, 78), 0.10),
            (0.595, 0.028, (255, 178, 70), 2.40),
            (0.680, 0.023, (255, 220, 115), 0.50),
        )
        for centre, width, hue, phase in bands:
            # Slightly uneven intensity over time, not an actual audio result.
            level = 0.62 + 0.30 * math.sin(x * 23 + phase) ** 2
            extent = clamp(1.0 - abs(y - centre) / width)
            colour = blend(colour, hue, extent * level * inner)
        # A bright vertical slice, with a restrained contrasting edge.
        glow = rounded(x, y, 0.578, 0.274, 0.645, 0.726, 0.020)
        colour = blend(colour, (119, 218, 244), glow * 0.23)
        slice_mark = rounded(x, y, 0.605, 0.274, 0.622, 0.726, 0.008)
        colour = blend(colour, (213, 249, 255), slice_mark)
    return tuple(round(c) for c in colour) + (round(alpha * 255),)


def chunk(kind, data):
    return (struct.pack(">I", len(data)) + kind + data +
            struct.pack(">I", zlib.crc32(kind + data) & 0xffffffff))


def main():
    if len(sys.argv) != 2:
        raise SystemExit("Usage: make-icon.py NEW-PNG")
    output = Path(sys.argv[1])
    if output.exists():
        raise SystemExit("Refusing to replace an existing icon")
    rows = bytearray()
    for row in range(SIZE):
        rows.append(0)  # PNG filter: none
        y = (row + 0.5) / SIZE
        for col in range(SIZE):
            rows.extend(pixel((col + 0.5) / SIZE, y))
    with output.open("xb") as handle:
        handle.write(b"\x89PNG\r\n\x1a\n")
        handle.write(chunk(b"IHDR", struct.pack(">IIBBBBB", SIZE, SIZE, 8, 6, 0, 0, 0)))
        handle.write(chunk(b"IDAT", zlib.compress(rows, 9)))
        handle.write(chunk(b"IEND", b""))


if __name__ == "__main__":
    main()
