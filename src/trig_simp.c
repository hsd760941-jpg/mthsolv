#include "trig_simp.h"
#include <math.h>
#include <string.h>

#define TS_PI        3.14159265358979323846
#define TS_MAX_DEPTH 16
#define TS_EPS       1e-12

#define TS_THETA "\xCE\xB8"
#define TS_SUP2  "\xC2\xB2"

/* File-scope static BSS parser state (SH-4A < 512 B stack rule). */
static const char *ts_p = NULL;
static double      ts_deg = 0.0;
static int         ts_err = 0;   /* 0 = ok, 1 = syntax error, 2 = math/singularity */
static int         ts_depth = 0;

static double      ts_vals[3];
static double      ts_angs[3];

static void ts_set_str(char *dst, int dst_sz, const char *src)
{
    int i = 0;
    if (src) {
        while (src[i] != '\0' && i + 1 < dst_sz) {
            dst[i] = src[i];
            i++;
        }
    }
    dst[i] = '\0';
}

static void ts_skip_ws(void)
{
    while (*ts_p == ' ' || *ts_p == '\t') ts_p++;
}

static int ts_match_lit(const char *lit)
{
    const char *p = ts_p;
    int i = 0;
    while (lit[i] != '\0') {
        if (p[i] != lit[i]) return 0;
        i++;
    }
    ts_p = p + i;
    return 1;
}

static int ts_peek_theta(const char *p)
{
    if (p[0] == 'x' || p[0] == 't') return 1;
    if ((unsigned char)p[0] == 0xCE && (unsigned char)p[1] == 0xB8) return 2;
    return 0;
}

static int ts_peek_trig(const char *p)
{
    if (strncmp(p, "sin", 3) == 0) return 1;
    if (strncmp(p, "cos", 3) == 0) return 2;
    if (strncmp(p, "tan", 3) == 0) return 3;
    if (strncmp(p, "csc", 3) == 0) return 4;
    if (strncmp(p, "sec", 3) == 0) return 5;
    if (strncmp(p, "cot", 3) == 0) return 6;
    return 0;
}

static int ts_starts_primary(void)
{
    ts_skip_ws();
    char c = *ts_p;
    if (c == '(') return 1;
    if (ts_peek_theta(ts_p) > 0) return 1;
    if (ts_peek_trig(ts_p) > 0) return 1;
    return 0;
}

static int ts_consume_sup2(void)
{
    ts_skip_ws();
    if ((unsigned char)ts_p[0] == 0xC2 && (unsigned char)ts_p[1] == 0xB2) {
        ts_p += 2;
        return 1;
    }
    if (ts_p[0] == '^' && ts_p[1] == '2' && (ts_p[2] < '0' || ts_p[2] > '9')) {
        ts_p += 2;
        return 1;
    }
    return 0;
}

static double ts_eval_trig(int fn, double arg_deg)
{
    double r = arg_deg * TS_PI / 180.0;
    double s = sin(r);
    double c = cos(r);
    switch (fn) {
    case 1: return s;
    case 2: return c;
    case 3:
        if (fabs(c) < TS_EPS) { ts_err = 2; return 0.0; }
        return s / c;
    case 4:
        if (fabs(s) < TS_EPS) { ts_err = 2; return 0.0; }
        return 1.0 / s;
    case 5:
        if (fabs(c) < TS_EPS) { ts_err = 2; return 0.0; }
        return 1.0 / c;
    case 6:
        if (fabs(s) < TS_EPS) { ts_err = 2; return 0.0; }
        return c / s;
    default:
        ts_err = 1;
        return 0.0;
    }
}

static double ts_parse_expr(void);

static double ts_parse_number(void)
{
    double v = 0.0;
    int has_digit = 0;
    while (*ts_p >= '0' && *ts_p <= '9') {
        v = v * 10.0 + (double)(*ts_p - '0');
        ts_p++;
        has_digit = 1;
    }
    if (*ts_p == '.') {
        ts_p++;
        double f = 0.1;
        while (*ts_p >= '0' && *ts_p <= '9') {
            v += (double)(*ts_p - '0') * f;
            f *= 0.1;
            ts_p++;
            has_digit = 1;
        }
    }
    if (!has_digit) {
        ts_err = 1;
        return 0.0;
    }
    return v;
}

