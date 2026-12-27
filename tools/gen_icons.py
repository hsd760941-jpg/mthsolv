#!/usr/bin/env python3
"""Generate 92x64 dark navy/teal MTHSOLV icons (parabola + sigma motif)."""

from pathlib import Path
import struct
import zlib

OUT_DIR = Path(r"C:\Users\AG\.gemini\antigravity\scratch\mthsolv\assets-cg")
W, H = 92, 64

FONT_5X7 = {
    "M": ["10001", "11011", "10101", "10101", "10001", "10001", "10001"],
    "T": ["11111", "00100", "00100", "00100", "00100", "00100", "00100"],
    "H": ["10001", "10001", "10001", "11111", "10001", "10001", "10001"],
    "S": ["01111", "10000", "10000", "01110", "00001", "00001", "11110"],
    "O": ["01110", "10001", "10001", "10001", "10001", "10001", "01110"],
    "L": ["10000", "10000", "10000", "10000", "10000", "10000", "11111"],
    "V": ["10001", "10001", "10001", "10001", "10001", "01010", "00100"],
}

SIGMA = [
    "11111111111",
    "11111111111",
    "01100000011",
    "00110000000",
    "00011000000",
    "00001100000",
    "00000110000",
    "00001100000",
    "00011000000",
    "00110000000",
    "01100000011",
    "11111111111",
    "11111111111",
]


def png_chunk(ctype: bytes, data: bytes) -> bytes:
    crc = zlib.crc32(ctype + data) & 0xFFFFFFFF
    return struct.pack(">I", len(data)) + ctype + data + struct.pack(">I", crc)


def save_png(path: Path, buf: list[list[tuple[int, int, int]]]) -> None:
    raw = bytearray()
    for y in range(H):
        raw.append(0)
        for x in range(W):
            r, g, b = buf[y][x]
            raw.extend((r, g, b))
    ihdr = struct.pack(">IIBBBBB", W, H, 8, 2, 0, 0, 0)
    idat = zlib.compress(bytes(raw), level=9)
    data = b"\x89PNG\r\n\x1a\n" + png_chunk(b"IHDR", ihdr) + png_chunk(b"IDAT", idat) + png_chunk(b"IEND", b"")
    path.write_bytes(data)


def put(buf, x, y, col):
    if 0 <= x < W and 0 <= y < H:
        buf[y][x] = col


def draw_rect(buf, x0, y0, x1, y1, col):
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            put(buf, x, y, col)


def draw_line(buf, x0, y0, x1, y1, col):
    dx = abs(x1 - x0)
    dy = abs(y1 - y0)
    sx = 1 if x0 < x1 else -1
    sy = 1 if y0 < y1 else -1
    err = dx - dy
    x, y = x0, y0
    while True:
        put(buf, x, y, col)
        if x == x1 and y == y1:
            break
        e2 = 2 * err
        if e2 > -dy:
            err -= dy
            x += sx
        if e2 < dx:
            err += dx
            y += sy


