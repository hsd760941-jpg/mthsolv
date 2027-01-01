#include "calc_launcher.h"
#include "cards.h"
#include "config.h"
#include "defs.h"
#include "math_solver.h"
#include "render.h"
#include <gint/display.h>
#include <gint/keyboard.h>
#include <gint/keycodes.h>
#include <string.h>

enum {
    SCREEN_HOME = 0,
    SCREEN_SOLVER_LIST,
    SCREEN_SOLVER,
    SCREEN_CARDS_CH,
    SCREEN_CARD_VIEW,
    SCREEN_DEFS_CH,
    SCREEN_DEFS_VIEW
};

/* All mutable state & scratch buffers live in static BSS (< 512 B stack rule). */
static int g_screen = SCREEN_HOME;
static int g_home_sel = 0;

static int g_solver_sel = 0;
static int g_solver_top = 0;
static int g_active_tool = 0;
static int g_focus_var = 0;
static int g_mode_sel = 0; /* Interval: 1..10 | Trig6: 0..5 | TrigEq: 0..2 */
static int g_quad = 1;
static int g_trig_exact = 0;
static char g_inputs[MTH_MAX_VARS][MAX_INPUT_LEN];
static int g_input_len[MTH_MAX_VARS];
static int g_has_result = 0;
static MathSolveOut g_res;

static int g_cards_ch_sel = 0;
static int g_card_idx = 0;
static int g_card_from_home = 0;

static int g_defs_ch_sel = 0;
static int g_defs_scroll = 0;

static char g_hdr_buf[64];
static char g_tmp_buf[96];

static void copy_small(char *dst, int dst_sz, const char *src)
{
    int i = 0;
    if (src) {
        while (src[i] && i + 1 < dst_sz) {
            dst[i] = src[i];
            i++;
        }
    }
    dst[i] = '\0';
}

static void cat_small(char *dst, int dst_sz, const char *src)
{
    int p = 0;
    while (p < dst_sz - 1 && dst[p]) p++;
    int i = 0;
    while (src && src[i] && p + 1 < dst_sz) {
        dst[p++] = src[i++];
    }
    dst[p] = '\0';
}

static void append_int_ascii(char *dst, int dst_sz, int v)
{
    char tmp[12];
    int n = 0;
    if (v <= 0) {
        tmp[n++] = '0';
    } else {
        while (v > 0 && n < 10) {
            tmp[n++] = (char)('0' + (v % 10));
            v /= 10;
        }
    }
    int p = 0;
    while (p < dst_sz - 1 && dst[p]) p++;
    while (n > 0 && p + 1 < dst_sz) {
        dst[p++] = tmp[--n];
    }
    dst[p] = '\0';
}

static void clear_inputs(void)
{
    for (int i = 0; i < MTH_MAX_VARS; i++) {
        g_inputs[i][0] = '\0';
        g_input_len[i] = 0;
    }
    g_focus_var = 0;
    g_has_result = 0;
    g_res.ok = 0;
    g_res.err_ar[0] = '\0';
    g_res.line_count = 0;
}

static void open_tool(int tool_id)
{
    g_active_tool = tool_id;
    g_quad = 1;
    g_trig_exact = 0;
    if (tool_id == TOOL_INTERVAL) g_mode_sel = 1;
    else g_mode_sel = 0;
    clear_inputs();
    g_screen = SCREEN_SOLVER;
}

static void input_push_char(int idx, char ch)
{
    if (idx < 0 || idx >= MTH_MAX_VARS) return;
    int len = g_input_len[idx];
    if (len >= MAX_INPUT_LEN - 1) return;

    /* Find start of active numeric segment (0 or right after '/') */
    int seg_start = 0;
    for (int i = 0; i < len; i++) {
        if (g_inputs[idx][i] == '/') seg_start = i + 1;
    }

    if (ch == '.') {
        for (int i = seg_start; i < len; i++) {
            if (g_inputs[idx][i] == '.' || g_inputs[idx][i] == 'E') return;
        }
        if (len == seg_start || (len == seg_start + 1 && g_inputs[idx][seg_start] == '-')) {
            if (len + 2 >= MAX_INPUT_LEN) return;
            g_inputs[idx][len++] = '0';
        }
        g_inputs[idx][len++] = '.';
    } else if (ch == '/') {
        if (seg_start > 0) return; /* Only one '/' per field */
        int has_digit = 0;
        for (int i = 0; i < len; i++) {
            if (g_inputs[idx][i] >= '0' && g_inputs[idx][i] <= '9') {
                has_digit = 1;
                break;
            }
        }
        if (!has_digit) return;
        char last = g_inputs[idx][len - 1];
        if (last == '-' || last == '.' || last == 'E') return;
        g_inputs[idx][len++] = '/';
    } else if (ch == 'E') {
        for (int i = seg_start; i < len; i++) {
            if (g_inputs[idx][i] == 'E') return;
        }
        if (len == seg_start || (len == seg_start + 1 && g_inputs[idx][seg_start] == '-')) {
            if (len + 2 >= MAX_INPUT_LEN) return;
            g_inputs[idx][len++] = '1';
        }
        g_inputs[idx][len++] = 'E';
    } else if (ch == '-') {
        if (len == 0) {
            g_inputs[idx][len++] = '-';
        } else if (g_inputs[idx][len - 1] == 'E' || g_inputs[idx][len - 1] == '/') {
            g_inputs[idx][len++] = '-';
        } else if (g_inputs[idx][0] == '-') {
            for (int i = 0; i < len; i++) g_inputs[idx][i] = g_inputs[idx][i + 1];
            g_input_len[idx] = len - 1;
            g_has_result = 0;
            return;
        } else if (len < MAX_INPUT_LEN - 1) {
            for (int i = len; i >= 0; i--) g_inputs[idx][i + 1] = g_inputs[idx][i];
            g_inputs[idx][0] = '-';
            g_input_len[idx] = len + 1;
            g_has_result = 0;
            return;
        }
    } else {
        g_inputs[idx][len++] = ch;
    }

    g_inputs[idx][len] = '\0';
    g_input_len[idx] = len;
    g_has_result = 0;
}