static double ts_parse_primary(void)
{
    if (ts_err != 0) return 0.0;
    if (++ts_depth > TS_MAX_DEPTH) {
        ts_err = 1;
        ts_depth--;
        return 0.0;
    }

    ts_skip_ws();
    double val = 0.0;

    if (*ts_p == '(') {
        ts_p++;
        val = ts_parse_expr();
        ts_skip_ws();
        if (ts_err == 0 && *ts_p == ')') {
            ts_p++;
        } else if (ts_err == 0) {
            ts_err = 1;
        }
    } else if ((*ts_p >= '0' && *ts_p <= '9') || *ts_p == '.') {
        val = ts_parse_number();
    } else if (ts_peek_theta(ts_p) > 0) {
        ts_p += ts_peek_theta(ts_p);
        val = ts_deg;
    } else {
        int fn = ts_peek_trig(ts_p);
        if (fn > 0) {
            ts_p += 3;
            int sq = ts_consume_sup2();
            ts_skip_ws();
            if (*ts_p != '(') {
                ts_err = 1;
            } else {
                ts_p++;
                double arg = ts_parse_expr();
                ts_skip_ws();
                if (ts_err == 0 && *ts_p == ')') {
                    ts_p++;
                    val = ts_eval_trig(fn, arg);
                    if (ts_err == 0 && sq) val = val * val;
                } else if (ts_err == 0) {
                    ts_err = 1;
                }
            }
        } else {
            ts_err = 1;
        }
    }

    ts_depth--;
    return val;
}

static double ts_parse_power(void)
{
    double v = ts_parse_primary();
    while (ts_err == 0 && ts_consume_sup2()) {
        v = v * v;
    }
    return v;
}

static double ts_parse_unary(void)
{
    ts_skip_ws();
    if (*ts_p == '+') {
        ts_p++;
        return ts_parse_unary();
    }
    if (*ts_p == '-') {
        ts_p++;
        return -ts_parse_unary();
    }
    return ts_parse_power();
}

static double ts_parse_term(void)
{
    double left = ts_parse_unary();
    while (ts_err == 0) {
        ts_skip_ws();
        if (*ts_p == '*') {
            ts_p++;
            double right = ts_parse_unary();
            left *= right;
        } else if (ts_match_lit("\xC3\x97")) {
            double right = ts_parse_unary();
            left *= right;
        } else if (*ts_p == '/') {
            ts_p++;
            double right = ts_parse_unary();
            if (ts_err == 0) {
                if (fabs(right) < TS_EPS) {
                    ts_err = 2;
                    return 0.0;
                }
                left /= right;
            }
        } else if (ts_match_lit("\xC3\xB7")) {
            double right = ts_parse_unary();
            if (ts_err == 0) {
                if (fabs(right) < TS_EPS) {
                    ts_err = 2;
                    return 0.0;
                }
                left /= right;
            }
        } else if (ts_starts_primary()) {
            double right = ts_parse_power();
            left *= right;
        } else {
            break;
        }
    }
    return left;
}

static double ts_parse_expr(void)
{
    double left = ts_parse_term();
    while (ts_err == 0) {
        ts_skip_ws();
        if (*ts_p == '+') {
            ts_p++;
            left += ts_parse_term();
        } else if (*ts_p == '-') {
            ts_p++;
            left -= ts_parse_term();
        } else {
            break;
        }
    }
    return left;
}

