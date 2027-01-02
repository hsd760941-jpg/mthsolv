#include "render.h"
#include "arabic.h"
#include "config.h"
#include "font_ar.h"
#include <gint/display.h>
#include <string.h>

static uint16_t g_render_glyphs[MAX_LINE_GLYPHS];

int r_draw_glyph(int x, int y, uint16_t cp, uint16_t color, int clip_top, int clip_bot)
{
    const ar_glyph_t *g = font_ar_get(cp);
    int w = g->width;
    if (w <= 0) return 0;

    if (clip_top < 0) clip_top = 0;
    if (clip_bot > DHEIGHT) clip_bot = DHEIGHT;

    if (y + FONT_CELL_H <= clip_top || y >= clip_bot) return w;
    if (x + w <= 0 || x >= DWIDTH) return w;

    int row_start = (y < clip_top) ? (clip_top - y) : 0;
    int row_end   = (y + FONT_CELL_H > clip_bot) ? (clip_bot - y) : FONT_CELL_H;
    int col_start = (x < 0) ? -x : 0;
    int col_end   = (x + w > DWIDTH) ? (DWIDTH - x) : w;

    uint16_t *vram = gint_vram;
    for (int ry = row_start; ry < row_end; ry++) {
        uint16_t bits = g->rows[ry];
        if (!bits) continue;
        uint16_t *dst = &vram[(y + ry) * DWIDTH + x];
        for (int rx = col_start; rx < col_end; rx++) {
            if (bits & (1U << (FONT_CELL_W - 1 - rx))) {
                dst[rx] = color;
            }
        }
    }

    return w;
}

void r_draw_text_box(int x_left, int x_right, int y, const char *utf8, size_t len,
                     uint16_t color, int clip_top, int clip_bot, int dir_mode)
{
    if (!utf8 || len == 0) return;

    int n = ar_shape_line(utf8, len, g_render_glyphs, MAX_LINE_GLYPHS);
    if (n <= 0) return;

    int is_rtl = ar_reorder_visual(g_render_glyphs, n, dir_mode);

    int total_w = 0;
    for (int i = 0; i < n; i++) {
        total_w += font_ar_get(g_render_glyphs[i])->width;
    }

    int x = is_rtl ? (x_right - total_w) : x_left;
    for (int i = 0; i < n; i++) {
        const ar_glyph_t *g = font_ar_get(g_render_glyphs[i]);
        if (x >= x_left - FONT_CELL_W && x < x_right) {
            r_draw_glyph(x, y, g_render_glyphs[i], color, clip_top, clip_bot);
        }
        x += g->width;
        if (x >= x_right) break;
    }
}

static uint16_t next_math_glyph(const char **ps)
{
    const unsigned char *p = (const unsigned char *)(*ps);
    unsigned char c0 = p[0];

    /* 2-byte UTF-8: deg (C2 B0), plusminus (C2 B1), sup2 (C2 B2), sup3 (C2 B3), theta (CE B8) */
    if (c0 == 0xC2 && (p[1] == 0xB0 || p[1] == 0xB1 || p[1] == 0xB2 || p[1] == 0xB3)) {
        *ps += 2;
        return (uint16_t)p[1];
    }
    if (c0 == 0xCE && p[1] == 0xB8) {
        *ps += 2;
        return 0x03B8;
    }
    /* 2-byte UTF-8: mul (C3 97), div (C3 B7) */
    if (c0 == 0xC3 && p[1] == 0x97) {
        *ps += 2;
        return 0x00D7;
    }
    if (c0 == 0xC3 && p[1] == 0xB7) {
        *ps += 2;
        return 0x00F7;
    }
    /* 3-byte UTF-8: sqrt (E2 88 9A), infinity (E2 88 9E) */
    if (c0 == 0xE2 && p[1] == 0x88) {
        if (p[2] == 0x9A) { *ps += 3; return 0x221A; }
        if (p[2] == 0x9E) { *ps += 3; return 0x221E; }
    }
    /* 3-byte UTF-8: != (E2 89 A0), <= (E2 89 A4), >= (E2 89 A5) */
    if (c0 == 0xE2 && p[1] == 0x89) {
        if (p[2] == 0xA0) { *ps += 3; return 0x2260; }
        if (p[2] == 0xA4) { *ps += 3; return 0x2264; }
        if (p[2] == 0xA5) { *ps += 3; return 0x2265; }
    }

    /* ASCII exam-match ligatures -> native math glyphs (pure LTR) */
    if (c0 == '<' && p[1] == '=') { *ps += 2; return 0x2264; }
    if (c0 == '>' && p[1] == '=') { *ps += 2; return 0x2265; }
    if (c0 == '!' && p[1] == '=') { *ps += 2; return 0x2260; }
    if (c0 == '^' && (p[1] == '2' || p[1] == '3')) {
        if (p[2] < '0' || p[2] > '9') {
            uint16_t cp = (p[1] == '2') ? 0x00B2 : 0x00B3;
            *ps += 2;
            return cp;
        }
    }

    *ps += 1;
    if (c0 < 0x20 || c0 > 0x7E) return '?';
    return (uint16_t)c0;
}

int r_draw_ascii_clipped(int x, int y, int x_max, const char *s, uint16_t color)
{
    if (!s) return x;
    while (*s) {
        if (*s == '\x01' || *s == '\x02') { s++; continue; }
        uint16_t cp = next_math_glyph(&s);
        int gw = font_ar_get(cp)->width;
        if (x + gw > x_max) break;
        x += r_draw_glyph(x, y, cp, color, 0, DHEIGHT);
    }
    return x;
}