static void input_backspace(int idx)
{
    if (idx < 0 || idx >= MTH_MAX_VARS) return;
    if (g_input_len[idx] > 0) {
        g_input_len[idx]--;
        g_inputs[idx][g_input_len[idx]] = '\0';
        g_has_result = 0;
    }
}

static int key_to_digit(int key)
{
    switch (key) {
    case KEY_0: return '0';
    case KEY_1: return '1';
    case KEY_2: return '2';
    case KEY_3: return '3';
    case KEY_4: return '4';
    case KEY_5: return '5';
    case KEY_6: return '6';
    case KEY_7: return '7';
    case KEY_8: return '8';
    case KEY_9: return '9';
    default:    return 0;
    }
}

static void draw_scrollbar(int top_idx, int max_top, int vis, int y_top, int height)
{
    if (max_top <= 0 || height <= 8) return;
    int sx = SCREEN_W - 5;
    drect(sx, y_top, sx + 2, y_top + height - 1, COL_CARD_BORDER);
    int total = max_top + vis;
    int th_h = (height * vis) / total;
    if (th_h < 14) th_h = 14;
    if (th_h > height) th_h = height;
    int th_y = y_top + (top_idx * (height - th_h)) / max_top;
    drect(sx, th_y, sx + 2, th_y + th_h - 1, COL_SEL_BORDER);
}

/* English tool titles keeping math_solver.h/.c and unit tests untouched */
static const char * const g_tools_en[MTH_TOOL_COUNT] = {
    "Avg Rate of Change",
    "Polynomial Eval/Sym",
    "Quadratic & Vertex",
    "Intervals & Root Dom",
    "Compound Interest",
    "Log Any Base",
    "Exponential Eq",
    "Logarithmic Eq",
    "6 Trig + Double Ang",
    "Solve Trig Eq",
    "Vert. Parabola",
    "Horiz. Parabola",
    "Parabola from V & F",
    "Discontinuity",
    "Even/Odd & y-Int",
    "Inverse & Zero",
    "Eval, Mult & Comp"
};

static const char * const g_ch_titles_en[MTH_CH_COUNT] = {
    "Ch1: Functions & Intervals",
    "Ch2: Exp & Logarithms",
    "Ch3: Trig Identities",
    "Ch4: Parabolas"
};

static const char *m_tool_title(int id)
{
    return app_is_arabic() ? mth_get_tool(id)->title_ar : g_tools_en[id];
}

static const char *m_card_ch_title(int ch)
{
    if (app_is_arabic()) return cards_chapter_title(ch);
    if (ch < 1 || ch > MTH_CH_COUNT) return g_ch_titles_en[0];
    return g_ch_titles_en[ch - 1];
}

static int is_utf8_non_ascii(const char *s)
{
    for (int i = 0; s[i]; i++) {
        if ((unsigned char)s[i] >= 0x80) return 1;
    }
    return 0;
}

static void draw_home(void)
{
    int ar = app_is_arabic();
    int dir = ar ? 2 : 1;
    static const char * const tags[3]   = { "[1]", "[2]", "[3]" };
    static const char * const titles_ar[3] = {
        "الحاسبة الكمية",
        "الصور والقوانين بالفصول",
        "التعاريف والنظري بالفصول"
    };
    static const char * const titles_en[3] = {
        "Math Solvers (17)",
        "Formula Cards by Chapter",
        "Definitions & Theory"
    };
    static const char * const subs[3]   = {
        "17 tools: Poly, Quad, Disc, Comp, Trig, Parab",
        "9 embedded cards (Ch1 - Ch4)  [F2 direct]",
        "Study rules & definitions (Ch1 - Ch4)"
    };

    r_clear();
    r_draw_header(ar ? "رياضيات 3 — شامل" : "Math 3 Complete", "MTHSOLV");

    for (int i = 0; i < 3; i++) {
        int y0 = 36 + i * 52;
        int y1 = y0 + 44;
        int sel = (i == g_home_sel);
        r_draw_box(12, y0, SCREEN_W - 13, y1,
                   sel ? COL_SEL_GREEN : COL_CARD_BG,
                   sel ? COL_SEL_BORDER : COL_CARD_BORDER);

        r_draw_ascii(22, y0 + 6, tags[i], sel ? COL_GOLD : COL_CYAN);
        const char *ttl = ar ? titles_ar[i] : titles_en[i];
        r_draw_text_box(58, SCREEN_W - 22, y0 + 4,
                        ttl, strlen(ttl),
                        COL_TEXT, y0, y1, dir);
        r_draw_ascii(22, y0 + 25, subs[i], sel ? COL_RES_TEXT : COL_TEXT_DIM);
    }

    r_draw_fkeybar("Solve", "Cards", "Defs", "", "", "OPEN");
    dupdate();
}