int trig_simp_eval(const char *expr, double deg, double *out_val)
{
    if (!expr || expr[0] == '\0' || !out_val) {
        ts_err = 1;
        return 0;
    }
    ts_p = expr;
    ts_deg = deg;
    ts_err = 0;
    ts_depth = 0;
    double v = ts_parse_expr();
    ts_skip_ws();
    if (ts_err != 0) return 0;
    if (*ts_p != '\0') {
        ts_err = 1;
        return 0;
    }
    if (!isfinite(v)) {
        ts_err = 2;
        return 0;
    }
    *out_val = (fabs(v) < 1e-12) ? 0.0 : v;
    return 1;
}

/* 45 canonical symbolic trig forms */
enum {
    CID_ZERO = 0, CID_ONE, CID_NEG1, CID_TWO, CID_NEG2, CID_HALF, CID_NEGHALF,
    CID_SIN, CID_NSIN, CID_COS, CID_NCOS, CID_TAN, CID_NTAN,
    CID_CSC, CID_NCSC, CID_SEC, CID_NSEC, CID_COT, CID_NCOT,
    CID_SIN2, CID_NSIN2, CID_COS2, CID_NCOS2, CID_TAN2, CID_NTAN2,
    CID_CSC2, CID_NCSC2, CID_SEC2, CID_NSEC2, CID_COT2, CID_NCOT2,
    CID_SIN2T, CID_NSIN2T, CID_COS2T, CID_NCOS2T, CID_TAN2T, CID_NTAN2T,
    CID_2SIN, CID_2COS, CID_2SEC, CID_2CSC,
    CID_SINCOS, CID_NSINCOS, CID_SECTAN, CID_CSCCOT,
    CID_COUNT
};

static const char * const ts_canon_names[CID_COUNT] = {
    "0", "1", "-1", "2", "-2", "1/2", "-1/2",
    "sin(" TS_THETA ")", "-sin(" TS_THETA ")",
    "cos(" TS_THETA ")", "-cos(" TS_THETA ")",
    "tan(" TS_THETA ")", "-tan(" TS_THETA ")",
    "csc(" TS_THETA ")", "-csc(" TS_THETA ")",
    "sec(" TS_THETA ")", "-sec(" TS_THETA ")",
    "cot(" TS_THETA ")", "-cot(" TS_THETA ")",
    "sin" TS_SUP2 "(" TS_THETA ")", "-sin" TS_SUP2 "(" TS_THETA ")",
    "cos" TS_SUP2 "(" TS_THETA ")", "-cos" TS_SUP2 "(" TS_THETA ")",
    "tan" TS_SUP2 "(" TS_THETA ")", "-tan" TS_SUP2 "(" TS_THETA ")",
    "csc" TS_SUP2 "(" TS_THETA ")", "-csc" TS_SUP2 "(" TS_THETA ")",
    "sec" TS_SUP2 "(" TS_THETA ")", "-sec" TS_SUP2 "(" TS_THETA ")",
    "cot" TS_SUP2 "(" TS_THETA ")", "-cot" TS_SUP2 "(" TS_THETA ")",
    "sin(2" TS_THETA ")", "-sin(2" TS_THETA ")",
    "cos(2" TS_THETA ")", "-cos(2" TS_THETA ")",
    "tan(2" TS_THETA ")", "-tan(2" TS_THETA ")",
    "2sin(" TS_THETA ")", "2cos(" TS_THETA ")",
    "2sec(" TS_THETA ")", "2csc(" TS_THETA ")",
    "sin(" TS_THETA ")cos(" TS_THETA ")", "-sin(" TS_THETA ")cos(" TS_THETA ")",
    "sec(" TS_THETA ")tan(" TS_THETA ")", "csc(" TS_THETA ")cot(" TS_THETA ")"
};

