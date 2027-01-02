#include "calc_launcher.h"
#include "cards.h"
#include "config.h"
#include "defs.h"
#include "math_solver.h"
#include "numfmt.h"
#include "render.h"
#include "trig_simp.h"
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
static int g_mode_sel = 0;
static int g_mode_picker_open = 0;
static int g_mode_picker_sel  = 0;
static int g_mode_picker_top  = 0;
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
static char g_echo_buf[96];

/* Tool #15: Trig Identity Simplifier state in static BSS */
static char        g_ts_expr[TS_MAX_EXPR];
static int         g_ts_len = 0;
static uint8_t     g_ts_tok_lens[48];
static int         g_ts_tok_cnt = 0;
static int         g_ts_pal_page = 0;
static int         g_ts_pal_sel = 0;
static int         g_ts_has_res = 0;
static TrigSimpRes g_ts_res;

static const char * const g_ts_pal[3][10] = {
    {
        "csc(\xCE\xB8)", "sec(\xCE\xB8)", "cot(\xCE\xB8)",
        "sin\xC2\xB2(\xCE\xB8)", "cos\xC2\xB2(\xCE\xB8)",
        "tan\xC2\xB2(\xCE\xB8)", "csc\xC2\xB2(\xCE\xB8)", "sec\xC2\xB2(\xCE\xB8)",
        "cot\xC2\xB2(\xCE\xB8)", "\xCE\xB8"
    },
    {
        "sin(-\xCE\xB8)", "cos(-\xCE\xB8)", "tan(-\xCE\xB8)",
        "sin(90-\xCE\xB8)", "cos(90-\xCE\xB8)",
        "tan(90-\xCE\xB8)", "sin(\xCE\xB8+90)", "cos(\xCE\xB8+90)",
        "tan(\xCE\xB8+90)", "sin(2\xCE\xB8)"
    },
    {
        "sin(", "cos(", "tan(", "csc(", "sec(",
        "cot(", "cos(2\xCE\xB8)", "90", "180", "2\xCE\xB8"
    }
};

static void ts_clear(void)
{
    g_ts_expr[0] = '\0';
    g_ts_len = 0;
    g_ts_tok_cnt = 0;
    g_ts_has_res = 0;
    g_ts_res.ok = 0;
    g_ts_res.matched = 0;
    g_ts_res.sym_out[0] = '\0';
    g_ts_res.err_ar[0] = '\0';
}

static void ts_push_tok(const char *tok)
{
    if (!tok || tok[0] == '\0') return;
    int tlen = (int)strlen(tok);
    if (g_ts_len + tlen >= TS_MAX_EXPR - 1) return;
    if (g_ts_tok_cnt >= 48) return;
    for (int i = 0; i < tlen; i++) g_ts_expr[g_ts_len++] = tok[i];
    g_ts_expr[g_ts_len] = '\0';
    g_ts_tok_lens[g_ts_tok_cnt++] = (uint8_t)tlen;
    g_ts_has_res = 0;
}

static void ts_pop_tok(void)
{
    if (g_ts_tok_cnt <= 0) return;
    int tlen = (int)g_ts_tok_lens[--g_ts_tok_cnt];
    if (tlen > g_ts_len) tlen = g_ts_len;
    g_ts_len -= tlen;
    g_ts_expr[g_ts_len] = '\0';
    g_ts_has_res = 0;
}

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
    g_mode_picker_open = 0;
    g_mode_picker_sel = 0;
    g_mode_picker_top = 0;
    if (tool_id == TOOL_INTERVAL) g_mode_sel = 1;
    else g_mode_sel = 0;
    clear_inputs();
    if (tool_id == TOOL_TRIG_SIMP) {
        g_ts_pal_page = 0;
        g_ts_pal_sel = 0;
        ts_clear();
    }
    g_screen = SCREEN_SOLVER;
}

static void open_mode_picker(void)
{
    int cnt = mth_get_mode_count(g_active_tool);
    if (cnt < 2) return;
    int cur_idx = 0;
    for (int i = 0; i < cnt; i++) {
        const MathModeItem *it = mth_get_mode_item(g_active_tool, i);
        if (it && it->mode_val == g_mode_sel) {
            cur_idx = i;
            break;
        }
    }
    g_mode_picker_sel = cur_idx;
    g_mode_picker_top = (cur_idx >= 7) ? (cur_idx - 3) : 0;
    g_mode_picker_open = 1;
}