static void draw_solver_list(void)
{
    int ar = app_is_arabic();
    int dir = ar ? 2 : 1;
    int vis = MENU_ROWS_VIS; /* 10 rows */
    int max_top = MTH_TOOL_COUNT - vis;
    if (max_top < 0) max_top = 0;
    if (g_solver_sel < g_solver_top) g_solver_top = g_solver_sel;
    if (g_solver_sel >= g_solver_top + vis) g_solver_top = g_solver_sel - vis + 1;
    if (g_solver_top < 0) g_solver_top = 0;
    if (g_solver_top > max_top) g_solver_top = max_top;

    r_clear();
    copy_small(g_hdr_buf, sizeof(g_hdr_buf), "");
    append_int_ascii(g_hdr_buf, sizeof(g_hdr_buf), g_solver_sel + 1);
    cat_small(g_hdr_buf, sizeof(g_hdr_buf), "/");
    append_int_ascii(g_hdr_buf, sizeof(g_hdr_buf), MTH_TOOL_COUNT);
    r_draw_header(ar ? "الحاسبة الكمية" : "Math Solvers", g_hdr_buf);

    for (int r = 0; r < vis; r++) {
        int i = g_solver_top + r;
        if (i >= MTH_TOOL_COUNT) break;
        const MathToolDef *t = mth_get_tool(i);
        int y0 = MENU_TOP + r * MENU_ROW_H;
        int y1 = y0 + MENU_ROW_H - 1;
        int sel = (i == g_solver_sel);

        if (sel) {
            drect(0, y0, SCREEN_W - 8, y1, COL_SEL_GREEN);
            drect(SCREEN_W - 10, y0 + 1, SCREEN_W - 8, y1 - 1, COL_SEL_BORDER);
        }

        copy_small(g_tmp_buf, sizeof(g_tmp_buf), "[");
        cat_small(g_tmp_buf, sizeof(g_tmp_buf), ar ? t->chapter_ar : t->chapter_tag);
        cat_small(g_tmp_buf, sizeof(g_tmp_buf), "] ");
        cat_small(g_tmp_buf, sizeof(g_tmp_buf), m_tool_title(i));
        r_draw_text_box(8, SCREEN_W - 14, y0 + 1,
                        g_tmp_buf, strlen(g_tmp_buf),
                        sel ? COL_RES_TEXT : COL_TEXT, MENU_TOP, MENU_BOTTOM, dir);
    }

    draw_scrollbar(g_solver_top, max_top, vis, MENU_TOP, MENU_H);
    r_draw_fkeybar("PgUp", "PgDn", "", "", "Menu", "OPEN");
    dupdate();
}

static void draw_input_field(int x0, int y0, int x1, int y1,
                             const char *sym, const char *val,
                             const char *def_hint, int focused)
{
    r_draw_box(x0, y0, x1, y1,
               focused ? COL_INPUT_ACT : COL_INPUT_BG,
               focused ? COL_INPUT_FOCUS : COL_INPUT_BORDER);

    int lw = r_draw_ascii(x0 + 5, y0 + 2, sym, COL_CYAN);
    const char *disp;
    uint16_t vcol;
    if (val[0] != '\0') {
        disp = val;
        vcol = COL_TEXT;
    } else if (def_hint && def_hint[0]) {
        disp = def_hint;
        vcol = COL_TEXT_DIM;
    } else {
        disp = "?";
        vcol = focused ? COL_GOLD : COL_TEXT_DIM;
    }
    r_draw_ascii(lw + 6, y0 + 2, disp, vcol);

    if (focused) {
        int cur_x = lw + 6 + ((val[0] != '\0') ? r_measure_ascii(val) : r_measure_ascii(disp)) + 1;
        if (cur_x < x1 - 3) {
            drect(cur_x, y0 + 4, cur_x + 1, y1 - 4, COL_GOLD);
        }
    }
}

static void draw_result_box(int top_y)
{
    int ar = app_is_arabic();
    int dir = ar ? 2 : 1;
    int bot_y = RES_BOTTOM;
    if (!g_has_result) {
        r_draw_box(6, top_y, SCREEN_W - 7, bot_y, COL_CARD_BG, COL_BORDER);
        const char *hint = ar ? "أدخل القيم ثم اضغط EXE أو F6 للحل" : "Enter values, press EXE or F6";
        r_draw_text_box(12, SCREEN_W - 12, top_y + (bot_y - top_y - 16) / 2,
                        hint, strlen(hint), COL_TEXT_DIM, top_y, bot_y, dir);
        return;
    }

    if (!g_res.ok) {
        r_draw_box(6, top_y, SCREEN_W - 7, bot_y, COL_ERR_BG, COL_ERR_BORDER);
        const char *emsg = (!ar && is_utf8_non_ascii(g_res.err_ar))
            ? "Invalid input or domain error" : g_res.err_ar;
        r_draw_text_box(12, SCREEN_W - 12, top_y + (bot_y - top_y - 16) / 2,
                        emsg, strlen(emsg),
                        COL_ERR_TEXT, top_y, bot_y, dir);
        return;
    }

    r_draw_box(6, top_y, SCREEN_W - 7, bot_y, COL_RES_BG, COL_RES_BORDER);

    int box_h = bot_y - top_y - 4;
    int rows = g_res.line_count;
    if (rows <= 0) return;
    int row_h = box_h / rows;
    if (row_h > 22) row_h = 22;
    if (row_h < 16) row_h = 16;
    int y_start = top_y + (bot_y - top_y - row_h * rows) / 2;
    if (y_start < top_y + 1) y_start = top_y + 1;

    for (int i = 0; i < rows; i++) {
        int ry = y_start + i * row_h + (row_h - 16) / 2;
        if (g_res.two_col == 1) {
            int mid = SCREEN_W / 2;
            r_draw_ascii(12, ry, g_res.lines_left[i], COL_RES_TEXT);
            if (g_res.lines_right[i][0]) {
                uint16_t rc = (g_active_tool == TOOL_TRIG6 && i == 4) ? COL_GOLD : COL_RES_TEXT;
                r_draw_ascii(mid + 6, ry, g_res.lines_right[i], rc);
            }
        } else if (g_res.two_col == 2) {
            r_draw_ascii(12, ry, g_res.lines_left[i], COL_RES_TEXT);
            const char *lbl = g_res.lines_right[i];
            if (lbl[0]) {
                if (is_utf8_non_ascii(lbl)) {
                    r_draw_text_box(276, SCREEN_W - 12, ry,
                                    lbl, strlen(lbl), COL_GOLD, top_y + 1, bot_y - 1, 2);
                } else {
                    int lw = r_measure_ascii(lbl);
                    r_draw_ascii(SCREEN_W - 12 - lw, ry, lbl, COL_GOLD);
                }
            }
        } else {
            int has_ar = 0;
            const char *s = g_res.lines_left[i];
            for (int k = 0; s[k]; k++) {
                if ((unsigned char)s[k] >= 0x80) { has_ar = 1; break; }
            }
            if (has_ar) {
                r_draw_text_box(14, SCREEN_W - 14, ry,
                                s, strlen(s), COL_RES_TEXT, top_y + 1, bot_y - 1, 2);
            } else {
                r_draw_ascii(14, ry, s, COL_RES_TEXT);
            }
        }
    }
}