static double ts_eval_canon(int id, double deg)
{
    double r = deg * TS_PI / 180.0;
    double s = sin(r);
    double c = cos(r);
    double t = s / c;
    double cs = 1.0 / s;
    double sc = 1.0 / c;
    double ct = c / s;
    double r2 = 2.0 * r;

    switch (id) {
    case CID_ZERO:    return 0.0;
    case CID_ONE:     return 1.0;
    case CID_NEG1:    return -1.0;
    case CID_TWO:     return 2.0;
    case CID_NEG2:    return -2.0;
    case CID_HALF:    return 0.5;
    case CID_NEGHALF: return -0.5;
    case CID_SIN:     return s;
    case CID_NSIN:    return -s;
    case CID_COS:     return c;
    case CID_NCOS:    return -c;
    case CID_TAN:     return t;
    case CID_NTAN:    return -t;
    case CID_CSC:     return cs;
    case CID_NCSC:    return -cs;
    case CID_SEC:     return sc;
    case CID_NSEC:    return -sc;
    case CID_COT:     return ct;
    case CID_NCOT:    return -ct;
    case CID_SIN2:    return s * s;
    case CID_NSIN2:   return -s * s;
    case CID_COS2:    return c * c;
    case CID_NCOS2:   return -c * c;
    case CID_TAN2:    return t * t;
    case CID_NTAN2:   return -t * t;
    case CID_CSC2:    return cs * cs;
    case CID_NCSC2:   return -cs * cs;
    case CID_SEC2:    return sc * sc;
    case CID_NSEC2:   return -sc * sc;
    case CID_COT2:    return ct * ct;
    case CID_NCOT2:   return -ct * ct;
    case CID_SIN2T:   return sin(r2);
    case CID_NSIN2T:  return -sin(r2);
    case CID_COS2T:   return cos(r2);
    case CID_NCOS2T:  return -cos(r2);
    case CID_TAN2T:   return tan(r2);
    case CID_NTAN2T:  return -tan(r2);
    case CID_2SIN:    return 2.0 * s;
    case CID_2COS:    return 2.0 * c;
    case CID_2SEC:    return 2.0 * sc;
    case CID_2CSC:    return 2.0 * cs;
    case CID_SINCOS:  return s * c;
    case CID_NSINCOS: return -s * c;
    case CID_SECTAN:  return sc * t;
    case CID_CSCCOT:  return cs * ct;
    default:          return 0.0;
    }
}

void trig_simp_solve(const char *expr, TrigSimpRes *res)
{
    if (!res) return;
    res->ok = 0;
    res->matched = 0;
    res->sym_out[0] = '\0';
    res->val_37 = 0.0;
    res->err_ar[0] = '\0';

    if (!expr || expr[0] == '\0') {
        ts_set_str(res->err_ar, sizeof(res->err_ar), "خطأ في صيغة العبارة");
        return;
    }

    static const double test_pool[6] = { 23.0, 37.0, 53.0, 67.0, 71.0, 19.0 };
    int got = 0;
    int got_37 = 0;
    double val_37 = 0.0;

    for (int i = 0; i < 6 && got < 3; i++) {
        double v = 0.0;
        if (trig_simp_eval(expr, test_pool[i], &v)) {
            ts_angs[got] = test_pool[i];
            ts_vals[got] = v;
            if (fabs(test_pool[i] - 37.0) < 1e-9) {
                got_37 = 1;
                val_37 = v;
            }
            got++;
        } else if (ts_err == 1) {
            ts_set_str(res->err_ar, sizeof(res->err_ar), "خطأ في صيغة العبارة");
            return;
        }
    }

    if (got < 3) {
        ts_set_str(res->err_ar, sizeof(res->err_ar), "خطأ في صيغة العبارة");
        return;
    }

    res->ok = 1;
    res->val_37 = got_37 ? val_37 : ts_vals[0];

    for (int cid = 0; cid < CID_COUNT; cid++) {
        int match = 1;
        for (int k = 0; k < 3; k++) {
            double cv = ts_eval_canon(cid, ts_angs[k]);
            if (!isfinite(cv)) { match = 0; break; }
            double scale = fabs(cv);
            if (scale < 1.0) scale = 1.0;
            if (fabs(ts_vals[k] - cv) > 1e-6 * scale) {
                match = 0;
                break;
            }
        }
        if (match) {
            res->matched = 1;
            ts_set_str(res->sym_out, sizeof(res->sym_out), ts_canon_names[cid]);
            return;
        }
    }
}