static void input_push_char(int idx, char ch)
{
    if (idx < 0 || idx >= MTH_MAX_VARS) return;
    int len = g_input_len[idx];
    if (len >= MAX_INPUT_LEN - 1) return;

    /* Auto-replace default single '0' on first digit or negative sign */
    if (len == 1 && g_inputs[idx][0] == '0') {
        if (ch >= '0' && ch <= '9') {
            g_inputs[idx][0] = ch;
            g_inputs[idx][1] = '\0';
            g_input_len[idx] = 1;
            g_has_result = 0;
            return;
        }
        if (ch == '-') {
            g_inputs[idx][0] = '-';
            g_inputs[idx][1] = '\0';
            g_input_len[idx] = 1;
            g_has_result = 0;
            return;
        }
    }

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
        if (seg_start > 0) return;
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

static const char * const g_tools_en[MTH_TOOL_COUNT] = {
    [TOOL_SECANT]    = "Avg Rate of Change",
    [TOOL_POLY]      = "Polynomial Eval/Sym",
    [TOOL_QUAD]      = "Quad/Cubic & Extrema",
    [TOOL_INTERVAL]  = "Intervals & Domain",
    [TOOL_DISC]      = "Discontinuity",
    [TOOL_EVENODD]   = "Even/Odd & y-Int",
    [TOOL_INV_ZERO]  = "Inverse & Zero",
    [TOOL_COMP]      = "Eval, Mult & Comp",
    [TOOL_COMPOUND]  = "Compound Interest",
    [TOOL_LOG]       = "Log Any Base",
    [TOOL_EXP_GEN]   = "Exponential Eq",
    [TOOL_LOG_EQ]    = "Log Eq / Eval / Base",
    [TOOL_TRIG6]     = "6 Trig + Double/Half",
    [TOOL_TRIG_EQ]   = "Solve Trig Eq",
    [TOOL_TRIG_SIMP] = "Trig Identity Simp.",
    [TOOL_PARAB_V]   = "Vert. Parabola",
    [TOOL_PARAB_H]   = "Horiz. Parabola",
    [TOOL_PARAB_REV] = "Parabola from V & F"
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

static int solver_var_count(void)
{
    if (g_active_tool == TOOL_SECANT) {
        if (g_mode_sel == 1) return 6;
        if (g_mode_sel == 2) return 7;
        if (g_mode_sel == 3) return 6;
        if (g_mode_sel == 4) return 5;
        return 4;
    }
    if (g_active_tool == TOOL_POLY) {
        return (g_mode_sel == 1) ? 9 : 6;
    }
    if (g_active_tool == TOOL_QUAD) {
        return (g_mode_sel == 1) ? 4 : 3;
    }
    if (g_active_tool == TOOL_INTERVAL) {
        if (g_mode_sel == 13) return 3;
        if (g_mode_sel == 14) return 0;
        if (g_mode_sel >= 1 && g_mode_sel <= 4) return 1;
        return 2;
    }
    if (g_active_tool == TOOL_LOG_EQ)    return (g_mode_sel == 1 || g_mode_sel == 2 || g_mode_sel == 4) ? 2 : 4;
    if (g_active_tool == TOOL_PARAB_REV) return (g_mode_sel >= 1) ? 3 : 4;
    if (g_active_tool == TOOL_DISC) {
        if (g_mode_sel == 1) return 6;
        if (g_mode_sel == 2) return 7;
        return 5;
    }
    if (g_active_tool == TOOL_EVENODD)   return (g_mode_sel == 1) ? 7 : 6;
    if (g_active_tool == TOOL_INV_ZERO) {
        if (g_mode_sel == 1) return 4;
        if (g_mode_sel == 2) return 3;
        if (g_mode_sel == 3) return 3;
        return 2;
    }
    return mth_get_tool(g_active_tool)->var_count;
}

static int solver_focus_count(void)
{
    if (g_active_tool == TOOL_INTERVAL) return 1 + solver_var_count();
    if (g_active_tool == TOOL_TRIG6)    return (g_mode_sel == TRIG_ANG) ? 2 : 3;
    if (g_active_tool == TOOL_TRIG_EQ)  return 4; /* 0:func, 1:a, 2:b, 3:c */
    return solver_var_count();
}

static int focus_to_input_idx(void)
{
    if (g_active_tool == TOOL_INTERVAL) return (g_focus_var > 0) ? (g_focus_var - 1) : -1;
    if (g_active_tool == TOOL_TRIG6)    return (g_focus_var == 0) ? 0 : -1;
    if (g_active_tool == TOOL_TRIG_EQ)  return (g_focus_var > 0) ? (g_focus_var - 1) : -1;
    return g_focus_var;
}

static const char *solver_var_sym(int idx)
{
    if (g_active_tool == TOOL_SECANT) {
        if (g_mode_sel == 1) {
            static const char * const s[6] = { "a", "b", "c", "d", "x1", "x2" };
            return s[idx];
        }
        if (g_mode_sel == 2) {
            static const char * const s[7] = { "a", "p", "b", "q", "c", "x1", "x2" };
            return s[idx];
        }
        if (g_mode_sel == 3) {
            static const char * const s[6] = { "a", "b", "c", "d", "x1", "x2" };
            return s[idx];
        }
        if (g_mode_sel == 4) {
            static const char * const s[5] = { "a", "b", "c", "x1", "x2" };
            return s[idx];
        }
    }
    if (g_active_tool == TOOL_POLY && g_mode_sel == 1) {
        static const char * const s[9] = { "c1", "p1", "c2", "p2", "c3", "p3", "k", "x1", "x2" };
        return s[idx];
    }
    if (g_active_tool == TOOL_QUAD && g_mode_sel == 1) {
        static const char * const s[4] = { "a", "b", "c", "d" };
        return s[idx];
    }
    if (g_active_tool == TOOL_LOG_EQ) {
        if (g_mode_sel == 3) {
            static const char * const s[4] = { "a", "c", "d", "e" };
            return s[idx];
        }
        if (g_mode_sel == 4) return (idx == 0) ? "n" : "y";
        if (g_mode_sel >= 1) return (idx == 0) ? "b" : "x";
    }
    if ((g_active_tool == TOOL_PARAB_V || g_active_tool == TOOL_PARAB_H) && g_mode_sel == 1) {
        if (idx == 0) return "A";
        if (idx == 1) return "M";
        return "B";
    }
    if ((g_active_tool == TOOL_PARAB_V || g_active_tool == TOOL_PARAB_H) && g_mode_sel == 2) {
        if (idx == 0) return "a";
        if (idx == 1) return "b";
        return "c";
    }
    if (g_active_tool == TOOL_PARAB_REV && g_mode_sel >= 1) {
        if (idx == 0) return "h";
        if (idx == 1) return "k";
        return "d";
    }
    if (g_active_tool == TOOL_DISC && g_mode_sel == 1) {
        static const char * const syms[6] = { "x0", "p", "q", "r", "a", "b" };
        return syms[idx];
    }
    if (g_active_tool == TOOL_DISC && g_mode_sel == 2) {
        static const char * const syms[7] = { "x0", "p", "q", "r", "a", "b", "c" };
        return syms[idx];
    }
    if (g_active_tool == TOOL_EVENODD && g_mode_sel == 1) {
        static const char * const s[7] = { "c1", "p1", "c2", "p2", "c3", "p3", "k" };
        return s[idx];
    }
    if (g_active_tool == TOOL_INV_ZERO && g_mode_sel == 3) {
        static const char * const s[3] = { "a", "n", "c" };
        return s[idx];
    }
    if (g_active_tool == TOOL_COMP) {
        if (g_mode_sel == 1) {
            static const char * const s[6] = { "m", "n", "a", "b", "c", "x" };
            return s[idx];
        }
        if (g_mode_sel == 2) {
            static const char * const s[6] = { "a", "p", "c", "m", "n", "x" };
            return s[idx];
        }
    }
    return mth_get_tool(g_active_tool)->vars[idx].sym;
}

static const char *solver_var_hint_sym(int idx)
{
    if ((g_active_tool == TOOL_SECANT && g_mode_sel == 1) ||
        (g_active_tool == TOOL_POLY && g_mode_sel == 0)) {
        if (idx == 0) return "a:x^3";
        if (idx == 1) return "b:x^2";
        if (idx == 2) return "c:x";
    }
    if (g_active_tool == TOOL_QUAD) {
        if (g_mode_sel == 1) {
            if (idx == 0) return "a:x^3";
            if (idx == 1) return "b:x^2";
            if (idx == 2) return "c:x";
            return "d";
        }
        if (idx == 0) return "a:x^2";
        if (idx == 1) return "b:x";
    }
    if (g_active_tool == TOOL_EVENODD && g_mode_sel == 0) {
        static const char * const s[6] = { "a5:x^5", "a4:x^4", "a3:x^3", "a2:x^2", "a1:x", "a0" };
        return s[idx];
    }
    if (g_active_tool == TOOL_COMP) {
        if (g_mode_sel == 0) {
            if (idx == 0) return "a:x^2";
            if (idx == 1) return "b:x";
            if (idx == 3) return "m:x";
        } else if (g_mode_sel == 1) {
            if (idx == 0) return "m:x";
            if (idx == 2) return "a:x^2";
            if (idx == 3) return "b:x";
        } else if (g_mode_sel == 2) {
            if (idx == 0) return "a:x^p";
            if (idx == 3) return "m:x";
        }
    }
    if (g_active_tool == TOOL_PARAB_V && g_mode_sel == 2) {
        if (idx == 0) return "a:x^2";
        if (idx == 1) return "b:x";
    }
    if (g_active_tool == TOOL_PARAB_H && g_mode_sel == 2) {
        if (idx == 0) return "a:y^2";
        if (idx == 1) return "b:y";
    }
    if (g_active_tool == TOOL_DISC && g_mode_sel == 2) {
        if (idx == 1) return "p:x^2";
        if (idx == 2) return "q:x";
        if (idx == 4) return "a:x^2";
        if (idx == 5) return "b:x";
    }
    if (g_active_tool == TOOL_PARAB_REV && g_mode_sel == 1 && idx == 2) return "y=d";
    if (g_active_tool == TOOL_PARAB_REV && g_mode_sel == 2 && idx == 2) return "x=d";
    return solver_var_sym(idx);
}

static const char *solver_var_def_hint(int idx)
{
    if (g_active_tool == TOOL_SECANT) {
        if (g_mode_sel == 1) return (idx < 4) ? "0" : NULL;
        if (g_mode_sel == 2) {
            static const char * const h[7] = { "0", "4", "0", "2", "0", NULL, NULL };
            return h[idx];
        }
        if (g_mode_sel == 3) {
            static const char * const h[6] = { "1", "1", "0", "0", NULL, NULL };
            return h[idx];
        }
        if (g_mode_sel == 4) {
            static const char * const h[5] = { "1", "1", "0", NULL, NULL };
            return h[idx];
        }
    }
    if (g_active_tool == TOOL_POLY && g_mode_sel == 1) {
        static const char * const h[9] = { "0", "4", "0", "2", "0", "1", "0", NULL, "opt" };
        return h[idx];
    }
    if (g_active_tool == TOOL_QUAD && g_mode_sel == 1) {
        return (idx == 0) ? NULL : "0";
    }
    if (g_active_tool == TOOL_EVENODD && g_mode_sel == 1) {
        static const char * const h[7] = { "0", "4", "0", "2", "0", "1", "0" };
        return h[idx];
    }
    if (g_active_tool == TOOL_PARAB_REV && g_mode_sel >= 1) return NULL;
    if (g_active_tool == TOOL_INV_ZERO && g_mode_sel == 3) {
        if (idx == 0) return "1";
        if (idx == 1) return "3";
        return "0";
    }
    if (g_active_tool == TOOL_COMP) {
        if (g_mode_sel == 2) {
            static const char * const h[6] = { "1", "3", "0", "1", "0", "0" };
            return h[idx];
        }
        return "0";
    }
    if ((g_active_tool == TOOL_PARAB_V || g_active_tool == TOOL_PARAB_H) &&
        g_mode_sel == 1 && idx == 1) return NULL;
    if ((g_active_tool == TOOL_PARAB_V || g_active_tool == TOOL_PARAB_H) &&
        g_mode_sel == 2) return (idx == 0) ? NULL : "0";
    if (g_active_tool == TOOL_DISC && g_mode_sel == 2) {
        return (idx == 0) ? "opt" : "0";
    }
    if (g_active_tool == TOOL_LOG_EQ) {
        if (g_mode_sel == 3) return (idx == 0 || idx == 2) ? "1" : "0";
        if (g_mode_sel == 0) return mth_get_tool(TOOL_LOG_EQ)->vars[idx].def_hint;
        return NULL;
    }
    return mth_get_tool(g_active_tool)->vars[idx].def_hint;
}

static void draw_home(void)
{
    int ar = app_is_arabic();
    int dir = ar ? 2 : 1;
    static const char * const tags[3] = { "[1]", "[2]", "[3]" };
    static const char * const titles_ar[3] = {
        "الحاسبة الكمية الشاملة",
        "الصور والقوانين بالفصول",
        "التعاريف والنظري بالفصول"
    };
    static const char * const titles_en[3] = {
        "Math Solvers (18)",
        "Formula Cards by Chapter",
        "Definitions & Theory"
    };
    static const char * const subs[3] = {
        "18 tools: Ch1-Ch4 incl. Trig Simplifier",
        "9 embedded cards (Ch1 - Ch4)  [F2 direct]",
        "Study rules & definitions (Ch1 - Ch4)"
    };

    r_clear();
    r_draw_header(ar ? "رياضيات شامل" : "Math 3 Complete", "MTHSOLV");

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
                        ttl, strlen(ttl), COL_TEXT, y0, y1, dir);
        r_draw_ascii(22, y0 + 25, subs[i], sel ? COL_RES_TEXT : COL_TEXT_DIM);
    }

    r_draw_fkeybar("Solve", "Cards", "Defs", "", "", "OPEN");
    dupdate();
}

