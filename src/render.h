#ifndef CHMSOLV_RENDER_H
#define CHMSOLV_RENDER_H

#include <stddef.h>
#include <stdint.h>

/* Draw a single 12x16 glyph directly to gint_vram with vertical clipping. */
int r_draw_glyph(int x, int y, uint16_t cp, uint16_t color, int clip_top, int clip_bot);

/* Draw a shaped & BiDi-reordered UTF-8 string inside [x_left, x_right].
   dir_mode: 0 = auto, 1 = force LTR, 2 = force RTL. */
void r_draw_text_box(int x_left, int x_right, int y, const char *utf8, size_t len,
                     uint16_t color, int clip_top, int clip_bot, int dir_mode);

/* Draw pure-LTR math/ASCII string (supports <=,>=,!=,^2,^3 and UTF-8 math glyphs). */
int r_draw_ascii(int x, int y, const char *s, uint16_t color);

/* Draw pure-LTR math/ASCII string clipped strictly before x_max. */
int r_draw_ascii_clipped(int x, int y, int x_max, const char *s, uint16_t color);

/* Draw pure-LTR math/ASCII string with \x01 (hl_color) / \x02 (base_color) spans. */
int r_draw_ascii_hl(int x, int y, const char *s, uint16_t base_color, uint16_t hl_color);

/* Draw pure-LTR math/ASCII string with pill background + underline on \x01..\x02 spans. */
int r_draw_ascii_hl_pill(int x, int y, const char *s,
                         uint16_t base_color, uint16_t hl_color,
                         uint16_t pill_bg, uint16_t underline_color);

/* Measure pixel width of pure-LTR math/ASCII string. */
int r_measure_ascii(const char *s);

/* Draw filled rectangle with 1px outline. */
void r_draw_box(int x0, int y0, int x1, int y1, uint16_t fill, uint16_t border);

/* Clear full screen to COL_BG. */
void r_clear(void);

/* Draw teal/navy top header bar: right-aligned Arabic title, left-aligned ASCII tag. */
void r_draw_header(const char *ar_title_utf8, const char *left_ascii);

/* Draw bottom F1..F6 function key bar. */
void r_draw_fkeybar(const char *f1, const char *f2, const char *f3,
                    const char *f4, const char *f5, const char *f6);

#endif /* CHMSOLV_RENDER_H */