static void draw_solver_screen(void)
{
    const MathToolDef *t = mth_get_tool(g_active_tool);

    r_clear();
    /* ASCII-only left header tag (fixes ??4 bug permanently!) */
    copy_small(g_hdr_buf, sizeof(g_hdr_buf), t->chapter_tag);
    cat_small(g_hdr_buf, sizeof(g_hdr_buf), " ");
    append_int_ascii(g_hdr_buf, sizeof(g_hdr_buf), g_active_tool + 1);
    cat_small(g_hdr_buf, sizeof(g_hdr_buf), "/");
    append_int_ascii(g_hdr_buf, sizeof(g_hdr_buf), MTH_TOOL_COUNT);
    r_draw_header(m_tool_title(g_active_tool), g_hdr_buf);

    /* Equation display bar */
    r_draw_box(6, EQ_TOP, SCREEN_W - 7, EQ_BOTTOM, COL_EQ_BG, COL_EQ_BORDER);
    int eq_w = r_measure_ascii(t->eq_ascii);
    int eq_x = (SCREEN_W - eq_w) / 2;
    if (eq_x < 10) eq_x = 10;
    r_draw_ascii(eq_x, EQ_TOP + 2, t->eq_ascii, COL_EQ_TEXT);

    int res_top = 122;
    const char *f4_label = "";

    if (g_active_tool == TOOL_POLY || g_active_tool == TOOL_EXP_GEN ||
        g_active_tool == TOOL_DISC || g_active_tool == TOOL_EVENODD ||
        g_active_tool == TOOL_COMP) {
        /* 3x2 compact grid for 5 or 6 inputs */
        int mid = SCREEN_W / 2;
        for (int i = 0; i < t->var_count; i++) {
            int row = i / 2;
            int col = i % 2;
            int x0 = (col == 0) ? 6 : (mid + 2);
            int x1 = (col == 0) ? (mid - 2) : (SCREEN_W - 7);
            int y0 = 46 + row * 22;
            int y1 = y0 + 19;
            copy_small(g_tmp_buf, sizeof(g_tmp_buf), t->vars[i].sym);
            cat_small(g_tmp_buf, sizeof(g_tmp_buf), "=");
            draw_input_field(x0, y0, x1, y1, g_tmp_buf, g_inputs[i],
                             t->vars[i].def_hint, (g_focus_var == i));
        }
        res_top = 115;
    } else if (g_active_tool == TOOL_INV_ZERO) {
        /* 1x2 horizontal row for linear inverse/zero (a, b) */
        int mid = SCREEN_W / 2;
        draw_input_field(6, 48, mid - 2, 69, "a=", g_inputs[0], t->vars[0].def_hint, (g_focus_var == 0));
        draw_input_field(mid + 2, 48, SCREEN_W - 7, 69, "b=", g_inputs[1], t->vars[1].def_hint, (g_focus_var == 1));
        res_top = 74;
    } else if (g_active_tool == TOOL_SECANT || g_active_tool == TOOL_COMPOUND ||
               g_active_tool == TOOL_LOG_EQ || g_active_tool == TOOL_PARAB_REV) {
        /* 2x2 compact grid for 4 inputs */
        int mid = SCREEN_W / 2;
        for (int i = 0; i < 4; i++) {
            int row = i / 2;
            int col = i % 2;
            int x0 = (col == 0) ? 6 : (mid + 2);
            int x1 = (col == 0) ? (mid - 2) : (SCREEN_W - 7);
            int y0 = 48 + row * 24;
            int y1 = y0 + 21;
            copy_small(g_tmp_buf, sizeof(g_tmp_buf), t->vars[i].sym);
            cat_small(g_tmp_buf, sizeof(g_tmp_buf), "=");
            draw_input_field(x0, y0, x1, y1, g_tmp_buf, g_inputs[i],
                             t->vars[i].def_hint, (g_focus_var == i));
        }
        res_top = 99;
    } else if (g_active_tool == TOOL_LOG) {
        /* 2 stacked rows with variable labels */
        int ar = app_is_arabic();
        int dir = ar ? 2 : 1;
        for (int i = 0; i < 2; i++) {
            int y0 = 50 + i * 26;
            int y1 = y0 + 22;
            copy_small(g_tmp_buf, sizeof(g_tmp_buf), t->vars[i].sym);
            cat_small(g_tmp_buf, sizeof(g_tmp_buf), " =");
            draw_input_field(6, y0, 224, y1, g_tmp_buf, g_inputs[i],
                             t->vars[i].def_hint, (g_focus_var == i));
            const char *lbl = ar ? t->vars[i].label_ar : ((i == 0) ? "Base a" : "Value x");
            r_draw_text_box(232, SCREEN_W - 8, y0 + 3,
                            lbl, strlen(lbl),
                            (g_focus_var == i) ? COL_TEXT : COL_TEXT_DIM, y0, y1, dir);
        }
        res_top = 108;
    } else if (g_active_tool == TOOL_INTERVAL) {
        f4_label = "Mode";
        /* Mode selector bar (focus 0) */
        r_draw_box(6, 47, SCREEN_W - 7, 68,
                   (g_focus_var == 0) ? COL_SEL_GREEN : COL_CARD_BG,
                   (g_focus_var == 0) ? COL_SEL_BORDER : COL_INPUT_BORDER);
        copy_small(g_tmp_buf, sizeof(g_tmp_buf), "< ");
        cat_small(g_tmp_buf, sizeof(g_tmp_buf), mth_interval_mode_desc(g_mode_sel));
        cat_small(g_tmp_buf, sizeof(g_tmp_buf), " >");
        int mw = r_measure_ascii(g_tmp_buf);
        r_draw_ascii((SCREEN_W - mw) / 2, 49, g_tmp_buf,
                     (g_focus_var == 0) ? COL_GOLD : COL_CYAN);

        /* a and b side-by-side (focus 1 and 2) */
        int mid = SCREEN_W / 2;
        draw_input_field(6, 73, mid - 2, 94, "a=", g_inputs[0], NULL, (g_focus_var == 1));
        draw_input_field(mid + 2, 73, SCREEN_W - 7, 94, "b=", g_inputs[1],
                         (g_mode_sel <= 4) ? "unused" : ((g_mode_sel == 10) ? "0" : NULL),
                         (g_focus_var == 2));
        res_top = 100;
    } else if (g_active_tool == TOOL_TRIG6) {
        f4_label = "Func";
        /* Value input row (focus 0) */
        copy_small(g_tmp_buf, sizeof(g_tmp_buf), mth_trig_name(g_mode_sel));
        cat_small(g_tmp_buf, sizeof(g_tmp_buf), " =");
        draw_input_field(6, 46, 232, 66, g_tmp_buf, g_inputs[0], NULL, (g_focus_var == 0));
        const char *lbl = app_is_arabic() ? "قيمة النسبة" : "Ratio value";
        r_draw_text_box(238, SCREEN_W - 8, 47, lbl, strlen(lbl), COL_TEXT_DIM, 46, 66,
                        app_is_arabic() ? 2 : 1);

        /* 6 trig function pills (focus 1) */
        int fx = 6;
        for (int f = 0; f < 6; f++) {
            int fw = 61;
            int act = (g_mode_sel == f);
            r_draw_box(fx, 69, fx + fw, 87,
                       act ? COL_SEL_GREEN : COL_CARD_BG,
                       act ? COL_SEL_BORDER : ((g_focus_var == 1) ? COL_INPUT_FOCUS : COL_BORDER));
            const char *nm = mth_trig_name(f);
            int nw = r_measure_ascii(nm);
            r_draw_ascii(fx + (fw - nw) / 2, 70, nm, act ? COL_RES_TEXT : COL_TEXT_DIM);
            fx += fw + 3;
        }

        /* 4 quadrant pills with degree ranges (focus 2) */
        static const char * const q_labels[4] = {
            "Q1 0-90", "Q2 90-180", "Q3 180-270", "Q4 270-360"
        };
        int qx = 6;
        for (int q = 1; q <= 4; q++) {
            int qw = 93;
            int act = (g_quad == q);
            r_draw_box(qx, 90, qx + qw, 108,
                       act ? COL_SEL_GREEN : COL_CARD_BG,
                       act ? COL_SEL_BORDER : ((g_focus_var == 2) ? COL_INPUT_FOCUS : COL_BORDER));
            int qw_t = r_measure_ascii(q_labels[q - 1]);
            r_draw_ascii(qx + (qw - qw_t) / 2, 91, q_labels[q - 1], act ? COL_GOLD : COL_TEXT_DIM);
            qx += qw + 4;
        }

        res_top = 112;
    } else if (g_active_tool == TOOL_TRIG_EQ) {
        f4_label = "Func";
        /* 3 function pills (focus 0) */
        int fx = 6;
        for (int f = 0; f < 3; f++) {
            int fw = 72;
            int act = (g_mode_sel == f);
            r_draw_box(fx, 47, fx + fw, 67,
                       act ? COL_SEL_GREEN : COL_CARD_BG,
                       act ? COL_SEL_BORDER : ((g_focus_var == 0) ? COL_INPUT_FOCUS : COL_BORDER));
            const char *nm = mth_teq_name(f);
            int nw = r_measure_ascii(nm);
            r_draw_ascii(fx + (fw - nw) / 2, 49, nm, act ? COL_GOLD : COL_TEXT_DIM);
            fx += fw + 6;
        }
        const char *flbl = app_is_arabic() ? "الدالة f(t)" : "Func f(t)";
        r_draw_text_box(244, SCREEN_W - 8, 49, flbl, strlen(flbl),
                        (g_focus_var == 0) ? COL_GOLD : COL_TEXT_DIM, 46, 68,
                        app_is_arabic() ? 2 : 1);

        /* a | b | c row (focus 1, 2, 3) */
        int w = 124;
        for (int i = 0; i < 3; i++) {
            int x0 = 6 + i * (w + 6);
            copy_small(g_tmp_buf, sizeof(g_tmp_buf), t->vars[i].sym);
            cat_small(g_tmp_buf, sizeof(g_tmp_buf), "=");
            draw_input_field(x0, 72, x0 + w, 93, g_tmp_buf, g_inputs[i],
                             t->vars[i].def_hint, (g_focus_var == i + 1));
        }
        res_top = 99;
    } else {
        /* 3-input horizontal row: TOOL_QUAD (a|b|c), TOOL_PARAB_V/H (A|M|B) -> 128px green box */
        int w = 124;
        for (int i = 0; i < 3; i++) {
            int x0 = 6 + i * (w + 6);
            copy_small(g_tmp_buf, sizeof(g_tmp_buf), t->vars[i].sym);
            cat_small(g_tmp_buf, sizeof(g_tmp_buf), "=");
            draw_input_field(x0, 48, x0 + w, 69, g_tmp_buf, g_inputs[i],
                             t->vars[i].def_hint, (g_focus_var == i));
        }
        res_top = 74;
    }

    draw_result_box(res_top);
    r_draw_fkeybar("Clr", "(-)", "E", f4_label, "Menu", "SOLVE");
    dupdate();
}