static void draw_solver_list(void)
{
    int ar = app_is_arabic();
    int dir = ar ? 2 : 1;
    int vis = MENU_ROWS_VIS;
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

        /* Pure-LTR chapter tag on left, pure Arabic title on right (strict BiDi) */
        copy_small(g_tmp_buf, sizeof(g_tmp_buf), t->chapter_tag);
        cat_small(g_tmp_buf, sizeof(g_tmp_buf), " #");
        append_int_ascii(g_tmp_buf, sizeof(g_tmp_buf), i + 1);
        int tw = r_draw_ascii(6, y0 + 1, g_tmp_buf, sel ? COL_GOLD : COL_CYAN);

        const char *ttl = m_tool_title(i);
        r_draw_text_box(tw + 6, SCREEN_W - 14, y0 + 1,
                        ttl, strlen(ttl),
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

    int lw = r_draw_ascii_clipped(x0 + 4, y0 + 1, x1 - 3, sym, COL_CYAN);
    const char *disp;
    uint16_t vcol;
    if (val[0] != '\0') {
        disp = val;
        vcol = COL_TEXT;
    } else if (def_hint && def_hint[0]) {
        disp = def_hint;
        vcol = COL_TEXT_DIM;
    } else {
        disp = "";
        vcol = COL_TEXT;
    }

    int text_x = lw + 4;
    int x_max = x1 - 3;
    int avail_w = x_max - text_x - (focused ? 3 : 0);
    if (avail_w < 6) avail_w = 6;
    const char *vis_disp = disp;
    if (val[0] != '\0' && vis_disp[0] != '\0') {
        while (vis_disp[1] != '\0' && r_measure_ascii(vis_disp) > avail_w) {
            vis_disp++;
        }
    }

    int end_x = text_x;
    if (vis_disp[0] != '\0') {
        end_x = r_draw_ascii_clipped(text_x, y0 + 1, x_max, vis_disp, vcol);
    }

    if (focused) {
        int cur_x = end_x + 1;
        if (cur_x < x1 - 2) {
            drect(cur_x, y0 + 3, cur_x + 1, y1 - 3, COL_GOLD);
        }
    }
}

static void draw_echo_strip(int y0)
{
    mth_build_echo_hl(g_active_tool, g_inputs, g_mode_sel, g_quad,
                      focus_to_input_idx(), g_echo_buf, sizeof(g_echo_buf));
    if (g_echo_buf[0] == '\0') return;
    r_draw_box(6, y0, SCREEN_W - 7, y0 + 16, COL_EQ_BG, COL_EQ_BORDER);
    r_draw_ascii_hl(10, y0, g_echo_buf, COL_EQ_TEXT, COL_GOLD);
}

static void draw_result_box(int top_y)
{
    int ar = app_is_arabic();
    int dir = ar ? 2 : 1;
    int bot_y = 203;
    if (!g_has_result) {
        r_draw_box(6, top_y, SCREEN_W - 7, bot_y, COL_CARD_BG, COL_BORDER);
        const char *hint = ar ? "أدخل القيم ثم اضغط زر الحل" : "Enter values, press EXE or F6";
        r_draw_text_box(12, SCREEN_W - 12, top_y + (bot_y - top_y - 16) / 2,
                        hint, strlen(hint), COL_TEXT_DIM, top_y, bot_y, dir);
        return;
    }

    if (!g_res.ok) {
        r_draw_box(6, top_y, SCREEN_W - 7, bot_y, COL_ERR_BG, COL_ERR_BORDER);
        const char *emsg = (!ar && is_utf8_non_ascii(g_res.err_ar))
            ? "Invalid input or domain error" : g_res.err_ar;
        int err_y = top_y + (bot_y - top_y - 16) / 2;
        if (is_utf8_non_ascii(emsg)) {
            r_draw_text_box(12, SCREEN_W - 12, err_y,
                            emsg, strlen(emsg),
                            COL_ERR_TEXT, top_y, bot_y, 2);
        } else {
            int ew = r_measure_ascii(emsg);
            int ex = (SCREEN_W - ew) / 2;
            if (ex < 10) ex = 10;
            r_draw_ascii(ex, err_y, emsg, COL_ERR_TEXT);
        }
        return;
    }

    r_draw_box(6, top_y, SCREEN_W - 7, bot_y, COL_RES_BG, COL_RES_BORDER);

    int box_h = bot_y - top_y - 2;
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
            r_draw_ascii_clipped(10, ry, mid - 2, g_res.lines_left[i], COL_RES_TEXT);
            if (g_res.lines_right[i][0]) {
                uint16_t rc = (g_active_tool == TOOL_TRIG6 && g_mode_sel == TRIG_ANG && i == 3)
                    ? COL_GOLD : COL_RES_TEXT;
                r_draw_ascii_clipped(mid + 4, ry, SCREEN_W - 8, g_res.lines_right[i], rc);
            }
        } else if (g_res.two_col == 2) {
            const char *lhs = g_res.lines_left[i];
            const char *lbl = g_res.lines_right[i];
            if (lhs[0] == '\0' && lbl[0] != '\0') {
                /* Full-width pure Arabic prose line (zero digits/symbols) */
                if (is_utf8_non_ascii(lbl)) {
                    r_draw_text_box(12, SCREEN_W - 12, ry,
                                    lbl, strlen(lbl), COL_RES_TEXT, top_y + 1, bot_y - 1, 2);
                } else {
                    int lw = r_measure_ascii(lbl);
                    int lx = SCREEN_W - 12 - lw;
                    if (lx < 10) lx = 10;
                    r_draw_ascii_clipped(lx, ry, SCREEN_W - 8, lbl, COL_RES_TEXT);
                }
            } else if (lbl[0]) {
                /* Pure LTR math left, pure label right (strict non-overlapping BiDi) */
                if (is_utf8_non_ascii(lbl)) {
                    int lbl_x0 = (g_active_tool == TOOL_INTERVAL && g_mode_sel == 9 && i == 2)
                        ? 326 : 262;
                    r_draw_ascii_clipped(10, ry, lbl_x0 - 4, lhs, COL_RES_TEXT);
                    r_draw_text_box(lbl_x0, SCREEN_W - 10, ry,
                                    lbl, strlen(lbl), COL_GOLD, top_y + 1, bot_y - 1, 2);
                } else {
                    int lw = r_measure_ascii(lbl);
                    int lx = SCREEN_W - 10 - lw;
                    if (lx < 180) lx = 180;
                    r_draw_ascii_clipped(10, ry, lx - 4, lhs, COL_RES_TEXT);
                    r_draw_ascii_clipped(lx, ry, SCREEN_W - 8, lbl, COL_GOLD);
                }
            } else {
                r_draw_ascii_clipped(10, ry, SCREEN_W - 8, lhs, COL_RES_TEXT);
            }
        } else {
            /* Pure LTR single line (e.g. TOOL_COMP) */
            r_draw_ascii_clipped(10, ry, SCREEN_W - 8, g_res.lines_left[i], COL_RES_TEXT);
        }
    }
}

