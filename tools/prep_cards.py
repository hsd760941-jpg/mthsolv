#!/usr/bin/env python3
"""Extract 6 384x216 PNG cards from MATH_CARDS_CG50.zip and quantize each
to <= 240 unique RGB565 colors so fxconv profile p8_rgb565 succeeds losslessly
with minimal visual drift."""

from collections import Counter
from pathlib import Path
import struct
import zipfile
import zlib

ZIP_PATH = Path(
    r"C:\Users\AG\.gemini\antigravity\brain\8af47351-d03e-4513-8034-451c5e679720"
    r"\.user_uploaded\media_1798399889790_888dbd14.zip"
)
OUT_DIR = Path(r"C:\Users\AG\.gemini\antigravity\scratch\mthsolv\assets-cg\cards")
EXPECTED = [
    "ch1_parent_funcs.png",
    "ch1_rules.png",
    "ch2_exp_log.png",
    "ch3_identities1.png",
    "ch3_identities2.png",
    "ch4_parabola.png",
]
MAX_COLORS = 240


def decode_rgb_png(data: bytes) -> tuple[int, int, list[tuple[int, int, int]]]:
    assert data[:8] == b"\x89PNG\r\n\x1a\n", "Not a PNG"
    i = 8
    idat = bytearray()
    w = h = 0
    bit_depth = color_type = 0
    while i < len(data):
        length = struct.unpack(">I", data[i : i + 4])[0]
        ctype = data[i + 4 : i + 8]
        chunk = data[i + 8 : i + 8 + length]
        i += 12 + length
        if ctype == b"IHDR":
            w, h, bit_depth, color_type = struct.unpack(">IIBB", chunk[:10])
        elif ctype == b"IDAT":
            idat.extend(chunk)
        elif ctype == b"IEND":
            break
    if bit_depth != 8 or color_type != 2:
        raise ValueError(f"Expected 8-bit RGB PNG, got depth={bit_depth} type={color_type}")

    raw = zlib.decompress(bytes(idat))
    stride = w * 3
    prev = bytearray(stride)
    pixels: list[tuple[int, int, int]] = []
    pos = 0
    for _ in range(h):
        flt = raw[pos]
        pos += 1
        row = bytearray(raw[pos : pos + stride])
        pos += stride
        if flt == 1:
            for x in range(3, stride):
                row[x] = (row[x] + row[x - 3]) & 0xFF
        elif flt == 2:
            for x in range(stride):
                row[x] = (row[x] + prev[x]) & 0xFF
        elif flt == 3:
            for x in range(stride):
                a = row[x - 3] if x >= 3 else 0
                b = prev[x]
                row[x] = (row[x] + ((a + b) >> 1)) & 0xFF
        elif flt == 4:
            for x in range(stride):
                a = row[x - 3] if x >= 3 else 0
                b = prev[x]
                c = prev[x - 3] if x >= 3 else 0
                pa = abs(b - c)
                pb = abs(a - c)
                pc = abs(a + b - 2 * c)
                pr = a if (pa <= pb and pa <= pc) else (b if pb <= pc else c)
                row[x] = (row[x] + pr) & 0xFF
        elif flt != 0:
            raise ValueError(f"Unsupported PNG filter {flt}")
        prev = row
        for x in range(0, stride, 3):
            pixels.append((row[x], row[x + 1], row[x + 2]))
    return w, h, pixels


def png_chunk(ctype: bytes, data: bytes) -> bytes:
    crc = zlib.crc32(ctype + data) & 0xFFFFFFFF
    return struct.pack(">I", len(data)) + ctype + data + struct.pack(">I", crc)


def encode_rgb_png(w: int, h: int, pixels: list[tuple[int, int, int]]) -> bytes:
    raw = bytearray()
    for y in range(h):
        raw.append(0)
        base = y * w
        for x in range(w):
            r, g, b = pixels[base + x]
            raw.append(r)
            raw.append(g)
            raw.append(b)
    ihdr = struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)
    idat = zlib.compress(bytes(raw), level=9)
    return b"\x89PNG\r\n\x1a\n" + png_chunk(b"IHDR", ihdr) + png_chunk(b"IDAT", idat) + png_chunk(b"IEND", b"")


def to_rgb565_key(rgb: tuple[int, int, int]) -> int:
    r, g, b = rgb
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


def rgb565_to_rgb888(k: int) -> tuple[int, int, int]:
    r5 = (k >> 11) & 0x1F
    g6 = (k >> 5) & 0x3F
    b5 = k & 0x1F
    return ((r5 << 3) | (r5 >> 2), (g6 << 2) | (g6 >> 4), (b5 << 3) | (b5 >> 2))


def quantize_rgb565(pixels: list[tuple[int, int, int]], max_colors: int) -> tuple[list[tuple[int, int, int]], int]:
    counts: Counter[int] = Counter()
    keys = [to_rgb565_key(p) for p in pixels]
    counts.update(keys)

    if len(counts) <= max_colors:
        palette_keys = list(counts.keys())
    else:
        palette_keys = [k for k, _ in counts.most_common(max_colors)]

    palette_rgb = [rgb565_to_rgb888(k) for k in palette_keys]
    mapping: dict[int, tuple[int, int, int]] = {
        k: rgb for k, rgb in zip(palette_keys, palette_rgb)
    }

    out: list[tuple[int, int, int]] = []
    for k in keys:
        mapped = mapping.get(k)
        if mapped is None:
            r, g, b = rgb565_to_rgb888(k)
            best_rgb = palette_rgb[0]
            best_d = 1 << 30
            for pr, pg, pb in palette_rgb:
                dr = r - pr
                dg = g - pg
                db = b - pb
                # Weighted RGB distance favors perceptual luminance accuracy
                d = 2 * dr * dr + 4 * dg * dg + db * db
                if d < best_d:
                    best_d = d
                    best_rgb = (pr, pg, pb)
            mapping[k] = best_rgb
            mapped = best_rgb
        out.append(mapped)

    uniq565 = len({to_rgb565_key(p) for p in out})
    return out, uniq565


def main() -> int:
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(ZIP_PATH, "r") as zf:
        names = set(zf.namelist())
        for fname in EXPECTED:
            if fname not in names:
                raise FileNotFoundError(f"Missing {fname} in {ZIP_PATH}")
            w, h, pixels = decode_rgb_png(zf.read(fname))
            orig565 = len({to_rgb565_key(p) for p in pixels})
            q_pixels, new565 = quantize_rgb565(pixels, MAX_COLORS)
            out_bytes = encode_rgb_png(w, h, q_pixels)
            out_path = OUT_DIR / fname
            out_path.write_bytes(out_bytes)
            print(f"{fname}: {w}x{h} rgb565 {orig565} -> {new565} ({len(out_bytes)} bytes)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