static void draw_cards_chapters(void)
{
    int ar = app_is_arabic();
    int dir = ar ? 2 : 1;
    r_clear();
    copy_small(g_hdr_buf, sizeof(g_hdr_buf), "");
    append_int_ascii(g_hdr_buf, sizeof(g_hdr_buf), MTH_CARD_COUNT);
    cat_small(g_hdr_buf, sizeof(g_hdr_buf), " CARDS");
    r_draw_header(ar ? "الصور والقوانين بالفصول" : "Formula Cards", g_hdr_buf);

    for (int i = 0; i < MTH_CH_COUNT; i++) {
        int ch = i + 1;
        int y0 = 32 + i * 40;
        int y1 = y0 + 33;
        int sel = (g_cards_ch_sel == i);

        r_draw_box(12, y0, SCREEN_W - 13, y1,
                   sel ? COL_SEL_GREEN : COL_CARD_BG,
                   sel ? COL_SEL_BORDER : COL_CARD_BORDER);

        copy_small(g_tmp_buf, sizeof(g_tmp_buf), "[");
        append_int_ascii(g_tmp_buf, sizeof(g_tmp_buf), cards_count_for_chapter(ch));
        cat_small(g_tmp_buf, sizeof(g_tmp_buf), " cards]");
        r_draw_ascii(22, y0 + 8, g_tmp_buf, sel ? COL_GOLD : COL_CYAN);

        const char *title = m_card_ch_title(ch);
        r_draw_text_box(106, SCREEN_W - 22, y0 + 8,
                        title, strlen(title), COL_TEXT, y0, y1, dir);
    }

    r_draw_fkeybar("", "", "", "", "Menu", "OPEN");
    dupdate();
}