static void draw_mode_picker_overlay(void)
{
    int cnt = mth_get_mode_count(g_active_tool);
    if (cnt < 2) return;
    int ar = app_is_arabic();
    int vis = (cnt < 7) ? cnt : 7;
    int max_top = cnt - vis;
    if (max_top < 0) max_top = 0;
    if (g_mode_picker_sel < 0) g_mode_picker_sel = 0;
    if (g_mode_picker_sel >= cnt) g_mode_picker_sel = cnt - 1;
    if (g_mode_picker_sel < g_mode_picker_top) g_mode_picker_top = g_mode_picker_sel;
    if (g_mode_picker_sel >= g_mode_picker_top + vis) g_mode_picker_top = g_mode_picker_sel - vis + 1;
    if (g_mode_picker_top < 0) g_mode_picker_top = 0;
    if (g_mode_picker_top > max_top) g_mode_picker_top = max_top;

    int x0 = 8;
    int x1 = SCREEN_W - 9;
    int row_h = 18;
    int hdr_h = 20;
    int ftr_h = 16;
    int box_h = hdr_h + vis * row_h + ftr_h + 6;
    int y0 = 20 + (184 - box_h) / 2;
    if (y0 < 20) y0 = 20;
    int y1 = y0 + box_h;

    /* Outer dark-mode popup frame */
    r_draw_box(x0, y0, x1, y1, COL_BG, COL_GOLD);
    drect(x0 + 1, y0 + 1, x1 - 1, y0 + hdr_h, COL_HDR_TEAL);
    drect(x0 + 1, y0 + hdr_h, x1 - 1, y0 + hdr_h, COL_HDR_BORDER);

    /* Header: pure-LTR count left, pure Arabic/EN title right */
    copy_small(g_tmp_buf, sizeof(g_tmp_buf), "Mode ");
    append_int_ascii(g_tmp_buf, sizeof(g_tmp_buf), g_mode_picker_sel + 1);
    cat_small(g_tmp_buf, sizeof(g_tmp_buf), "/");
    append_int_ascii(g_tmp_buf, sizeof(g_tmp_buf), cnt);
    int lw = r_draw_ascii(x0 + 8, y0 + 2, g_tmp_buf, COL_GOLD);
    const char *htitle = mth_get_mode_picker_title(g_active_tool, ar);
    r_draw_text_box(lw + 8, x1 - 8, y0 + 2, htitle, strlen(htitle),
                    COL_TEXT, y0 + 1, y0 + hdr_h, ar ? 2 : 1);

    /* Mode rows */
    int list_y0 = y0 + hdr_h + 3;
    int has_sb = (max_top > 0);
    int rx_max = has_sb ? (x1 - 10) : (x1 - 6);
    int desc_x0 = has_sb ? 222 : 226;

    for (int r = 0; r < vis; r++) {
        int idx = g_mode_picker_top + r;
        if (idx >= cnt) break;
        const MathModeItem *it = mth_get_mode_item(g_active_tool, idx);
        if (!it) continue;
        int ry0 = list_y0 + r * row_h;
        int ry1 = ry0 + row_h - 1;
        int sel = (idx == g_mode_picker_sel);
        int cur = (it->mode_val == g_mode_sel);

        if (sel) {
            drect(x0 + 3, ry0, rx_max, ry1, COL_SEL_GREEN);
            drect(x0 + 3, ry0 + 1, x0 + 5, ry1 - 1, COL_GOLD);
        } else if (cur) {
            drect(x0 + 3, ry0, rx_max, ry1, COL_CARD_BG);
        }

        /* Left: numbered pure-LTR math formula */
        copy_small(g_tmp_buf, sizeof(g_tmp_buf), "");
        append_int_ascii(g_tmp_buf, sizeof(g_tmp_buf), idx + 1);
        cat_small(g_tmp_buf, sizeof(g_tmp_buf), ". ");
        int nx = r_draw_ascii_clipped(x0 + 8, ry0 + 1, desc_x0 - 4, g_tmp_buf,
                                      (sel || cur) ? COL_GOLD : COL_CYAN);
        r_draw_ascii_clipped(nx, ry0 + 1, desc_x0 - 4, it->formula,
                             sel ? COL_RES_TEXT : COL_TEXT);

        /* Right: pure Arabic RTL or concise EN description */
        if (ar) {
            r_draw_text_box(desc_x0, rx_max - 2, ry0 + 1,
                            it->desc_ar, strlen(it->desc_ar),
                            sel ? COL_GOLD : COL_TEXT_DIM, ry0, ry1 + 1, 2);
        } else {
            int dw = r_measure_ascii(it->desc_en);
            int dx = rx_max - 2 - dw;
            if (dx < desc_x0) dx = desc_x0;
            r_draw_ascii_clipped(dx, ry0 + 1, rx_max - 2, it->desc_en,
                                 sel ? COL_GOLD : COL_TEXT_DIM);
        }
    }

    /* Scrollbar for long mode lists (e.g. #4's 14 modes) */
    if (has_sb) {
        int sb_x = x1 - 6;
        int sb_h = vis * row_h;
        drect(sb_x, list_y0, sb_x + 2, list_y0 + sb_h - 1, COL_CARD_BORDER);
        int th_h = (sb_h * vis) / cnt;
        if (th_h < 14) th_h = 14;
        if (th_h > sb_h) th_h = sb_h;
        int th_y = list_y0 + (g_mode_picker_top * (sb_h - th_h)) / max_top;
        drect(sb_x, th_y, sb_x + 2, th_y + th_h - 1, COL_GOLD);
    }

    /* Footer hint strip */
    int fy0 = y1 - ftr_h;
    drect(x0 + 1, fy0, x1 - 1, y1 - 1, COL_BG_BAR);
    drect(x0 + 1, fy0, x1 - 1, fy0, COL_BORDER);
    const char *fhint = has_sb
        ? "UP/DN:Sel  L/R:Page  EXE:OK  EXIT:Back"
        : "UP/DN:Select   EXE:OK   EXIT:Cancel";
    int fw = r_measure_ascii(fhint);
    r_draw_ascii(x0 + (x1 - x0 + 1 - fw) / 2, fy0 + 1, fhint, COL_TEXT_DIM);
}