int r_draw_ascii_hl(int x, int y, const char *s, uint16_t base_color, uint16_t hl_color)
{
    if (!s) return x;
    uint16_t col = base_color;
    int x_max = SCREEN_W - 8;
    while (*s) {
        if (*s == '\x01') { col = hl_color; s++; continue; }
        if (*s == '\x02') { col = base_color; s++; continue; }
        uint16_t cp = next_math_glyph(&s);
        int gw = font_ar_get(cp)->width;
        if (x + gw > x_max) break;
        x += r_draw_glyph(x, y, cp, col, 0, DHEIGHT);
    }
    return x;
}

int r_draw_ascii_hl_pill(int x, int y, const char *s,
                         uint16_t base_color, uint16_t hl_color,
                         uint16_t pill_bg, uint16_t underline_color)
{
    if (!s) return x;
    int hl = 0;
    int x_max = SCREEN_W - 8;
    while (*s) {
        if (*s == '\x01') { hl = 1; s++; continue; }
        if (*s == '\x02') { hl = 0; s++; continue; }
        if (hl) {
            const char *scan = s;
            int span_w = 0;
            while (*scan && *scan != '\x02') {
                if (*scan == '\x01') { scan++; continue; }
                uint16_t cp = next_math_glyph(&scan);
                int gw = font_ar_get(cp)->width;
                if (x + span_w + gw > x_max) break;
                span_w += gw;
            }
            if (span_w > 0) {
                int px0 = (x > 7) ? (x - 1) : x;
                int px1 = x + span_w;
                if (px1 > x_max) px1 = x_max;
                if (px0 <= px1) {
                    drect(px0, y + 1, px1, y + 15, pill_bg);
                    drect(px0, y + 14, px1, y + 14, underline_color);
                }
            }
            while (*s && *s != '\x02') {
                if (*s == '\x01') { s++; continue; }
                uint16_t cp = next_math_glyph(&s);
                int gw = font_ar_get(cp)->width;
                if (x + gw > x_max) return x;
                x += r_draw_glyph(x, y, cp, hl_color, 0, DHEIGHT);
            }
        } else {
            uint16_t cp = next_math_glyph(&s);
            int gw = font_ar_get(cp)->width;
            if (x + gw > x_max) break;
            x += r_draw_glyph(x, y, cp, base_color, 0, DHEIGHT);
        }
    }
    return x;
}

int r_draw_ascii(int x, int y, const char *s, uint16_t color)
{
    return r_draw_ascii_hl(x, y, s, color, color);
}

int r_measure_ascii(const char *s)
{
    if (!s) return 0;
    int w = 0;
    while (*s) {
        if (*s == '\x01' || *s == '\x02') { s++; continue; }
        uint16_t cp = next_math_glyph(&s);
        w += font_ar_get(cp)->width;
    }
    return w;
}

void r_draw_box(int x0, int y0, int x1, int y1, uint16_t fill, uint16_t border)
{
    drect(x0, y0, x1, y1, fill);
    drect(x0, y0, x1, y0, border);
    drect(x0, y1, x1, y1, border);
    drect(x0, y0, x0, y1, border);
    drect(x1, y0, x1, y1, border);
}

void r_clear(void)
{
    dclear(COL_BG);
}

void r_draw_header(const char *ar_title_utf8, const char *left_ascii)
{
    drect(0, 0, SCREEN_W - 1, TOP_BAR_H - 1, COL_HDR_TEAL);
    drect(0, TOP_BAR_H - 1, SCREEN_W - 1, TOP_BAR_H - 1, COL_HDR_BORDER);

    int left_w = 0;
    if (left_ascii && left_ascii[0]) {
        left_w = r_draw_ascii(8, 2, left_ascii, COL_CYAN) + 6;
    } else {
        left_w = 8;
    }

    if (ar_title_utf8 && ar_title_utf8[0]) {
        r_draw_text_box(left_w, SCREEN_W - 8, 2,
                        ar_title_utf8, strlen(ar_title_utf8),
                        COL_TEXT, 0, TOP_BAR_H - 1, app_is_arabic() ? 2 : 1);
    }
}

void r_draw_fkeybar(const char *f1, const char *f2, const char *f3,
                    const char *f4, const char *f5, const char *f6)
{
    const char *labels[6] = { f1, f2, f3, f4, f5, f6 };
    int y0 = SCREEN_H - BOT_BAR_H;
    int cell_w = SCREEN_W / 6;

    drect(0, y0, SCREEN_W - 1, SCREEN_H - 1, COL_BG_BAR);
    drect(0, y0, SCREEN_W - 1, y0, COL_BORDER);

    for (int i = 0; i < 6; i++) {
        int x0 = i * cell_w;
        int x1 = (i == 5) ? (SCREEN_W - 1) : (x0 + cell_w - 1);
        if (i > 0) {
            drect(x0, y0 + 2, x0, SCREEN_H - 2, COL_BORDER);
        }
        if (labels[i] && labels[i][0]) {
            uint16_t col = (i == 5) ? COL_RES_TEXT : COL_TEXT;
            int lw = r_measure_ascii(labels[i]);
            int tx = x0 + (x1 - x0 + 1 - lw) / 2;
            r_draw_ascii(tx, y0 + 1, labels[i], col);
        }
    }
}