static void draw_card_view(void)
{
    const MathCard *card = cards_get(g_card_idx);
    dclear(COL_BG);
    if (card && card->img) {
        dimage(6, 4, card->img);
    }
    dupdate();
}

static void draw_defs_chapters(void)
{
    int ar = app_is_arabic();
    int dir = ar ? 2 : 1;
    r_clear();
    r_draw_header(ar ? "التعاريف والنظري بالفصول" : "Definitions & Theory", "DEFS");

    for (int i = 0; i < MTH_DEFS_CH_COUNT; i++) {
        const DefsChapter *ch = defs_get_chapter(i);
        int y0 = 32 + i * 40;
        int y1 = y0 + 33;
        int sel = (g_defs_ch_sel == i);

        r_draw_box(12, y0, SCREEN_W - 13, y1,
                   sel ? COL_SEL_GREEN : COL_CARD_BG,
                   sel ? COL_SEL_BORDER : COL_CARD_BORDER);

        r_draw_ascii(22, y0 + 8, ch->tag, sel ? COL_GOLD : COL_CYAN);
        const char *ttl = ar ? ch->title_ar : ch->title_en;
        r_draw_text_box(70, SCREEN_W - 22, y0 + 8,
                        ttl, strlen(ttl), COL_TEXT, y0, y1, dir);
    }

    r_draw_fkeybar("", "", "", "", "Menu", "OPEN");
    dupdate();
}

static void draw_defs_view(void)
{
    int ar = app_is_arabic();
    int dir = ar ? 2 : 1;
    const DefsChapter *ch = defs_get_chapter(g_defs_ch_sel);
    int vis = MENU_ROWS_VIS;
    int max_scroll = ch->line_count - vis;
    if (max_scroll < 0) max_scroll = 0;
    if (g_defs_scroll > max_scroll) g_defs_scroll = max_scroll;
    if (g_defs_scroll < 0) g_defs_scroll = 0;

    r_clear();
    copy_small(g_hdr_buf, sizeof(g_hdr_buf), ch->tag);
    cat_small(g_hdr_buf, sizeof(g_hdr_buf), " ");
    append_int_ascii(g_hdr_buf, sizeof(g_hdr_buf), g_defs_scroll + 1);
    cat_small(g_hdr_buf, sizeof(g_hdr_buf), "/");
    append_int_ascii(g_hdr_buf, sizeof(g_hdr_buf), ch->line_count);
    r_draw_header(ar ? ch->title_ar : ch->title_en, g_hdr_buf);

    const char * const *lines = ar ? ch->lines : ch->lines_en;
    for (int r = 0; r < vis; r++) {
        int idx = g_defs_scroll + r;
        if (idx >= ch->line_count) break;
        const char *line = lines[idx];
        int y = MENU_TOP + r * MENU_ROW_H + 1;
        if (line[0] == '#') {
            drect(6, y, SCREEN_W - 7, y + 16, COL_EQ_BG);
            drect(6, y + 16, SCREEN_W - 7, y + 16, COL_EQ_BORDER);
            const char *txt = (line[1] == ' ') ? (line + 2) : (line + 1);
            r_draw_text_box(12, SCREEN_W - 12, y, txt, strlen(txt),
                            COL_GOLD, MENU_TOP, MENU_BOTTOM, dir);
        } else {
            r_draw_text_box(10, SCREEN_W - 10, y, line, strlen(line),
                            COL_TEXT, MENU_TOP, MENU_BOTTOM, dir);
        }
    }

    r_draw_fkeybar("PgUp", "PgDn", "Prev", "Next", "Menu", "");
    dupdate();
}

static void render_current(void)
{
    switch (g_screen) {
    case SCREEN_HOME:        draw_home();           break;
    case SCREEN_SOLVER_LIST: draw_solver_list();    break;
    case SCREEN_SOLVER:      draw_solver_screen();  break;
    case SCREEN_CARDS_CH:    draw_cards_chapters(); break;
    case SCREEN_CARD_VIEW:   draw_card_view();      break;
    case SCREEN_DEFS_CH:     draw_defs_chapters();  break;
    case SCREEN_DEFS_VIEW:   draw_defs_view();      break;
    }
}