static void draw_trig_simp_screen(void)
{
    int ar = app_is_arabic();
    int dir = ar ? 2 : 1;
    const MathToolDef *t = mth_get_tool(TOOL_TRIG_SIMP);

    r_clear();
    copy_small(g_hdr_buf, sizeof(g_hdr_buf), t->chapter_tag);
    cat_small(g_hdr_buf, sizeof(g_hdr_buf), " #15");
    r_draw_header(m_tool_title(TOOL_TRIG_SIMP), g_hdr_buf);

    /* Gold concrete exam example (y = 22..38) */
    const char *ex = mth_get_example(TOOL_TRIG_SIMP, 0);
    r_draw_box(6, 22, SCREEN_W - 7, 38, COL_CARD_BG, COL_CARD_BORDER);
    r_draw_ascii_clipped(10, 22, SCREEN_W - 8, ex, COL_GOLD_DIM);

    /* Expression input box (y = 40..62) */
    r_draw_box(6, 40, SCREEN_W - 7, 62, COL_INPUT_ACT, COL_INPUT_FOCUS);
    int avail_w = SCREEN_W - 24;
    const char *vis = g_ts_expr;
    while (vis[0] != '\0' && vis[1] != '\0' && r_measure_ascii(vis) > avail_w) {
        vis++;
        while (((unsigned char)vis[0] & 0xC0) == 0x80) vis++;
    }
    int ex_end = 12;
    if (vis[0] != '\0') {
        ex_end = r_draw_ascii_clipped(12, 43, SCREEN_W - 12, vis, COL_TEXT);
    }
    if (ex_end + 2 < SCREEN_W - 10) {
        drect(ex_end + 1, 44, ex_end + 2, 58, COL_GOLD);
    }

    /* Quick-insert 5x2 palette grid (y = 66..106) */
    int chip_w = 74;
    int chip_gap = 3;
    for (int i = 0; i < 10; i++) {
        int row = i / 5;
        int col = i % 5;
        int x0 = 6 + col * (chip_w + chip_gap);
        int y0 = 66 + row * 20;
        int x1 = x0 + chip_w;
        int y1 = y0 + 18;
        int sel = (i == g_ts_pal_sel);
        r_draw_box(x0, y0, x1, y1,
                   sel ? COL_SEL_GREEN : COL_CARD_BG,
                   sel ? COL_GOLD : COL_BORDER);
        const char *lbl = g_ts_pal[g_ts_pal_page][i];
        int lw = r_measure_ascii(lbl);
        int lx = x0 + (chip_w + 1 - lw) / 2;
        if (lx < x0 + 2) lx = x0 + 2;
        r_draw_ascii_clipped(lx, y0 + 1, x1 - 2, lbl, sel ? COL_GOLD : COL_CYAN);
    }

    /* Result box (y = 110..203) */
    int top_y = 110, bot_y = 203;
    if (!g_ts_has_res) {
        r_draw_box(6, top_y, SCREEN_W - 7, bot_y, COL_CARD_BG, COL_BORDER);
        const char *h = ar ? "ابن العبارة ثم اضغط زر الحل" : "Build trig expr, press EXE or F6";
        r_draw_text_box(12, SCREEN_W - 12, top_y + 28, h, strlen(h), COL_TEXT_DIM, top_y, bot_y, dir);
        copy_small(g_tmp_buf, sizeof(g_tmp_buf), "Keys: sin cos tan x^2 ( ) +-*/ | Tab ");
        append_int_ascii(g_tmp_buf, sizeof(g_tmp_buf), g_ts_pal_page + 1);
        cat_small(g_tmp_buf, sizeof(g_tmp_buf), "/3");
        int hw = r_measure_ascii(g_tmp_buf);
        r_draw_ascii_clipped((SCREEN_W - hw) / 2, top_y + 54, SCREEN_W - 10, g_tmp_buf, COL_CYAN);
    } else if (!g_ts_res.ok) {
        r_draw_box(6, top_y, SCREEN_W - 7, bot_y, COL_ERR_BG, COL_ERR_BORDER);
        const char *em = ar ? g_ts_res.err_ar : "Expression syntax error";
        r_draw_text_box(12, SCREEN_W - 12, top_y + 38, em, strlen(em), COL_ERR_TEXT, top_y, bot_y, dir);
    } else if (g_ts_res.matched) {
        r_draw_box(6, top_y, SCREEN_W - 7, bot_y, COL_RES_BG, COL_RES_BORDER);
        const char *hdr = ar ? "أبسط صورة" : "Simplified";
        r_draw_text_box(12, SCREEN_W - 14, top_y + 16, hdr, strlen(hdr), COL_GOLD, top_y, bot_y, dir);
        int sw = r_measure_ascii(g_ts_res.sym_out);
        int sx = 18;
        if (sw < SCREEN_W - 36) sx = (SCREEN_W - sw) / 2;
        r_draw_ascii_clipped(sx, top_y + 46, SCREEN_W - 12, g_ts_res.sym_out, COL_RES_TEXT);
    } else {
        r_draw_box(6, top_y, SCREEN_W - 7, bot_y, COL_RES_BG, COL_RES_BORDER);
        const char *hdr = ar ? "قيمة عددية عند الزاوية" : "Value at 37 deg";
        r_draw_text_box(12, SCREEN_W - 14, top_y + 16, hdr, strlen(hdr), COL_GOLD, top_y, bot_y, dir);
        copy_small(g_tmp_buf, sizeof(g_tmp_buf), "@37\xC2\xB0 = ");
        format_double(g_ts_res.val_37, g_echo_buf, sizeof(g_echo_buf));
        cat_small(g_tmp_buf, sizeof(g_tmp_buf), g_echo_buf);
        int vw = r_measure_ascii(g_tmp_buf);
        r_draw_ascii_clipped((SCREEN_W - vw) / 2, top_y + 46, SCREEN_W - 12, g_tmp_buf, COL_RES_TEXT);
    }

    r_draw_fkeybar("Ins", "Tab", "\xCE\xB8", "Clr", "Menu", "SOLVE");
    dupdate();
}