def render_icon(selected: bool) -> list[list[tuple[int, int, int]]]:
    if selected:
        bg_top = (14, 58, 72)
        bg_bot = (8, 30, 42)
        border = (78, 232, 210)
        axis_col = (54, 128, 148)
        curve_col = (94, 248, 214)
        glow_col = (34, 140, 130)
        sigma_col = (255, 212, 74)
        label_col = (248, 252, 255)
        bar_bg = (10, 42, 54)
    else:
        bg_top = (10, 26, 40)
        bg_bot = (6, 15, 25)
        border = (42, 118, 138)
        axis_col = (34, 68, 90)
        curve_col = (64, 210, 224)
        glow_col = (22, 92, 108)
        sigma_col = (240, 194, 66)
        label_col = (220, 236, 246)
        bar_bg = (8, 20, 32)

    buf = [[(0, 0, 0)] * W for _ in range(H)]
    for y in range(H):
        t = y / (H - 1)
        col = tuple(int(bg_top[c] * (1 - t) + bg_bot[c] * t) for c in range(3))
        for x in range(W):
            buf[y][x] = col

    # Subtle rounded-look frame
    draw_rect(buf, 0, 0, W - 1, 0, border)
    draw_rect(buf, 0, H - 1, W - 1, H - 1, border)
    draw_rect(buf, 0, 0, 0, H - 1, border)
    draw_rect(buf, W - 1, 0, W - 1, H - 1, border)
    if selected:
        draw_rect(buf, 1, 1, W - 2, 1, border)
        draw_rect(buf, 1, H - 2, W - 2, H - 2, border)
        draw_rect(buf, 1, 1, 1, H - 2, border)
        draw_rect(buf, W - 2, 1, W - 2, H - 2, border)

    # Bottom label strip
    draw_rect(buf, 2, 46, W - 3, H - 3, bar_bg)
    draw_line(buf, 2, 46, W - 3, 46, border)

    # Coordinate axes on left half
    ox, oy = 32, 37
    draw_line(buf, 8, oy, 56, oy, axis_col)
    draw_line(buf, ox, 9, ox, 43, axis_col)
    # Tiny arrowheads
    put(buf, 55, oy - 1, axis_col); put(buf, 55, oy + 1, axis_col)
    put(buf, ox - 1, 10, axis_col); put(buf, ox + 1, 10, axis_col)

    # Parabola y = oy - k*(x - ox)^2 (opening up)
    pts = []
    for px in range(13, 52):
        dx = px - ox
        py = int(round(oy - 0.068 * dx * dx))
        if 8 <= py <= 42:
            pts.append((px, py))
    for i in range(len(pts) - 1):
        x0, y0 = pts[i]
        x1, y1 = pts[i + 1]
        draw_line(buf, x0, y0 + 1, x1, y1 + 1, glow_col)
        draw_line(buf, x0, y0 - 1, x1, y1 - 1, glow_col)
    for i in range(len(pts) - 1):
        x0, y0 = pts[i]
        x1, y1 = pts[i + 1]
        draw_line(buf, x0, y0, x1, y1, curve_col)
        draw_line(buf, x0, y0, x1, y1 - 1, curve_col)

    # Focus dot inside parabola
    draw_rect(buf, ox - 1, 28, ox + 1, 30, sigma_col)
    put(buf, ox, 27, sigma_col)
    put(buf, ox, 31, sigma_col)

    # Crisp gold Sigma on right half (2x scale vertically/horizontally where neat)
    sx, sy = 62, 11
    for ry, row in enumerate(SIGMA):
        for rx, ch in enumerate(row):
            if ch == "1":
                put(buf, sx + rx * 2, sy + ry * 2, sigma_col)
                put(buf, sx + rx * 2 + 1, sy + ry * 2, sigma_col)
                put(buf, sx + rx * 2, sy + ry * 2 + 1, sigma_col)
                put(buf, sx + rx * 2 + 1, sy + ry * 2 + 1, sigma_col)

    # Bottom text "MTHSOLV" (7 chars * 5 + 6 * 2 spacing = 47 px -> centered, scaled 1.5? Use crisp 1x with wide tracking)
    text = "MTHSOLV"
    char_w = 5
    gap = 4
    total_w = len(text) * char_w + (len(text) - 1) * gap
    tx = (W - total_w) // 2
    ty = 51
    for ch in text:
        glyph = FONT_5X7[ch]
        for ry, row in enumerate(glyph):
            for rx, bit in enumerate(row):
                if bit == "1":
                    put(buf, tx + rx, ty + ry, label_col)
        tx += char_w + gap

    # Corner accent dot on selected
    if selected:
        draw_rect(buf, 5, 5, 8, 8, sigma_col)

    return buf


def main() -> int:
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    save_png(OUT_DIR / "icon-uns.png", render_icon(False))
    save_png(OUT_DIR / "icon-sel.png", render_icon(True))
    print("Generated icon-uns.png and icon-sel.png (92x64)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
