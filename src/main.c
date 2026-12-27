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

/* All mutable state and scratch buffers live in static BSS (< 512 B stack rule). */
static int g_screen = SCREEN_HOME;
static int g_home_sel = 0;

static int g_solver_sel = 0;
static int g_active_tool = 0;
static int g_focus_var = 0;
static int g_trig_func = TRIG_SIN;
static int g_quad = 1;
static char g_inputs[MTH_MAX_VARS][MAX_INPUT_LEN];
static int g_input_len[MTH_MAX_VARS];
static int g_has_result = 0;
static MathSolveOut g_res;

static int g_cards_ch_sel = 0;
static int g_card_idx = 0;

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
    g_trig_func = TRIG_SIN;
    g_quad = 1;
    clear_inputs();
    g_screen = SCREEN_SOLVER;
}

static void input_push_char(char ch)
{
    int idx = g_focus_var;
    int len = g_input_len[idx];
    if (len >= MAX_INPUT_LEN - 1) return;

    if (ch == '.') {
        for (int i = 0; i < len; i++) {
            if (g_inputs[idx][i] == '.' || g_inputs[idx][i] == 'E') return;
        }
    } else if (ch == 'E') {
        if (len == 0) {
            g_inputs[idx][len++] = '1';
        }
        for (int i = 0; i < len; i++) {
            if (g_inputs[idx][i] == 'E') return;
        }
    } else if (ch == '-') {
        /* Toggle leading minus or exponent minus */
        if (len == 0) {
            g_inputs[idx][len++] = '-';
        } else if (g_inputs[idx][len - 1] == 'E') {
            g_inputs[idx][len++] = '-';
        } else if (g_inputs[idx][0] == '-') {
            for (int i = 0; i < len; i++) g_inputs[idx][i] = g_inputs[idx][i + 1];
            g_input_len[idx] = len - 1;
            return;
        } else if (len < MAX_INPUT_LEN - 1) {
            for (int i = len; i >= 0; i--) g_inputs[idx][i + 1] = g_inputs[idx][i];
            g_inputs[idx][0] = '-';
            g_input_len[idx] = len + 1;
            return;
        }
    } else {
        g_inputs[idx][len++] = ch;
    }

    g_inputs[idx][len] = '\0';
    g_input_len[idx] = len;
}