static void draw_solver_screen(void)
{
    if (g_active_tool == TOOL_TRIG_SIMP) {
        draw_trig_simp_screen();
        return;
    }
    int ar = app_is_arabic();
    int dir = ar ? 2 : 1;
    const MathToolDef *t = mth_get_tool(g_active_tool);
    const char *mtag = mth_get_mode_tag(g_active_tool, g_mode_sel);

    r_clear();

    /* Top bar: pure-LTR tag + active F4 mode + pure Arabic/EN title */
    copy_small(g_hdr_buf, sizeof(g_hdr_buf), t->chapter_tag);
    cat_small(g_hdr_buf, sizeof(g_hdr_buf), " #");
    append_int_ascii(g_hdr_buf, sizeof(g_hdr_buf), g_active_tool + 1);
    if (mtag && mtag[0]) {
        cat_small(g_hdr_buf, sizeof(g_hdr_buf), " ");
        cat_small(g_hdr_buf, sizeof(g_hdr_buf), mtag);
    }
    r_draw_header(m_tool_title(g_active_tool), g_hdr_buf);

    const char *f4_label = "";
    int res_top = 96;
    int vcnt = solver_var_count();
    int active_in = focus_to_input_idx();

    /* Gold concrete pure-LTR exam example banner (y = 22..38) with active-field highlight */
    const char *ex = mth_get_example_hl(g_active_tool, g_mode_sel, active_in);
    r_draw_box(6, 22, SCREEN_W - 7, 38, COL_CARD_BG, COL_CARD_BORDER);
    r_draw_ascii_hl_pill(10, 22, ex,
                         COL_GOLD_DIM, COL_EX_HL_TEXT, COL_EX_HL_BG, COL_EX_HL_LINE);

    if (g_active_tool == TOOL_INTERVAL) {
        f4_label = "Mode";
        r_draw_box(6, 40, SCREEN_W - 7, 57,
                   (g_focus_var == 0) ? COL_SEL_GREEN : COL_CARD_BG,
                   (g_focus_var == 0) ? COL_SEL_BORDER : COL_INPUT_BORDER);
        copy_small(g_tmp_buf, sizeof(g_tmp_buf), "Mode ");
        cat_small(g_tmp_buf, sizeof(g_tmp_buf), mth_interval_mode_desc(g_mode_sel));
        int mw = r_measure_ascii(g_tmp_buf);
        r_draw_ascii((SCREEN_W - mw) / 2, 41, g_tmp_buf,
                     (g_focus_var == 0) ? COL_GOLD : COL_CYAN);

        /* Active-field description bar (y = 59..75) */
        r_draw_box(6, 59, SCREEN_W - 7, 75, COL_BG_BAR, COL_BORDER);
        int desc_idx = (active_in >= 0) ? active_in : 0;
        const char *dsym = (active_in >= 0) ? t->vars[desc_idx].sym : "F4";
        const char *dtxt = (active_in >= 0)
            ? mth_get_var_desc(g_active_tool, g_mode_sel, desc_idx, ar)
            : (ar ? "اختر نمط الفترة أو المجال" : "Select interval or domain mode");
        r_draw_ascii(10, 59, dsym, COL_CYAN);
        r_draw_text_box(42, SCREEN_W - 10, 59, dtxt, strlen(dtxt), COL_TEXT, 59, 75, dir);

        /* Inputs row (y = 77..96) */
        if (vcnt == 3) {
            int w = 124;
            for (int i = 0; i < 3; i++) {
                int x0 = 6 + i * (w + 6);
                copy_small(g_tmp_buf, sizeof(g_tmp_buf), t->vars[i].sym);
                cat_small(g_tmp_buf, sizeof(g_tmp_buf), "=");
                draw_input_field(x0, 77, x0 + w, 96, g_tmp_buf, g_inputs[i],
                                 (i == 0) ? NULL : "0", (g_focus_var == i + 1));
            }
        } else if (vcnt == 2) {
            int mid = SCREEN_W / 2;
            draw_input_field(6, 77, mid - 2, 96, "a=", g_inputs[0], NULL, (g_focus_var == 1));
            draw_input_field(mid + 2, 77, SCREEN_W - 7, 96, "b=", g_inputs[1],
                             (g_mode_sel >= 10) ? "0" : NULL, (g_focus_var == 2));
        } else if (vcnt == 1) {
            draw_input_field(6, 77, SCREEN_W - 7, 96, "a=", g_inputs[0], NULL, (g_focus_var == 1));
        } else {
            r_draw_box(6, 77, SCREEN_W - 7, 96, COL_CARD_BG, COL_BORDER);
            r_draw_ascii(16, 79, "Domain of any polynomial is all real R", COL_CYAN);
        }
        draw_echo_strip(98);
        res_top = 116;
    } else if (g_active_tool == TOOL_TRIG6) {
        f4_label = "Mode";
        if (g_mode_sel == TRIG_ANG) {
            copy_small(g_tmp_buf, sizeof(g_tmp_buf), "\xCE\xB8\xC2\xB0=");
        } else {
            copy_small(g_tmp_buf, sizeof(g_tmp_buf), mth_trig_name(g_mode_sel));
            cat_small(g_tmp_buf, sizeof(g_tmp_buf), " =");
        }
        draw_input_field(6, 40, 214, 58, g_tmp_buf, g_inputs[0], NULL, (g_focus_var == 0));
        if (g_has_result && g_res.ok) {
            const char *sd_lbl = g_trig_exact ? "S<->D: Exact" : "S<->D: Dec";
            int sw = r_measure_ascii(sd_lbl);
            r_draw_ascii(SCREEN_W - 10 - sw, 41, sd_lbl, g_trig_exact ? COL_GOLD : COL_CYAN);
        } else {
            const char *lbl = (g_mode_sel == TRIG_ANG)
                ? (ar ? "الزاوية بالدرجات" : "Angle in degrees")
                : (ar ? "قيمة النسبة المثلثية" : "Trig ratio value");
            r_draw_text_box(220, SCREEN_W - 8, 41, lbl, strlen(lbl), COL_TEXT_DIM, 40, 58, dir);
        }

        /* 7 pills: sin, cos, tan, csc, sec, cot, ANG (y = 60..77) */
        int fx = 7;
        for (int f = 0; f < 7; f++) {
            int fw = 52;
            int act = (g_mode_sel == f);
            r_draw_box(fx, 60, fx + fw, 77,
                       act ? COL_SEL_GREEN : COL_CARD_BG,
                       act ? COL_SEL_BORDER : ((g_focus_var == 1) ? COL_INPUT_FOCUS : COL_BORDER));
            const char *nm = mth_trig_name(f);
            int nw = r_measure_ascii(nm);
            r_draw_ascii(fx + (fw - nw) / 2, 60, nm,
                         act ? ((f == TRIG_ANG) ? COL_GOLD : COL_RES_TEXT) : COL_TEXT_DIM);
            fx += fw + 3;
        }

        /* Row y = 79..96: exact-15 info strip in ANG mode, or 4 exam-style quadrant pills */
        if (g_mode_sel == TRIG_ANG) {
            r_draw_box(6, 79, SCREEN_W - 7, 96, COL_EQ_BG, COL_EQ_BORDER);
            const char *info = "Exact 15\xC2\xB0 multiples: 0,15,30,45,60,75,90,105...";
            int iw = r_measure_ascii(info);
            r_draw_ascii((SCREEN_W - iw) / 2, 79, info, COL_CYAN);
        } else {
            static const char * const q_labels[4] = {
                "0<\xCE\xB8<90", "90<\xCE\xB8<180", "180<\xCE\xB8<270", "270<\xCE\xB8<360"
            };
            int qx = 6;
            for (int q = 1; q <= 4; q++) {
                int qw = 93;
                int act = (g_quad == q);
                r_draw_box(qx, 79, qx + qw, 96,
                           act ? COL_SEL_GREEN : COL_CARD_BG,
                           act ? COL_SEL_BORDER : ((g_focus_var == 2) ? COL_INPUT_FOCUS : COL_BORDER));
                int qw_t = r_measure_ascii(q_labels[q - 1]);
                r_draw_ascii(qx + (qw - qw_t) / 2, 79, q_labels[q - 1], act ? COL_GOLD : COL_TEXT_DIM);
                qx += qw + 4;
            }
        }
        res_top = 98;
    } else if (g_active_tool == TOOL_TRIG_EQ) {
        f4_label = "Mode";
        int is_q = (g_mode_sel >= 3);
        int fx = 6;
        for (int f = 0; f < 3; f++) {
            int fw = 72;
            int act = ((g_mode_sel % 3) == f);
            r_draw_box(fx, 40, fx + fw, 58,
                       act ? COL_SEL_GREEN : COL_CARD_BG,
                       act ? COL_SEL_BORDER : ((g_focus_var == 0) ? COL_INPUT_FOCUS : COL_BORDER));
            const char *nm = mth_teq_name(f);
            int nw = r_measure_ascii(nm);
            r_draw_ascii(fx + (fw - nw) / 2, 41, nm, act ? COL_GOLD : COL_TEXT_DIM);
            fx += fw + 6;
        }
        r_draw_box(242, 40, SCREEN_W - 7, 58, COL_EQ_BG, is_q ? COL_GOLD : COL_EQ_BORDER);
        const char *mlbl = is_q ? "af^2+bf+c=0" : "a*f+b=c";
        int mlw = r_measure_ascii(mlbl);
        r_draw_ascii(242 + (SCREEN_W - 7 - 242 - mlw) / 2, 41, mlbl, is_q ? COL_GOLD : COL_CYAN);

        int w = 124;
        for (int i = 0; i < 3; i++) {
            int x0 = 6 + i * (w + 6);
            copy_small(g_tmp_buf, sizeof(g_tmp_buf), t->vars[i].sym);
            cat_small(g_tmp_buf, sizeof(g_tmp_buf), "=");
            draw_input_field(x0, 60, x0 + w, 79, g_tmp_buf, g_inputs[i],
                             t->vars[i].def_hint, (g_focus_var == i + 1));
        }
        draw_echo_strip(81);
        res_top = 99;
    } else {
        if (mth_get_mode_count(g_active_tool) >= 2) {
            f4_label = "Mode";
        }

        /* Active-field unabbreviated description bar (y = 39..55) */
        r_draw_box(6, 39, SCREEN_W - 7, 55, COL_BG_BAR, COL_BORDER);
        int desc_idx = (active_in >= 0 && active_in < vcnt) ? active_in : 0;
        const char *dsym = solver_var_hint_sym(desc_idx);
        const char *dtxt = mth_get_var_desc(g_active_tool, g_mode_sel, desc_idx, ar);
        int dsw = r_draw_ascii(10, 39, dsym, COL_CYAN);
        r_draw_text_box(dsw + 8, SCREEN_W - 10, 39, dtxt, strlen(dtxt), COL_TEXT, 39, 55, dir);

        if (g_active_tool == TOOL_DISC && g_mode_sel == 0) {
            /* Grouped piecewise discontinuity layout:
               Row 1: x0 (test point) | P1/P2 formula reference
               Row 2: a1 | b1 (Branch 1)
               Row 3: a2 | b2 (Branch 2) */
            int mid = SCREEN_W / 2;
            draw_input_field(6, 57, mid - 2, 74, "x0=", g_inputs[0], NULL, (g_focus_var == 0));
            r_draw_ascii(mid + 6, 58, "P1=a1x+b1 | P2=a2x+b2", COL_CYAN);
            draw_input_field(6, 75, mid - 2, 92, "a1=", g_inputs[1], "0", (g_focus_var == 1));
            draw_input_field(mid + 2, 75, SCREEN_W - 7, 92, "b1=", g_inputs[2], "0", (g_focus_var == 2));
            draw_input_field(6, 93, mid - 2, 110, "a2=", g_inputs[3], "0", (g_focus_var == 3));
            draw_input_field(mid + 2, 93, SCREEN_W - 7, 110, "b2=", g_inputs[4], "0", (g_focus_var == 4));
            draw_echo_strip(112);
            res_top = 130;
        } else if (vcnt == 9) {
            /* Clean paired layout for #2 Mode 1 (POW):
               Row 1: (c1, p1)  |  (c2, p2)
               Row 2: (c3, p3)  |  k
               Row 3: x1        |  x2 */
            draw_input_field(6,   57,  94, 74, "c1=", g_inputs[0], solver_var_def_hint(0), (g_focus_var == 0));
            draw_input_field(96,  57, 186, 74, "p1=", g_inputs[1], solver_var_def_hint(1), (g_focus_var == 1));
            draw_input_field(198, 57, 292, 74, "c2=", g_inputs[2], solver_var_def_hint(2), (g_focus_var == 2));
            draw_input_field(294, 57, 389, 74, "p2=", g_inputs[3], solver_var_def_hint(3), (g_focus_var == 3));

            draw_input_field(6,   75,  94, 92, "c3=", g_inputs[4], solver_var_def_hint(4), (g_focus_var == 4));
            draw_input_field(96,  75, 186, 92, "p3=", g_inputs[5], solver_var_def_hint(5), (g_focus_var == 5));
            draw_input_field(198, 75, 389, 92, "k=",  g_inputs[6], solver_var_def_hint(6), (g_focus_var == 6));

            int mid = SCREEN_W / 2;
            draw_input_field(6,       93, mid - 2,      110, "x1=", g_inputs[7], solver_var_def_hint(7), (g_focus_var == 7));
            draw_input_field(mid + 2, 93, SCREEN_W - 7, 110, "x2=", g_inputs[8], solver_var_def_hint(8), (g_focus_var == 8));

            draw_echo_strip(112);
            res_top = 130;
        } else if (vcnt == 7 && g_active_tool == TOOL_EVENODD) {
            /* Clean paired layout for #6 Mode 1 (POW): (c1,p1) | (c2,p2) and (c3,p3) | k */
            draw_input_field(6,   57,  94, 75, "c1=", g_inputs[0], solver_var_def_hint(0), (g_focus_var == 0));
            draw_input_field(96,  57, 186, 75, "p1=", g_inputs[1], solver_var_def_hint(1), (g_focus_var == 1));
            draw_input_field(198, 57, 292, 75, "c2=", g_inputs[2], solver_var_def_hint(2), (g_focus_var == 2));
            draw_input_field(294, 57, 389, 75, "p2=", g_inputs[3], solver_var_def_hint(3), (g_focus_var == 3));

            draw_input_field(6,   76,  94, 94, "c3=", g_inputs[4], solver_var_def_hint(4), (g_focus_var == 4));
            draw_input_field(96,  76, 186, 94, "p3=", g_inputs[5], solver_var_def_hint(5), (g_focus_var == 5));
            draw_input_field(198, 76, 389, 94, "k=",  g_inputs[6], solver_var_def_hint(6), (g_focus_var == 6));

            draw_echo_strip(96);
            res_top = 114;
        } else if (vcnt == 7) {
            /* 4 + 3 compact grid for #1 Mode 2 (POW) and #5 Mode 2 (RAT2) */
            int w4 = 93;
            for (int i = 0; i < 4; i++) {
                int x0 = 6 + i * (w4 + 4);
                copy_small(g_tmp_buf, sizeof(g_tmp_buf), solver_var_sym(i));
                cat_small(g_tmp_buf, sizeof(g_tmp_buf), "=");
                draw_input_field(x0, 57, x0 + w4, 75, g_tmp_buf, g_inputs[i],
                                 solver_var_def_hint(i), (g_focus_var == i));
            }
            int w3 = 124;
            for (int i = 0; i < 3; i++) {
                int idx = 4 + i;
                int x0 = 6 + i * (w3 + 6);
                copy_small(g_tmp_buf, sizeof(g_tmp_buf), solver_var_sym(idx));
                cat_small(g_tmp_buf, sizeof(g_tmp_buf), "=");
                draw_input_field(x0, 76, x0 + w3, 94, g_tmp_buf, g_inputs[idx],
                                 solver_var_def_hint(idx), (g_focus_var == idx));
            }
            draw_echo_strip(96);
            res_top = 114;
        } else if (vcnt == 5) {
            /* 3 + 2 compact grid for #1 Mode 4 (FRAC: a,b,c | x1,x2) */
            int w3 = 124;
            for (int i = 0; i < 3; i++) {
                int x0 = 6 + i * (w3 + 6);
                copy_small(g_tmp_buf, sizeof(g_tmp_buf), solver_var_sym(i));
                cat_small(g_tmp_buf, sizeof(g_tmp_buf), "=");
                draw_input_field(x0, 57, x0 + w3, 75, g_tmp_buf, g_inputs[i],
                                 solver_var_def_hint(i), (g_focus_var == i));
            }
            int mid = SCREEN_W / 2;
            for (int i = 0; i < 2; i++) {
                int idx = 3 + i;
                int x0 = (i == 0) ? 6 : (mid + 2);
                int x1 = (i == 0) ? (mid - 2) : (SCREEN_W - 7);
                copy_small(g_tmp_buf, sizeof(g_tmp_buf), solver_var_sym(idx));
                cat_small(g_tmp_buf, sizeof(g_tmp_buf), "=");
                draw_input_field(x0, 76, x1, 94, g_tmp_buf, g_inputs[idx],
                                 solver_var_def_hint(idx), (g_focus_var == idx));
            }
            draw_echo_strip(96);
            res_top = 114;
        } else if (vcnt >= 6) {
            /* 3x2 compact grid (inputs y = 57..110, echo 112..128, res 130..203) */
            int mid = SCREEN_W / 2;
            for (int i = 0; i < vcnt; i++) {
                int row = i / 2;
                int col = i % 2;
                int x0 = (col == 0) ? 6 : (mid + 2);
                int x1 = (col == 0) ? (mid - 2) : (SCREEN_W - 7);
                int y0 = 57 + row * 18;
                int y1 = y0 + 17;
                copy_small(g_tmp_buf, sizeof(g_tmp_buf), solver_var_sym(i));
                cat_small(g_tmp_buf, sizeof(g_tmp_buf), "=");
                draw_input_field(x0, y0, x1, y1, g_tmp_buf, g_inputs[i],
                                 solver_var_def_hint(i), (g_focus_var == i));
            }
            draw_echo_strip(112);
            res_top = 130;
        } else if (vcnt == 4) {
            /* 2x2 compact grid (inputs y = 57..94, echo 96..112, res 114..203) */
            int mid = SCREEN_W / 2;
            for (int i = 0; i < 4; i++) {
                int row = i / 2;
                int col = i % 2;
                int x0 = (col == 0) ? 6 : (mid + 2);
                int x1 = (col == 0) ? (mid - 2) : (SCREEN_W - 7);
                int y0 = 57 + row * 19;
                int y1 = y0 + 18;
                copy_small(g_tmp_buf, sizeof(g_tmp_buf), solver_var_sym(i));
                cat_small(g_tmp_buf, sizeof(g_tmp_buf), "=");
                draw_input_field(x0, y0, x1, y1, g_tmp_buf, g_inputs[i],
                                 solver_var_def_hint(i), (g_focus_var == i));
            }
            draw_echo_strip(96);
            res_top = 114;
        } else if (vcnt == 3) {
            /* 1x3 horizontal row (inputs y = 57..76, echo 78..94, res 96..203) */
            int w = 124;
            for (int i = 0; i < 3; i++) {
                int x0 = 6 + i * (w + 6);
                copy_small(g_tmp_buf, sizeof(g_tmp_buf), solver_var_sym(i));
                cat_small(g_tmp_buf, sizeof(g_tmp_buf), "=");
                draw_input_field(x0, 57, x0 + w, 76, g_tmp_buf, g_inputs[i],
                                 solver_var_def_hint(i), (g_focus_var == i));
            }
            draw_echo_strip(78);
            res_top = 96;
        } else {
            /* 1x2 horizontal row (inputs y = 57..76, echo 78..94, res 96..203) */
            int mid = SCREEN_W / 2;
            for (int i = 0; i < 2; i++) {
                int x0 = (i == 0) ? 6 : (mid + 2);
                int x1 = (i == 0) ? (mid - 2) : (SCREEN_W - 7);
                copy_small(g_tmp_buf, sizeof(g_tmp_buf), solver_var_sym(i));
                cat_small(g_tmp_buf, sizeof(g_tmp_buf), "=");
                draw_input_field(x0, 57, x1, 76, g_tmp_buf, g_inputs[i],
                                 solver_var_def_hint(i), (g_focus_var == i));
            }
            draw_echo_strip(78);
            res_top = 96;
        }
    }

    draw_result_box(res_top);
    if (g_mode_picker_open) {
        draw_mode_picker_overlay();
        r_draw_fkeybar("", "", "", "Back", "", "OK");
    } else {
        r_draw_fkeybar("Clr", "(-)", "/", f4_label, "Menu", "SOLVE");
    }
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
                            COL_GOLD, MENU_TOP, MENU_BOTTOM, ar ? 2 : 1);
        } else if (ar && line[0] == '@') {
            /* Pure-LTR formula line */
            r_draw_ascii(12, y, line + 1, COL_CYAN);
        } else if (ar) {
            const char *bar = strrchr(line, '|');
            if (bar) {
                /* Split PURE_LTR|PURE_ARABIC with zero BiDi mixing */
                int llen = (int)(bar - line);
                if (llen >= (int)sizeof(g_tmp_buf)) llen = (int)sizeof(g_tmp_buf) - 1;
                for (int i = 0; i < llen; i++) g_tmp_buf[i] = line[i];
                g_tmp_buf[llen] = '\0';
                r_draw_ascii(10, y, g_tmp_buf, COL_CYAN);
                const char *rhs = bar + 1;
                r_draw_text_box(148, SCREEN_W - 10, y, rhs, strlen(rhs),
                                COL_TEXT, MENU_TOP, MENU_BOTTOM, 2);
            } else {
                r_draw_text_box(10, SCREEN_W - 10, y, line, strlen(line),
                                COL_TEXT, MENU_TOP, MENU_BOTTOM, 2);
            }
        } else {
            r_draw_ascii(10, y, line, COL_TEXT);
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

static void cycle_f4_mode(int dir)
{
    if (g_active_tool == TOOL_SECANT) {
        g_mode_sel = (g_mode_sel + dir + 5) % 5;
    } else if (g_active_tool == TOOL_POLY) {
        g_mode_sel = (g_mode_sel + dir + 2) % 2;
    } else if (g_active_tool == TOOL_QUAD) {
        g_mode_sel = (g_mode_sel + dir + 2) % 2;
    } else if (g_active_tool == TOOL_INTERVAL) {
        g_mode_sel = ((g_mode_sel - 1) + dir + 14) % 14 + 1;
    } else if (g_active_tool == TOOL_LOG_EQ) {
        g_mode_sel = (g_mode_sel + dir + 5) % 5;
    } else if (g_active_tool == TOOL_PARAB_V || g_active_tool == TOOL_PARAB_H) {
        g_mode_sel = (g_mode_sel + dir + 3) % 3;
    } else if (g_active_tool == TOOL_PARAB_REV) {
        g_mode_sel = (g_mode_sel + dir + 3) % 3;
    } else if (g_active_tool == TOOL_DISC) {
        g_mode_sel = (g_mode_sel + dir + 3) % 3;
    } else if (g_active_tool == TOOL_EVENODD) {
        g_mode_sel = (g_mode_sel + dir + 2) % 2;
    } else if (g_active_tool == TOOL_INV_ZERO) {
        g_mode_sel = (g_mode_sel + dir + 4) % 4;
    } else if (g_active_tool == TOOL_COMP) {
        g_mode_sel = (g_mode_sel + dir + 3) % 3;
    } else if (g_active_tool == TOOL_TRIG6) {
        g_mode_sel = (g_mode_sel + dir + 7) % 7;
        if (g_mode_sel == TRIG_ANG) g_trig_exact = 1;
    } else if (g_active_tool == TOOL_TRIG_EQ) {
        /* Toggle Linear (0..2) <-> Quadratic (3..5) while preserving sin/cos/tan */
        g_mode_sel = (g_mode_sel + 3) % 6;
    } else {
        return;
    }
    /* Auto-clear stale inputs & result on F4 mode switch */
    clear_inputs();
}

static void handle_trig_simp_key(int k)
{
    if (k == KEY_EXIT) {
        g_screen = SCREEN_SOLVER_LIST;
        return;
    }
    if (k == KEY_F5) {
        g_screen = SCREEN_HOME;
        return;
    }
    if (k == KEY_F4 || k == KEY_ACON) {
        ts_clear();
        return;
    }
    if (k == KEY_DEL) {
        ts_pop_tok();
        return;
    }
    if (k == KEY_F6 || k == KEY_EXE) {
        trig_simp_solve(g_ts_expr, &g_ts_res);
        g_ts_has_res = 1;
        return;
    }
    if (k == KEY_F1) {
        ts_push_tok(g_ts_pal[g_ts_pal_page][g_ts_pal_sel]);
        return;
    }
    if (k == KEY_F2) {
        g_ts_pal_page = (g_ts_pal_page + 1) % 3;
        return;
    }
    if (k == KEY_F3) {
        ts_push_tok("\xCE\xB8");
        return;
    }
    if (k == KEY_LEFT) {
        g_ts_pal_sel = (g_ts_pal_sel + 9) % 10;
        return;
    }
    if (k == KEY_RIGHT) {
        g_ts_pal_sel = (g_ts_pal_sel + 1) % 10;
        return;
    }
    if (k == KEY_UP || k == KEY_DOWN) {
        g_ts_pal_sel = (g_ts_pal_sel + 5) % 10;
        return;
    }

    int d = key_to_digit(k);
    if (d) {
        char db[2] = { (char)d, '\0' };
        ts_push_tok(db);
        return;
    }
    switch (k) {
    case KEY_SIN:    ts_push_tok("sin(\xCE\xB8)"); break;
    case KEY_COS:    ts_push_tok("cos(\xCE\xB8)"); break;
    case KEY_TAN:    ts_push_tok("tan(\xCE\xB8)"); break;
    case KEY_SQUARE: ts_push_tok("\xC2\xB2");      break;
    case KEY_ADD:    ts_push_tok("+");             break;
    case KEY_SUB:
    case KEY_NEG:    ts_push_tok("-");             break;
    case KEY_MUL:    ts_push_tok("*");             break;
    case KEY_DIV:
    case KEY_FRAC:   ts_push_tok("/");             break;
    case KEY_LEFTP:  ts_push_tok("(");             break;
    case KEY_RIGHTP: ts_push_tok(")");             break;
    case KEY_DOT:    ts_push_tok(".");             break;
    default: break;
    }
}

static void handle_solver_key(int k)
{
    if (g_active_tool == TOOL_TRIG_SIMP) {
        handle_trig_simp_key(k);
        return;
    }
    if (g_mode_picker_open) {
        int cnt = mth_get_mode_count(g_active_tool);
        if (cnt < 2) {
            g_mode_picker_open = 0;
            return;
        }
        if (k == KEY_EXIT || k == KEY_F4) {
            g_mode_picker_open = 0;
            return;
        }
        if (k == KEY_UP) {
            g_mode_picker_sel = (g_mode_picker_sel + cnt - 1) % cnt;
            return;
        }
        if (k == KEY_DOWN) {
            g_mode_picker_sel = (g_mode_picker_sel + 1) % cnt;
            return;
        }
        if (k == KEY_LEFT) {
            g_mode_picker_sel -= 7;
            if (g_mode_picker_sel < 0) g_mode_picker_sel = 0;
            return;
        }
        if (k == KEY_RIGHT) {
            g_mode_picker_sel += 7;
            if (g_mode_picker_sel >= cnt) g_mode_picker_sel = cnt - 1;
            return;
        }
        if (k == KEY_EXE || k == KEY_F6) {
            const MathModeItem *it = mth_get_mode_item(g_active_tool, g_mode_picker_sel);
            g_mode_picker_open = 0;
            if (it && it->mode_val != g_mode_sel) {
                g_mode_sel = it->mode_val;
                if (g_active_tool == TOOL_TRIG6 && g_mode_sel == TRIG_ANG) g_trig_exact = 1;
                clear_inputs();
            }
            return;
        }
        return;
    }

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
        open_mode_picker();
        return;
    }

    if (k == KEY_LEFT || k == KEY_RIGHT) {
        int dir = (k == KEY_RIGHT) ? 1 : -1;
        if (g_active_tool == TOOL_INTERVAL && g_focus_var == 0) {
            cycle_f4_mode(dir);
            return;
        }
        if (g_active_tool == TOOL_TRIG6 && g_focus_var == 1) {
            int was_ang = (g_mode_sel == TRIG_ANG);
            g_mode_sel = (g_mode_sel + dir + 7) % 7;
            if ((g_mode_sel == TRIG_ANG) != was_ang) {
                g_inputs[0][0] = '\0';
                g_input_len[0] = 0;
                if (g_mode_sel == TRIG_ANG) g_trig_exact = 1;
            }
            g_has_result = 0;
            return;
        }
        if (g_active_tool == TOOL_TRIG6 && g_focus_var == 2) {
            g_quad = ((g_quad - 1) + dir + 4) % 4 + 1;
            g_has_result = 0;
            return;
        }
        if (g_active_tool == TOOL_TRIG_EQ && g_focus_var == 0) {
            int base = (g_mode_sel >= 3) ? 3 : 0;
            int fid = ((g_mode_sel % 3) + dir + 3) % 3;
            g_mode_sel = base + fid;
            g_has_result = 0;
            return;
        }
        g_focus_var = (g_focus_var + dir + fcnt) % fcnt;
        return;
    }

    int in_idx = focus_to_input_idx();
    if (in_idx < 0) {
        int d = key_to_digit(k);
        if (d) {
            if (g_active_tool == TOOL_INTERVAL) {
                g_mode_sel = (d == '0') ? 10 : (d - '0');
                clear_inputs();
            } else if (g_active_tool == TOOL_TRIG6 && g_focus_var == 1 && d >= '1' && d <= '7') {
                int was_ang = (g_mode_sel == TRIG_ANG);
                g_mode_sel = d - '1';
                if ((g_mode_sel == TRIG_ANG) != was_ang) {
                    g_inputs[0][0] = '\0';
                    g_input_len[0] = 0;
                    if (g_mode_sel == TRIG_ANG) g_trig_exact = 1;
                }
                g_has_result = 0;
            } else if (g_active_tool == TOOL_TRIG6 && g_focus_var == 2 && d >= '1' && d <= '4') {
                g_quad = d - '0';
                g_has_result = 0;
            } else if (g_active_tool == TOOL_TRIG_EQ && d >= '1' && d <= '3') {
                int base = (g_mode_sel >= 3) ? 3 : 0;
                g_mode_sel = base + (d - '1');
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
    if (k == KEY_F3 || k == KEY_DIV || k == KEY_FRAC) {
        input_push_char(in_idx, '/');
        return;
    }
    if (k == KEY_F2 || k == KEY_NEG || k == KEY_SUB) {
        input_push_char(in_idx, '-');
        return;
    }
    if (k == KEY_EXP) {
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
        g_mode_picker_open = 0;
        clear_inputs();
        ts_clear();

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