static int solver_focus_count(void)
{
    if (g_active_tool == TOOL_INTERVAL) return 3; /* 0:mode, 1:a, 2:b */
    if (g_active_tool == TOOL_TRIG6)    return 3; /* 0:v, 1:func, 2:quad */
    if (g_active_tool == TOOL_TRIG_EQ)  return 4; /* 0:func, 1:a, 2:b, 3:c */
    return mth_get_tool(g_active_tool)->var_count;
}

static int focus_to_input_idx(void)
{
    if (g_active_tool == TOOL_INTERVAL) return (g_focus_var > 0) ? (g_focus_var - 1) : -1;
    if (g_active_tool == TOOL_TRIG6)    return (g_focus_var == 0) ? 0 : -1;
    if (g_active_tool == TOOL_TRIG_EQ)  return (g_focus_var > 0) ? (g_focus_var - 1) : -1;
    return g_focus_var;
}

static void handle_solver_key(int k)
{
    int fcnt = solver_focus_count();

    if (k == KEY_EXIT) {
        g_screen = SCREEN_SOLVER_LIST;
        return;
    }
    if (k == KEY_F5) {
        g_screen = SCREEN_HOME;
        return;
    }
    if (k == KEY_F1) {
        clear_inputs();
        return;
    }
    if (k == KEY_F6 || k == KEY_EXE) {
        mth_solve_ui_lang(g_active_tool, g_inputs, g_mode_sel, g_quad,
                          g_trig_exact, app_is_arabic(), &g_res);
        g_has_result = 1;
        return;
    }
    if (k == KEY_FD && g_active_tool == TOOL_TRIG6 && g_has_result && g_res.ok) {
        g_trig_exact = !g_trig_exact;
        mth_solve_ui_lang(g_active_tool, g_inputs, g_mode_sel, g_quad,
                          g_trig_exact, app_is_arabic(), &g_res);
        return;
    }

    if (k == KEY_UP) {
        g_focus_var = (g_focus_var + fcnt - 1) % fcnt;
        return;
    }
    if (k == KEY_DOWN) {
        g_focus_var = (g_focus_var + 1) % fcnt;
        return;
    }

    if (k == KEY_F4) {
        if (g_active_tool == TOOL_INTERVAL) {
            g_mode_sel = (g_mode_sel % 10) + 1;
            g_has_result = 0;
        } else if (g_active_tool == TOOL_TRIG6) {
            g_mode_sel = (g_mode_sel + 1) % 6;
            g_has_result = 0;
        } else if (g_active_tool == TOOL_TRIG_EQ) {
            g_mode_sel = (g_mode_sel + 1) % 3;
            g_has_result = 0;
        }
        return;
    }

    if (k == KEY_LEFT || k == KEY_RIGHT) {
        int dir = (k == KEY_RIGHT) ? 1 : -1;
        if (g_active_tool == TOOL_INTERVAL && g_focus_var == 0) {
            g_mode_sel = ((g_mode_sel - 1) + dir + 10) % 10 + 1;
            g_has_result = 0;
            return;
        }
        if (g_active_tool == TOOL_TRIG6 && g_focus_var == 1) {
            g_mode_sel = (g_mode_sel + dir + 6) % 6;
            g_has_result = 0;
            return;
        }
        if (g_active_tool == TOOL_TRIG6 && g_focus_var == 2) {
            g_quad = ((g_quad - 1) + dir + 4) % 4 + 1;
            g_has_result = 0;
            return;
        }
        if (g_active_tool == TOOL_TRIG_EQ && g_focus_var == 0) {
            g_mode_sel = (g_mode_sel + dir + 3) % 3;
            g_has_result = 0;
            return;
        }
        g_focus_var = (g_focus_var + dir + fcnt) % fcnt;
        return;
    }

    int in_idx = focus_to_input_idx();
    if (in_idx < 0) {
        /* Focus is on a mode/function/quadrant selector: allow digit shortcuts */
        int d = key_to_digit(k);
        if (d) {
            if (g_active_tool == TOOL_INTERVAL) {
                g_mode_sel = (d == '0') ? 10 : (d - '0');
                g_has_result = 0;
            } else if (g_active_tool == TOOL_TRIG6 && g_focus_var == 1 && d >= '1' && d <= '6') {
                g_mode_sel = d - '1';
                g_has_result = 0;
            } else if (g_active_tool == TOOL_TRIG6 && g_focus_var == 2 && d >= '1' && d <= '4') {
                g_quad = d - '0';
                g_has_result = 0;
            } else if (g_active_tool == TOOL_TRIG_EQ && d >= '1' && d <= '3') {
                g_mode_sel = d - '1';
                g_has_result = 0;
            }
        }
        return;
    }

    int d = key_to_digit(k);
    if (d) {
        input_push_char(in_idx, (char)d);
        return;
    }
    if (k == KEY_DOT) {
        input_push_char(in_idx, '.');
        return;
    }
    if (k == KEY_DIV || k == KEY_FRAC) {
        input_push_char(in_idx, '/');
        return;
    }
    if (k == KEY_F2 || k == KEY_NEG || k == KEY_SUB) {
        input_push_char(in_idx, '-');
        return;
    }
    if (k == KEY_F3 || k == KEY_EXP) {
        input_push_char(in_idx, 'E');
        return;
    }
    if (k == KEY_ACON) {
        g_inputs[in_idx][0] = '\0';
        g_input_len[in_idx] = 0;
        g_has_result = 0;
        return;
    }
    if (k == KEY_DEL) {
        input_backspace(in_idx);
        return;
    }
}

