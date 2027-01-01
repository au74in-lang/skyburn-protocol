#!/usr/bin/env python3
"""Generate 16-bit PNG heightmaps for Skyburn Protocol planets.

Safe to run outside the Unreal editor:
    python3 Content/World/generate_heightmaps.py

Resolution 505 matches a 63x8+1 landscape. Values are little-endian 16-bit
grayscale. Mid grey (32768) is the landscape zero plane.
"""

from __future__ import annotations

import math
import os
import struct
import zlib

SIZE = 505
MID = 32768


def _hash(ix: int, iy: int, seed: int) -> float:
    n = (ix * 374761393 + iy * 668265263 + seed * 1274126177) & 0xFFFFFFFF
    n = (n ^ (n >> 13)) * 1274126177 & 0xFFFFFFFF
    return (n & 0xFFFFFF) / float(0xFFFFFF)


def _smooth(t: float) -> float:
    return t * t * (3.0 - 2.0 * t)


def value_noise(x: float, y: float, seed: int) -> float:
    x0 = math.floor(x)
    y0 = math.floor(y)
    fx = _smooth(x - x0)
    fy = _smooth(y - y0)
    v00 = _hash(int(x0), int(y0), seed)
    v10 = _hash(int(x0) + 1, int(y0), seed)
    v01 = _hash(int(x0), int(y0) + 1, seed)
    v11 = _hash(int(x0) + 1, int(y0) + 1, seed)
    a = v00 + (v10 - v00) * fx
    b = v01 + (v11 - v01) * fx
    return a + (b - a) * fy


def fbm(x: float, y: float, seed: int, octaves: int = 5) -> float:
    total = 0.0
    amp = 0.5
    freq = 1.0
    norm = 0.0
    for i in range(octaves):
        total += value_noise(x * freq, y * freq, seed + i * 19) * amp
        norm += amp
        amp *= 0.5
        freq *= 2.03
    return total / max(norm, 1e-6)


def clamp01(v: float) -> float:
    return 0.0 if v < 0.0 else 1.0 if v > 1.0 else v


def ashwake_height(u: float, v: float) -> float:
    # u,v in 0..1, north is +v
    nx = (u - 0.5) * 2.0
    ny = (v - 0.5) * 2.0
    hills = fbm(u * 4.2, v * 4.2, 11) * 0.18
    ridge = math.exp(-((ny - 0.72) ** 2) / 0.045) * 0.42
    west_shelf = math.exp(-((nx + 0.55) ** 2) / 0.05) * math.exp(-((ny - 0.08) ** 2) / 0.18) * 0.22
    east_shelf = math.exp(-((nx - 0.52) ** 2) / 0.05) * math.exp(-((ny - 0.05) ** 2) / 0.16) * 0.18
    bowl = -math.exp(-(nx * nx + (ny + 0.02) ** 2) / 0.22) * 0.10
    dock = math.exp(-((ny + 0.68) ** 2) / 0.03) * 0.06
    river_x = 0.04 * math.sin(ny * 4.0) + 0.02 * math.sin(ny * 9.0)
    river = math.exp(-((nx - river_x) ** 2) / 0.0045) * 0.16
    town = math.exp(-(((nx - 0.16) ** 2) / 0.04 + ((ny + 0.04) ** 2) / 0.03)) * 0.04
    h = 0.46 + hills + ridge + west_shelf + east_shelf + bowl + dock + town - river
    return clamp01(h)


def haven_height(u: float, v: float) -> float:
    nx = (u - 0.5) * 2.0
    ny = (v - 0.5) * 2.0
    pad = 0.50
    hills = fbm(u * 3.0, v * 3.0, 29) * 0.06
    rim = max(0.0, math.sqrt(nx * nx + ny * ny) - 0.72) * 0.25
    hangar = -math.exp(-(nx * nx + (ny + 0.55) ** 2) / 0.08) * 0.02
    return clamp01(pad + hills + rim + hangar)


def homestead_height(u: float, v: float) -> float:
    nx = (u - 0.5) * 2.0
    ny = (v - 0.5) * 2.0
    meadow = 0.48 + fbm(u * 3.4, v * 3.4, 47) * 0.08
    ridge = math.exp(-(((nx + 0.42) ** 2) / 0.05 + ((ny + 0.28) ** 2) / 0.04)) * 0.28
    shore = -math.exp(-(((nx - 0.38) ** 2) / 0.04 + ((ny - 0.16) ** 2) / 0.03)) * 0.05
    cove = -math.exp(-(((nx + 0.34) ** 2) / 0.035 + ((ny - 0.32) ** 2) / 0.03)) * 0.04
    return clamp01(meadow + ridge + shore + cove)


def write_png16(path: str, size: int, heights: list[int]) -> None:
    def chunk(tag: bytes, data: bytes) -> bytes:
        crc = zlib.crc32(tag + data) & 0xFFFFFFFF
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", crc)

    raw = bytearray()
    for y in range(size):
        raw.append(0)
        row = heights[y * size : (y + 1) * size]
        for sample in row:
            raw.extend(struct.pack(">H", sample))

    ihdr = struct.pack(">IIBBBBB", size, size, 16, 0, 0, 0, 0)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", zlib.compress(bytes(raw), 9)) + chunk(b"IEND", b"")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as handle:
        handle.write(png)


def write_r16(path: str, heights: list[int]) -> None:
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as handle:
        for sample in heights:
            handle.write(struct.pack("<H", sample))


def build(fn) -> list[int]:
    out: list[int] = []
    for y in range(SIZE):
        v = y / float(SIZE - 1)
        for x in range(SIZE):
            u = x / float(SIZE - 1)
            h = fn(u, v)
            out.append(int(max(0, min(65535, MID + (h - 0.5) * 52000.0))))
    return out


def main() -> None:
    root = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "Planets"))
    planets = {
        "Ashwake": ashwake_height,
        "Haven": haven_height,
        "Homestead": homestead_height,
    }
    for name, fn in planets.items():
        heights = build(fn)
        folder = os.path.join(root, name)
        write_png16(os.path.join(folder, f"HM_{name}.png"), SIZE, heights)
        write_r16(os.path.join(folder, f"HM_{name}.r16"), heights)
        print(f"Wrote {name} heightmap {SIZE}x{SIZE}")


if __name__ == "__main__":
    main()