static void input_backspace(void)
{
    int idx = g_focus_var;
    if (g_input_len[idx] > 0) {
        g_input_len[idx]--;
        g_inputs[idx][g_input_len[idx]] = '\0';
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

static void draw_home(void)
{
    static const char * const tags[3]   = { "[1]", "[2]", "[3]" };
    static const char * const titles[3] = {
        "الحاسبة الكمية",
        "الصور والقوانين بالفصول",
        "التعاريف والنظري بالفصول"
    };
    static const char * const subs[3]   = {
        "8 tools: Poly, Exp/Log, Trig, Parabola",
        "6 embedded cards (Ch1 - Ch4)",
        "Arabic rules & definitions (Ch1 - Ch4)"
    };

    r_clear();
    r_draw_header("رياضيات 3 — شامل", "MTHSOLV");

    for (int i = 0; i < 3; i++) {
        int y0 = 36 + i * 52;
        int y1 = y0 + 44;
        int sel = (i == g_home_sel);
        r_draw_box(12, y0, SCREEN_W - 13, y1,
                   sel ? COL_SEL_GREEN : COL_CARD_BG,
                   sel ? COL_SEL_BORDER : COL_CARD_BORDER);

        r_draw_ascii(22, y0 + 6, tags[i], sel ? COL_GOLD : COL_CYAN);
        r_draw_text_box(58, SCREEN_W - 22, y0 + 4,
                        titles[i], strlen(titles[i]),
                        sel ? COL_TEXT : COL_TEXT, y0, y1, 2);
        r_draw_ascii(22, y0 + 25, subs[i], sel ? COL_RES_TEXT : COL_TEXT_DIM);
    }

    r_draw_fkeybar("", "", "", "", "", "OPEN");
    dupdate();
}

static void draw_solver_list(void)
{
    r_clear();
    r_draw_header("الحاسبة الكمية", "8 TOOLS");

    for (int i = 0; i < MTH_TOOL_COUNT; i++) {
        const MathToolDef *t = mth_get_tool(i);
        int y0 = 26 + i * 21;
        int y1 = y0 + 19;
        int sel = (i == g_solver_sel);

        if (sel) {
            r_draw_box(6, y0, SCREEN_W - 7, y1, COL_SEL_GREEN, COL_SEL_BORDER);
        } else {
            drect(6, y1, SCREEN_W - 7, y1, COL_BORDER);
        }

        copy_small(g_tmp_buf, sizeof(g_tmp_buf), "[");
        cat_small(g_tmp_buf, sizeof(g_tmp_buf), t->chapter);
        cat_small(g_tmp_buf, sizeof(g_tmp_buf), "] ");
        cat_small(g_tmp_buf, sizeof(g_tmp_buf), t->title_ar);
        r_draw_text_box(12, SCREEN_W - 12, y0 + 1,
                        g_tmp_buf, strlen(g_tmp_buf),
                        sel ? COL_TEXT : COL_TEXT_DIM, y0, y1, 2);
    }

    r_draw_fkeybar("", "", "", "", "Menu", "OPEN");
    dupdate();
}

static void draw_input_field(int x0, int y0, int x1, int y1,
                             const char *sym, const char *val,
                             int focused, int is_unknown)
{
    r_draw_box(x0, y0, x1, y1,
               focused ? COL_INPUT_ACT : COL_INPUT_BG,
               focused ? COL_INPUT_FOCUS : (is_unknown ? COL_RES_BORDER : COL_INPUT_BORDER));

    int lw = r_draw_ascii(x0 + 5, y0 + 2, sym, COL_CYAN);
    const char *disp = (val[0] != '\0') ? val : "?";
    uint16_t vcol = (val[0] != '\0') ? (is_unknown ? COL_RES_TEXT : COL_TEXT) : COL_GOLD;
    r_draw_ascii(lw + 8, y0 + 2, disp, vcol);

    if (focused) {
        int cur_x = lw + 8 + r_measure_ascii(disp) + 1;
        if (cur_x < x1 - 3) {
            drect(cur_x, y0 + 4, cur_x + 1, y1 - 4, COL_GOLD);
        }
    }
}

static void draw_result_box(int top_y)
{
    int bot_y = RES_BOTTOM;
    if (!g_has_result) {
        r_draw_box(6, top_y, SCREEN_W - 7, bot_y, COL_CARD_BG, COL_BORDER);
        const char *hint = "أدخل القيم ثم اضغط EXE أو F6 للحل";
        r_draw_text_box(12, SCREEN_W - 12, top_y + (bot_y - top_y - 16) / 2,
                        hint, strlen(hint), COL_TEXT_DIM, top_y, bot_y, 2);
        return;
    }

    if (!g_res.ok) {
        r_draw_box(6, top_y, SCREEN_W - 7, bot_y, COL_ERR_BG, COL_ERR_BORDER);
        r_draw_text_box(12, SCREEN_W - 12, top_y + (bot_y - top_y - 16) / 2,
                        g_res.err_ar, strlen(g_res.err_ar),
                        COL_ERR_TEXT, top_y, bot_y, 2);
        return;
    }

    r_draw_box(6, top_y, SCREEN_W - 7, bot_y, COL_RES_BG, COL_RES_BORDER);

    int box_h = bot_y - top_y - 4;
    int rows = g_res.line_count;
    if (rows <= 0) return;
    int row_h = box_h / rows;
    if (row_h > 22) row_h = 22;
    int y_start = top_y + (bot_y - top_y - row_h * rows) / 2;

    for (int i = 0; i < rows; i++) {
        int ry = y_start + i * row_h + (row_h - 16) / 2;
        if (g_res.two_col) {
            int mid = SCREEN_W / 2;
            r_draw_ascii(16, ry, g_res.lines_left[i], COL_RES_TEXT);
            r_draw_ascii(mid + 10, ry, g_res.lines_right[i], COL_RES_TEXT);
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
                r_draw_ascii(16, ry, s, COL_RES_TEXT);
            }
        }
    }
}

static void draw_solver_screen(void)
{
    const MathToolDef *t = mth_get_tool(g_active_tool);

    r_clear();
    copy_small(g_hdr_buf, sizeof(g_hdr_buf), t->chapter);
    r_draw_header(t->title_ar, g_hdr_buf);

    /* Equation display bar */
    r_draw_box(6, EQ_TOP, SCREEN_W - 7, EQ_BOTTOM, COL_EQ_BG, COL_EQ_BORDER);
    int eq_w = r_measure_ascii(t->eq_ascii);
    int eq_x = (SCREEN_W - eq_w) / 2;
    if (eq_x < 10) eq_x = 10;
    r_draw_ascii(eq_x, EQ_TOP + 2, t->eq_ascii, COL_EQ_TEXT);

    int res_top = 132;
    const char *f4_label = "";

    if (g_active_tool == TOOL_POLY) {
        /* 3x2 compact grid for a, b, c, d, x1, x2 */
        int mid = SCREEN_W / 2;
        for (int i = 0; i < 6; i++) {
            int row = i / 2;
            int col = i % 2;
            int x0 = (col == 0) ? 6 : (mid + 2);
            int x1 = (col == 0) ? (mid - 2) : (SCREEN_W - 7);
            int y0 = 47 + row * 22;
            int y1 = y0 + 19;
            copy_small(g_tmp_buf, sizeof(g_tmp_buf), t->vars[i].sym);
            cat_small(g_tmp_buf, sizeof(g_tmp_buf), "=");
            draw_input_field(x0, y0, x1, y1, g_tmp_buf, g_inputs[i],
                             (g_focus_var == i), 0);
        }
        res_top = 118;
    } else if (g_active_tool == TOOL_COMPOUND || g_active_tool == TOOL_EXP ||
               g_active_tool == TOOL_LOG) {
        int row_h = (t->var_count >= 5) ? 20 : 24;
        for (int i = 0; i < t->var_count; i++) {
            int y0 = 48 + i * (row_h + 2);
            int y1 = y0 + row_h;
            int focused = (g_focus_var == i);
            int is_unk = (g_has_result && g_res.ok && g_res.unknown_idx == i);

            /* Left numeric box + right Arabic label */
            r_draw_box(6, y0, 210, y1,
                       focused ? COL_INPUT_ACT : COL_INPUT_BG,
                       focused ? COL_INPUT_FOCUS : (is_unk ? COL_RES_BORDER : COL_INPUT_BORDER));
            copy_small(g_tmp_buf, sizeof(g_tmp_buf), t->vars[i].sym);
            cat_small(g_tmp_buf, sizeof(g_tmp_buf), " =");
            int lw = r_draw_ascii(12, y0 + (row_h - 16) / 2, g_tmp_buf, COL_CYAN);
            const char *disp = (g_inputs[i][0] != '\0') ? g_inputs[i] : "?";
            r_draw_ascii(lw + 6, y0 + (row_h - 16) / 2, disp,
                         (g_inputs[i][0] != '\0') ? COL_TEXT : COL_GOLD);
            if (focused) {
                int cx = lw + 6 + r_measure_ascii(disp) + 1;
                if (cx < 204) drect(cx, y0 + 3, cx + 1, y1 - 3, COL_GOLD);
            }

            r_draw_text_box(216, SCREEN_W - 8, y0 + (row_h - 16) / 2,
                            t->vars[i].label_ar, strlen(t->vars[i].label_ar),
                            focused ? COL_TEXT : COL_TEXT_DIM, y0, y1, 2);
        }
        res_top = (t->var_count >= 5) ? 160 : 134;
    } else if (g_active_tool == TOOL_TRIG || g_active_tool == TOOL_DOUBLE_ANG) {
        f4_label = (g_active_tool == TOOL_TRIG) ? "Func" : "Quad";

        /* Value input row */
        int y0 = 48, y1 = 69;
        copy_small(g_tmp_buf, sizeof(g_tmp_buf),
                   (g_active_tool == TOOL_TRIG) ? mth_trig_name(g_trig_func) : "sin(t)");
        cat_small(g_tmp_buf, sizeof(g_tmp_buf), " =");
        draw_input_field(6, y0, 230, y1, g_tmp_buf, g_inputs[0], (g_focus_var == 0), 0);
        const char *lbl = (g_active_tool == TOOL_TRIG) ? "قيمة النسبة" : "قيمة sin";
        r_draw_text_box(236, SCREEN_W - 8, y0 + 2, lbl, strlen(lbl), COL_TEXT_DIM, y0, y1, 2);

        /* Function selector pills for Tool 4 */
        int qy = 75;
        if (g_active_tool == TOOL_TRIG) {
            int fx = 6;
            for (int f = 0; f < 4; f++) {
                int fw = 54;
                int act = (g_trig_func == f);
                r_draw_box(fx, 73, fx + fw, 92,
                           act ? COL_SEL_GREEN : COL_CARD_BG,
                           act ? COL_SEL_BORDER : COL_BORDER);
                const char *nm = mth_trig_name(f);
                int nw = r_measure_ascii(nm);
                r_draw_ascii(fx + (fw - nw) / 2, 74, nm, act ? COL_RES_TEXT : COL_TEXT_DIM);
                fx += fw + 4;
            }
            const char *flbl = "الدالة";
            r_draw_text_box(242, SCREEN_W - 8, 74, flbl, strlen(flbl),
                            (g_focus_var == 1) ? COL_GOLD : COL_TEXT_DIM, 72, 93, 2);
            qy = 96;
        }

        /* Quadrant selector pills (Q1..Q4) */
        int qx = 6;
        int q_row_focus = (g_active_tool == TOOL_TRIG) ? (g_focus_var == 2) : (g_focus_var == 1);
        for (int q = 1; q <= 4; q++) {
            int qw = 54;
            int act = (g_quad == q);
            r_draw_box(qx, qy, qx + qw, qy + 19,
                       act ? COL_SEL_GREEN : COL_CARD_BG,
                       act ? COL_SEL_BORDER : (q_row_focus ? COL_INPUT_FOCUS : COL_BORDER));
            copy_small(g_tmp_buf, sizeof(g_tmp_buf), "Q");
            append_int_ascii(g_tmp_buf, sizeof(g_tmp_buf), q);
            int qw_txt = r_measure_ascii(g_tmp_buf);
            r_draw_ascii(qx + (qw - qw_txt) / 2, qy + 1, g_tmp_buf,
                         act ? COL_GOLD : COL_TEXT_DIM);
            qx += qw + 4;
        }
        const char *qlbl = "الربع (L/R)";
        r_draw_text_box(242, SCREEN_W - 8, qy + 1, qlbl, strlen(qlbl),
                        q_row_focus ? COL_GOLD : COL_TEXT_DIM, qy - 1, qy + 20, 2);

        res_top = qy + 25;
    } else {
        /* Parabola tools (3 inputs in one row: h | k | 4c) for 128px green result box */
        int w = 124;
        for (int i = 0; i < 3; i++) {
            int x0 = 6 + i * (w + 6);
            int x1 = x0 + w;
            copy_small(g_tmp_buf, sizeof(g_tmp_buf), t->vars[i].sym);
            cat_small(g_tmp_buf, sizeof(g_tmp_buf), "=");
            draw_input_field(x0, 48, x1, 69, g_tmp_buf, g_inputs[i],
                             (g_focus_var == i), 0);
        }
        res_top = 74;
    }

    draw_result_box(res_top);
    r_draw_fkeybar("Clr", "(-)", "E", f4_label, "Menu", "SOLVE");
    dupdate();
}

static void draw_cards_chapters(void)
{
    r_clear();
    r_draw_header("الصور والقوانين بالفصول", "CARDS");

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

        const char *title = cards_chapter_title(ch);
        r_draw_text_box(106, SCREEN_W - 22, y0 + 8,
                        title, strlen(title), COL_TEXT, y0, y1, 2);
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
    /* Tiny subtle index indicator in top-left margin strip if needed; card already has CHx x/y */
    dupdate();
}

static void draw_defs_chapters(void)
{
    r_clear();
    r_draw_header("التعاريف والنظري بالفصول", "DEFS");

    for (int i = 0; i < MTH_DEFS_CH_COUNT; i++) {
        const DefsChapter *ch = defs_get_chapter(i);
        int y0 = 32 + i * 40;
        int y1 = y0 + 33;
        int sel = (g_defs_ch_sel == i);

        r_draw_box(12, y0, SCREEN_W - 13, y1,
                   sel ? COL_SEL_GREEN : COL_CARD_BG,
                   sel ? COL_SEL_BORDER : COL_CARD_BORDER);

        r_draw_ascii(22, y0 + 8, ch->tag, sel ? COL_GOLD : COL_CYAN);
        r_draw_text_box(70, SCREEN_W - 22, y0 + 8,
                        ch->title_ar, strlen(ch->title_ar), COL_TEXT, y0, y1, 2);
    }

    r_draw_fkeybar("", "", "", "", "Menu", "OPEN");
    dupdate();
}

static void draw_defs_view(void)
{
    const DefsChapter *ch = defs_get_chapter(g_defs_ch_sel);
    int vis = MENU_ROWS_VIS; /* 10 rows */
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
    r_draw_header(ch->title_ar, g_hdr_buf);

    for (int r = 0; r < vis; r++) {
        int idx = g_defs_scroll + r;
        if (idx >= ch->line_count) break;
        const char *line = ch->lines[idx];
        int y = MENU_TOP + r * MENU_ROW_H + 1;
        if (line[0] == '#') {
            drect(6, y, SCREEN_W - 7, y + 16, COL_EQ_BG);
            drect(6, y + 16, SCREEN_W - 7, y + 16, COL_EQ_BORDER);
            const char *txt = (line[1] == ' ') ? (line + 2) : (line + 1);
            r_draw_text_box(12, SCREEN_W - 12, y, txt, strlen(txt),
                            COL_GOLD, MENU_TOP, MENU_BOTTOM, 2);
        } else {
            r_draw_text_box(10, SCREEN_W - 10, y, line, strlen(line),
                            COL_TEXT, MENU_TOP, MENU_BOTTOM, 2);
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

static void handle_solver_key(int k)
{
    const MathToolDef *t = mth_get_tool(g_active_tool);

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
        mth_solve_ui(g_active_tool, g_inputs, g_trig_func, g_quad, &g_res);
        g_has_result = 1;
        return;
    }

    /* Navigation across fields / selectors */
    int max_focus = t->var_count - 1;
    if (g_active_tool == TOOL_TRIG) max_focus = 2;       /* 0:val, 1:func, 2:quad */
    else if (g_active_tool == TOOL_DOUBLE_ANG) max_focus = 1; /* 0:val, 1:quad */

    if (k == KEY_UP) {
        g_focus_var = (g_focus_var > 0) ? (g_focus_var - 1) : max_focus;
        return;
    }
    if (k == KEY_DOWN) {
        g_focus_var = (g_focus_var < max_focus) ? (g_focus_var + 1) : 0;
        return;
    }
    if (k == KEY_LEFT || k == KEY_RIGHT) {
        int dir = (k == KEY_RIGHT) ? 1 : -1;
        if (g_active_tool == TOOL_TRIG && g_focus_var == 1) {
            g_trig_func = (g_trig_func + dir + 4) % 4;
            return;
        }
        if ((g_active_tool == TOOL_TRIG && g_focus_var == 2) ||
            (g_active_tool == TOOL_DOUBLE_ANG && g_focus_var == 1)) {
            g_quad = ((g_quad - 1) + dir + 4) % 4 + 1;
            return;
        }
        if (g_active_tool == TOOL_POLY || g_active_tool == TOOL_PARAB_V ||
            g_active_tool == TOOL_PARAB_H) {
            g_focus_var = (g_focus_var + dir + t->var_count) % t->var_count;
            return;
        }
    }

    if (k == KEY_F4) {
        if (g_active_tool == TOOL_TRIG) {
            g_trig_func = (g_trig_func + 1) % 4;
        } else if (g_active_tool == TOOL_DOUBLE_ANG) {
            g_quad = (g_quad % 4) + 1;
        }
        return;
    }

    /* Numeric entry only when focus is on a numeric input field */
    int on_selector = (g_active_tool == TOOL_TRIG && g_focus_var > 0) ||
                      (g_active_tool == TOOL_DOUBLE_ANG && g_focus_var > 0);
    if (on_selector) {
        int d = key_to_digit(k);
        if (d >= '1' && d <= '4') {
            int idx = d - '1';
            if (g_active_tool == TOOL_TRIG && g_focus_var == 1) g_trig_func = idx;
            else g_quad = idx + 1;
        }
        return;
    }

    int d = key_to_digit(k);
    if (d) {
        input_push_char((char)d);
        return;
    }
    if (k == KEY_DOT) {
        input_push_char('.');
        return;
    }
    if (k == KEY_F2 || k == KEY_NEG || k == KEY_SUB) {
        input_push_char('-');
        return;
    }
    if (k == KEY_F3 || k == KEY_EXP) {
        input_push_char('E');
        return;
    }
    if (k == KEY_DEL) {
        input_backspace();
        return;
    }
}

int main(void)
{
    for (;;) {
        render_current();
        key_event_t ev = getkey();
        if (ev.type != KEYEV_DOWN && ev.type != KEYEV_HOLD) continue;
        int k = ev.key;

        if (g_screen == SCREEN_HOME) {
            if (k == KEY_UP) {
                g_home_sel = (g_home_sel + 2) % 3;
            } else if (k == KEY_DOWN) {
                g_home_sel = (g_home_sel + 1) % 3;
            } else if (k == KEY_1) {
                g_home_sel = 0; g_screen = SCREEN_SOLVER_LIST;
            } else if (k == KEY_2) {
                g_home_sel = 1; g_screen = SCREEN_CARDS_CH;
            } else if (k == KEY_3) {
                g_home_sel = 2; g_screen = SCREEN_DEFS_CH;
            } else if (k == KEY_EXE || k == KEY_F6) {
                if (g_home_sel == 0) g_screen = SCREEN_SOLVER_LIST;
                else if (g_home_sel == 1) g_screen = SCREEN_CARDS_CH;
                else g_screen = SCREEN_DEFS_CH;
            } else if (k == KEY_EXIT) {
                return 0;
            }
        } else if (g_screen == SCREEN_SOLVER_LIST) {
            if (k == KEY_UP) {
                g_solver_sel = (g_solver_sel + MTH_TOOL_COUNT - 1) % MTH_TOOL_COUNT;
            } else if (k == KEY_DOWN) {
                g_solver_sel = (g_solver_sel + 1) % MTH_TOOL_COUNT;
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
                g_screen = SCREEN_CARDS_CH;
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