int main(void)
{
    for (;;) {
        if (!calc_launcher_run()) return 0;
        app_clear_reset();
        g_screen = SCREEN_HOME;
        g_home_sel = 0;
        clear_inputs();

        for (;;) {
            render_current();
            key_event_t ev;
            int grc = app_getkey(&ev);
            if (grc < 0) break;
            if (grc == 0) {
                if (g_screen == SCREEN_SOLVER && g_has_result) {
                    mth_solve_ui_lang(g_active_tool, g_inputs, g_mode_sel, g_quad,
                                      g_trig_exact, app_is_arabic(), &g_res);
                }
                continue;
            }
            int k = ev.key;

            if (g_screen == SCREEN_HOME) {
                if (k == KEY_UP) {
                    g_home_sel = (g_home_sel + 2) % 3;
                } else if (k == KEY_DOWN) {
                    g_home_sel = (g_home_sel + 1) % 3;
                } else if (k == KEY_1 || k == KEY_F1) {
                    g_home_sel = 0; g_screen = SCREEN_SOLVER_LIST;
                } else if (k == KEY_F2) {
                    /* Direct F2 opens card viewer at card 0 (ch1_intervals_cheat) */
                    g_home_sel = 1;
                    g_card_idx = 0;
                    g_card_from_home = 1;
                    g_screen = SCREEN_CARD_VIEW;
                } else if (k == KEY_2) {
                    g_home_sel = 1; g_screen = SCREEN_CARDS_CH;
                } else if (k == KEY_3 || k == KEY_F3) {
                    g_home_sel = 2; g_screen = SCREEN_DEFS_CH;
                } else if (k == KEY_EXE || k == KEY_F6) {
                    if (g_home_sel == 0) g_screen = SCREEN_SOLVER_LIST;
                    else if (g_home_sel == 1) g_screen = SCREEN_CARDS_CH;
                    else g_screen = SCREEN_DEFS_CH;
                } else if (k == KEY_EXIT) {
                    break;
                }
            } else if (g_screen == SCREEN_SOLVER_LIST) {
                if (k == KEY_UP) {
                    g_solver_sel = (g_solver_sel + MTH_TOOL_COUNT - 1) % MTH_TOOL_COUNT;
                } else if (k == KEY_DOWN) {
                    g_solver_sel = (g_solver_sel + 1) % MTH_TOOL_COUNT;
                } else if (k == KEY_F1) {
                    g_solver_sel -= MENU_ROWS_VIS;
                    if (g_solver_sel < 0) g_solver_sel = 0;
                } else if (k == KEY_F2) {
                    g_solver_sel += MENU_ROWS_VIS;
                    if (g_solver_sel >= MTH_TOOL_COUNT) g_solver_sel = MTH_TOOL_COUNT - 1;
                } else if (k == KEY_EXE || k == KEY_F6) {
                    open_tool(g_solver_sel);
                } else if (k == KEY_EXIT || k == KEY_F5) {
                    g_screen = SCREEN_HOME;
                }
            } else if (g_screen == SCREEN_SOLVER) {
                handle_solver_key(k);
            } else if (g_screen == SCREEN_CARDS_CH) {
                if (k == KEY_UP) {
                    g_cards_ch_sel = (g_cards_ch_sel + MTH_CH_COUNT - 1) % MTH_CH_COUNT;
                } else if (k == KEY_DOWN) {
                    g_cards_ch_sel = (g_cards_ch_sel + 1) % MTH_CH_COUNT;
                } else if (k == KEY_EXE || k == KEY_F6) {
                    g_card_idx = cards_first_for_chapter(g_cards_ch_sel + 1);
                    g_card_from_home = 0;
                    g_screen = SCREEN_CARD_VIEW;
                } else if (k == KEY_EXIT || k == KEY_F5) {
                    g_screen = SCREEN_HOME;
                }
            } else if (g_screen == SCREEN_CARD_VIEW) {
                if (k == KEY_LEFT || k == KEY_F1) {
                    g_card_idx = (g_card_idx + MTH_CARD_COUNT - 1) % MTH_CARD_COUNT;
                } else if (k == KEY_RIGHT || k == KEY_F2) {
                    g_card_idx = (g_card_idx + 1) % MTH_CARD_COUNT;
                } else if (k == KEY_EXIT || k == KEY_F5) {
                    g_screen = g_card_from_home ? SCREEN_HOME : SCREEN_CARDS_CH;
                }
            } else if (g_screen == SCREEN_DEFS_CH) {
                if (k == KEY_UP) {
                    g_defs_ch_sel = (g_defs_ch_sel + MTH_DEFS_CH_COUNT - 1) % MTH_DEFS_CH_COUNT;
                } else if (k == KEY_DOWN) {
                    g_defs_ch_sel = (g_defs_ch_sel + 1) % MTH_DEFS_CH_COUNT;
                } else if (k == KEY_EXE || k == KEY_F6) {
                    g_defs_scroll = 0;
                    g_screen = SCREEN_DEFS_VIEW;
                } else if (k == KEY_EXIT || k == KEY_F5) {
                    g_screen = SCREEN_HOME;
                }
            } else if (g_screen == SCREEN_DEFS_VIEW) {
                if (k == KEY_UP) {
                    if (g_defs_scroll > 0) g_defs_scroll--;
                } else if (k == KEY_DOWN) {
                    g_defs_scroll++;
                } else if (k == KEY_F1) {
                    g_defs_scroll -= (MENU_ROWS_VIS - 1);
                    if (g_defs_scroll < 0) g_defs_scroll = 0;
                } else if (k == KEY_F2) {
                    g_defs_scroll += (MENU_ROWS_VIS - 1);
                } else if (k == KEY_F3 || k == KEY_LEFT) {
                    g_defs_ch_sel = (g_defs_ch_sel + MTH_DEFS_CH_COUNT - 1) % MTH_DEFS_CH_COUNT;
                    g_defs_scroll = 0;
                } else if (k == KEY_F4 || k == KEY_RIGHT) {
                    g_defs_ch_sel = (g_defs_ch_sel + 1) % MTH_DEFS_CH_COUNT;
                    g_defs_scroll = 0;
                } else if (k == KEY_EXIT || k == KEY_F5) {
                    g_screen = SCREEN_DEFS_CH;
                }
            }
        }
    }
}
