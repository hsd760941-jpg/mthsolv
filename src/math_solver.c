#include "math_solver.h"
#include "numfmt.h"
#include <math.h>
#include <string.h>

static const MathToolDef g_tools[MTH_TOOL_COUNT] = {
    {
        "ف1", "Ch1",
        "متوسط معدل التغير (نقطتان)",
        "m = (y2 - y1) / (x2 - x1)",
        4,
        {
            { "x1", "إحداثي x1", NULL },
            { "y1", "إحداثي y1", NULL },
            { "x2", "إحداثي x2", NULL },
            { "y2", "إحداثي y2", NULL }
        }
    },
    {
        "ف1", "Ch1",
        "كثيرة الحدود (تعويض/تماثل/تغير)",
        "f(x) = a*x^3 + b*x^2 + c*x + d",
        6,
        {
            { "a",  "معامل x3", "0"   },
            { "b",  "معامل x2", "0"   },
            { "c",  "معامل x",  "0"   },
            { "d",  "الحد الثابت", "0" },
            { "x1", "القيمة x1", NULL  },
            { "x2", "x2 اختياري", "opt" }
        }
    },
    {
        "ف1", "Ch1",
        "المعادلة التربيعية + العظمى/الصغرى",
        "a*x^2 + b*x + c = 0   (a != 0)",
        3,
        {
            { "a", "معامل x2", NULL },
            { "b", "معامل x",  "0"  },
            { "c", "الثابت",   "0"  }
        }
    },
    {
        "ف1", "Ch1",
        "محوّل الفترات ومجال الجذر",
        "Intervals (1..9) & sqrt(ax+b) (10)",
        2,
        {
            { "a", "القيمة a", NULL },
            { "b", "القيمة b", "opt" }
        }
    },
    {
        "ف2", "Ch2",
        "الربح المركب",
        "A = P * (1 + r/n)^(n*t)",
        4,
        {
            { "P", "رأس المال",  NULL },
            { "r", "النسبة %/dec", NULL },
            { "n", "الإضافات/سنة", NULL },
            { "t", "السنوات",    NULL }
        }
    },
    {
        "ف2", "Ch2",
        "لوغاريتم بأي أساس",
        "y = log_a(x) = log(x) / log(a)",
        2,
        {
            { "a", "الأساس a", NULL },
            { "x", "العدد x",  NULL }
        }
    },
    {
        "ف2", "Ch2",
        "معادلة أسية شاملة",
        "a^(p*x + q) = b^(r*x + s)",
        6,
        {
            { "a", "الأساس a", NULL },
            { "p", "معامل p",  "1"  },
            { "q", "الثابت q", "0"  },
            { "b", "الأساس b", NULL },
            { "r", "معامل r",  "0"  },
            { "s", "الثابت s", "1"  }
        }
    },
    {
        "ف2", "Ch2",
        "معادلة لوغاريتمية",
        "log_b(a*x + c) = k",
        4,
        {
            { "b", "الأساس b", NULL },
            { "a", "معامل x",  "1"  },
            { "c", "الثابت c", "0"  },
            { "k", "الطرف k",  NULL }
        }
    },
    {
        "ف3", "Ch3",
        "الدوال المثلثية الـ6 + ضعف الزاوية",
        "sin/cos/tan/csc/sec/cot + 2t",
        1,
        {
            { "v", "قيمة النسبة", NULL }
        }
    },
    {
        "ف3", "Ch3",
        "حل المعادلة المثلثية",
        "a * f(t) + b = c   (0 <= t < 360)",
        3,
        {
            { "a", "المعامل a", "1" },
            { "b", "الثابت b",  "0" },
            { "c", "الطرف c",   "0" }
        }
    },
    {
        "ف4", "Ch4",
        "القطع المكافئ الرأسي (مباشر)",
        "(x + A)^2 = M(y + B)",
        3,
        {
            { "A", "إزاحة A", "0"  },
            { "M", "قيمة M",  NULL },
            { "B", "إزاحة B", "0"  }
        }
    },
    {
        "ف4", "Ch4",
        "القطع المكافئ الأفقي (مباشر)",
        "(y + A)^2 = M(x + B)",
        3,
        {
            { "A", "إزاحة A", "0"  },
            { "M", "قيمة M",  NULL },
            { "B", "إزاحة B", "0"  }
        }
    },
    {
        "ف4", "Ch4",
        "معادلة القطع (الرأس والبؤرة)",
        "Vertex (h, k) & Focus (fx, fy)",
        4,
        {
            { "h",  "رأس h",  NULL },
            { "k",  "رأس k",  NULL },
            { "fx", "بؤرة fx", NULL },
            { "fy", "بؤرة fy", NULL }
        }
    }
};

static const char * const g_trig_names[6] = { "sin", "cos", "tan", "csc", "sec", "cot" };
static const char * const g_teq_names[3]  = { "sin", "cos", "tan" };
static const char * const g_int_descs[10] = {
    "1: x >= a",
    "2: x > a",
    "3: x <= a",
    "4: x < a",
    "5: a <= x <= b",
    "6: a < x < b",
    "7: a <= x < b",
    "8: a < x <= b",
    "9: x < a OR x > b",
    "10: sqrt(a*x + b)"
};

/* Scratch buffers in static BSS so every stack frame stays tiny (< 512 B) */
static double      g_vals_buf[MTH_MAX_VARS];
static char        g_num1[32];
static char        g_num2[32];
static char        g_eq_buf[56];
static PolyRes     g_poly_res;
static QuadRes     g_quad_res;
static Trig6Res    g_trig_res;
static TrigEqRes   g_teq_res;
static ParabolaRes g_par_res;

static void set_str(char *dst, int dst_sz, const char *src)
{
    if (!dst || dst_sz <= 0) return;
    int i = 0;
    if (src) {
        while (src[i] != '\0' && i + 1 < dst_sz) {
            dst[i] = src[i];
            i++;
        }
    }
    dst[i] = '\0';
}

static void append_str(char *dst, int dst_sz, const char *src)
{
    if (!dst || !src || dst_sz <= 0) return;
    int pos = 0;
    while (pos < dst_sz - 1 && dst[pos] != '\0') pos++;
    int i = 0;
    while (src[i] != '\0' && pos + 1 < dst_sz) {
        dst[pos++] = src[i++];
    }
    dst[pos] = '\0';
}

static void set_err(char *err_out, int err_sz, const char *msg)
{
    if (err_out && err_sz > 0) set_str(err_out, err_sz, msg);
}

static double clean_zero(double v)
{
    return (fabs(v) < 1e-12) ? 0.0 : v;
}

static void fmt_kv(char *dst, int dst_sz, const char *k, double v, const char *suffix)
{
    format_double(clean_zero(v), g_num1, sizeof(g_num1));
    set_str(dst, dst_sz, k);
    append_str(dst, dst_sz, g_num1);
    if (suffix && suffix[0]) append_str(dst, dst_sz, suffix);
}

static void fmt_pair_line(char *dst, int dst_sz, const char *prefix, double x, double y)
{
    format_double(clean_zero(x), g_num1, sizeof(g_num1));
    format_double(clean_zero(y), g_num2, sizeof(g_num2));
    set_str(dst, dst_sz, prefix);
    append_str(dst, dst_sz, "(");
    append_str(dst, dst_sz, g_num1);
    append_str(dst, dst_sz, ", ");
    append_str(dst, dst_sz, g_num2);
    append_str(dst, dst_sz, ")");
}

static void append_shifted(char *dst, int dst_sz, const char *var, double center, int squared)
{
    double c = clean_zero(center);
    if (c == 0.0) {
        append_str(dst, dst_sz, var);
        if (squared) append_str(dst, dst_sz, "^2");
        return;
    }
    append_str(dst, dst_sz, "(");
    append_str(dst, dst_sz, var);
    if (c > 0.0) {
        append_str(dst, dst_sz, " - ");
        format_double(c, g_num1, sizeof(g_num1));
    } else {
        append_str(dst, dst_sz, " + ");
        format_double(-c, g_num1, sizeof(g_num1));
    }
    append_str(dst, dst_sz, g_num1);
    append_str(dst, dst_sz, squared ? ")^2" : ")");
}

const MathToolDef *mth_get_tool(int tool_id)
{
    if (tool_id < 0 || tool_id >= MTH_TOOL_COUNT) return &g_tools[0];
    return &g_tools[tool_id];
}

const char *mth_trig_name(int func_id)
{
    if (func_id < 0 || func_id >= 6) return g_trig_names[0];
    return g_trig_names[func_id];
}

const char *mth_teq_name(int func_id)
{
    if (func_id < 0 || func_id >= 3) return g_teq_names[0];
    return g_teq_names[func_id];
}

const char *mth_interval_mode_desc(int mode)
{
    if (mode < 1 || mode > 10) return g_int_descs[0];
    return g_int_descs[mode - 1];
}

/* 1. Secant slope from 2 points */
int mth_solve_secant(double x1, double y1, double x2, double y2,
                     double *m_out, char *err_out, int err_sz)
{
    if (fabs(x2 - x1) < 1e-12) {
        set_err(err_out, err_sz, "خطأ رياضي: x2 = x1");
        return 0;
    }
    double m = (y2 - y1) / (x2 - x1);
    if (!isfinite(m)) {
        set_err(err_out, err_sz, "خطأ رياضي");
        return 0;
    }
    *m_out = clean_zero(m);
    return 1;
}

/* 2. Cubic polynomial eval + y-intercept + symmetry + optional m_sec */
int mth_solve_poly(double a, double b, double c, double d,
                   double x1, int has_x2, double x2,
                   PolyRes *res, char *err_out, int err_sz)
{
    double y1 = ((a * x1 + b) * x1 + c) * x1 + d;
    if (!isfinite(y1)) {
        set_err(err_out, err_sz, "خطأ رياضي: تجاوز القيمة");
        return 0;
    }
    res->fx1 = clean_zero(y1);
    res->y_int = clean_zero(d);
    res->has_x2 = has_x2;
    res->fx2 = 0.0;
    res->has_msec = 0;
    res->m_sec = 0.0;

    if (has_x2) {
        double y2 = ((a * x2 + b) * x2 + c) * x2 + d;
        if (!isfinite(y2)) {
            set_err(err_out, err_sz, "خطأ رياضي: تجاوز القيمة");
            return 0;
        }
        res->fx2 = clean_zero(y2);
        if (fabs(x2 - x1) >= 1e-12) {
            res->m_sec = clean_zero((y2 - y1) / (x2 - x1));
            res->has_msec = 1;
        }
    }

    int za = (fabs(a) < 1e-12);
    int zb = (fabs(b) < 1e-12);
    int zc = (fabs(c) < 1e-12);
    int zd = (fabs(d) < 1e-12);
    if (za && zc) res->sym_type = 1;       /* زوجية */
    else if (zb && zd) res->sym_type = 2;  /* فردية */
    else res->sym_type = 0;                /* ليست زوجية ولا فردية */
    return 1;
}

/* 3. Quadratic equation + vertex + min/max */
int mth_solve_quad(double a, double b, double c,
                   QuadRes *res, char *err_out, int err_sz)
{
    if (fabs(a) < 1e-12) {
        set_err(err_out, err_sz, "خطأ: يجب أن يكون a != 0");
        return 0;
    }
    double D = b * b - 4.0 * a * c;
    double xv = -b / (2.0 * a);
    double yv = a * xv * xv + b * xv + c;
    if (!isfinite(D) || !isfinite(xv) || !isfinite(yv)) {
        set_err(err_out, err_sz, "خطأ رياضي");
        return 0;
    }
    res->disc = clean_zero(D);
    res->xv = clean_zero(xv);
    res->yv = clean_zero(yv);
    res->is_min = (a > 0.0) ? 1 : 0;

    if (D > 1e-12) {
        double sd = sqrt(D);
        res->real_roots = 2;
        res->x1 = clean_zero((-b + sd) / (2.0 * a));
        res->x2 = clean_zero((-b - sd) / (2.0 * a));
    } else if (fabs(D) <= 1e-12) {
        res->real_roots = 1;
        res->x1 = res->xv;
        res->x2 = res->xv;
    } else {
        res->real_roots = 0;
        res->x1 = res->xv;
        res->x2 = clean_zero(sqrt(-D) / (2.0 * fabs(a)));
    }
    return 1;
}

/* 4. Interval notation converter & square-root domain (modes 1..10) */
int mth_solve_interval(int mode, double a, double b,
                       char *out_str, int out_sz, char *err_out, int err_sz)
{
    if (mode < 1 || mode > 10 || !out_str || out_sz < 16) {
        set_err(err_out, err_sz, "خطأ: نوع غير صالح");
        return 0;
    }
    if (mode == 10) {
        if (fabs(a) < 1e-12) {
            set_err(err_out, err_sz, "خطأ: a لا يساوي صفرا");
            return 0;
        }
        double r = clean_zero(-b / a);
        format_double(r, g_num1, sizeof(g_num1));
        if (a > 0.0) {
            set_str(out_str, out_sz, "[");
            append_str(out_str, out_sz, g_num1);
            append_str(out_str, out_sz, ", inf)");
        } else {
            set_str(out_str, out_sz, "(-inf, ");
            append_str(out_str, out_sz, g_num1);
            append_str(out_str, out_sz, "]");
        }
        return 1;
    }

    if (mode >= 5 && mode <= 9 && a > b + 1e-12) {
        set_err(err_out, err_sz, "خطأ: يجب أن يكون a <= b");
        return 0;
    }

    format_double(clean_zero(a), g_num1, sizeof(g_num1));
    format_double(clean_zero(b), g_num2, sizeof(g_num2));

    switch (mode) {
    case 1: set_str(out_str, out_sz, "["); append_str(out_str, out_sz, g_num1); append_str(out_str, out_sz, ", inf)"); break;
    case 2: set_str(out_str, out_sz, "("); append_str(out_str, out_sz, g_num1); append_str(out_str, out_sz, ", inf)"); break;
    case 3: set_str(out_str, out_sz, "(-inf, "); append_str(out_str, out_sz, g_num1); append_str(out_str, out_sz, "]"); break;
    case 4: set_str(out_str, out_sz, "(-inf, "); append_str(out_str, out_sz, g_num1); append_str(out_str, out_sz, ")"); break;
    case 5: set_str(out_str, out_sz, "["); append_str(out_str, out_sz, g_num1); append_str(out_str, out_sz, ", "); append_str(out_str, out_sz, g_num2); append_str(out_str, out_sz, "]"); break;
    case 6: set_str(out_str, out_sz, "("); append_str(out_str, out_sz, g_num1); append_str(out_str, out_sz, ", "); append_str(out_str, out_sz, g_num2); append_str(out_str, out_sz, ")"); break;
    case 7: set_str(out_str, out_sz, "["); append_str(out_str, out_sz, g_num1); append_str(out_str, out_sz, ", "); append_str(out_str, out_sz, g_num2); append_str(out_str, out_sz, ")"); break;
    case 8: set_str(out_str, out_sz, "("); append_str(out_str, out_sz, g_num1); append_str(out_str, out_sz, ", "); append_str(out_str, out_sz, g_num2); append_str(out_str, out_sz, "]"); break;
    case 9:
        set_str(out_str, out_sz, "(-inf, ");
        append_str(out_str, out_sz, g_num1);
        append_str(out_str, out_sz, ") U (");
        append_str(out_str, out_sz, g_num2);
        append_str(out_str, out_sz, ", inf)");
        break;
    default:
        return 0;
    }
    return 1;
}

/* 5. Compound interest with auto-percent detection (r > 1.0 -> r / 100.0) */
int mth_solve_compound(double P, double r, double n, double t,
                       double *A_out, double *I_out, char *err_out, int err_sz)
{
    if (P < 0.0 || n <= 0.0) {
        set_err(err_out, err_sz, "خطأ: P>=0 و n>0 مطلوبان");
        return 0;
    }
    double rate = (r > 1.0) ? (r / 100.0) : r;
    double base = 1.0 + rate / n;
    if (base <= 0.0) {
        set_err(err_out, err_sz, "خطأ رياضي: أساس سالب");
        return 0;
    }
    double A = P * pow(base, n * t);
    double I = A - P;
    if (!isfinite(A) || !isfinite(I)) {
        set_err(err_out, err_sz, "خطأ رياضي");
        return 0;
    }
    *A_out = clean_zero(A);
    *I_out = clean_zero(I);
    return 1;
}

/* 6. Logarithm any base */
int mth_solve_log_base(double a, double x,
                       double *y_out, char *err_out, int err_sz)
{
    if (x <= 0.0 || a <= 0.0 || fabs(a - 1.0) < 1e-12) {
        set_err(err_out, err_sz, "غير معرف");
        return 0;
    }
    double y = log(x) / log(a);
    if (!isfinite(y)) {
        set_err(err_out, err_sz, "غير معرف");
        return 0;
    }
    *y_out = clean_zero(y);
    return 1;
}

/* 7. General exponential equation: a^(p*x + q) = b^(r*x + s) */
int mth_solve_exp_gen(double a, double p, double q, double b, double r, double s,
                      double *x_out, char *err_out, int err_sz)
{
    if (a <= 0.0 || b <= 0.0) {
        set_err(err_out, err_sz, "خطأ: a>0 و b>0 مطلوبان");
        return 0;
    }
    double la = log(a);
    double lb = log(b);
    double denom = p * la - r * lb;
    if (fabs(denom) < 1e-12) {
        set_err(err_out, err_sz, "لا يوجد حل وحيد");
        return 0;
    }
    double x = (s * lb - q * la) / denom;
    if (!isfinite(x)) {
        set_err(err_out, err_sz, "خطأ رياضي");
        return 0;
    }
    *x_out = clean_zero(x);
    return 1;
}

/* 8. Logarithmic equation: log_b(a*x + c) = k */
int mth_solve_log_eq(double b, double a, double c, double k,
                     double *x_out, char *err_out, int err_sz)
{
    if (b <= 0.0 || fabs(b - 1.0) < 1e-12) {
        set_err(err_out, err_sz, "خطأ: b>0 و b!=1");
        return 0;
    }
    if (fabs(a) < 1e-12) {
        set_err(err_out, err_sz, "خطأ: a لا يساوي صفرا");
        return 0;
    }
    double rhs = pow(b, k);
    double x = (rhs - c) / a;
    if (!isfinite(x)) {
        set_err(err_out, err_sz, "خطأ رياضي");
        return 0;
    }
    *x_out = clean_zero(x);
    return 1;
}

/* 9. All 6 trig functions + double angle (supports sin/cos/tan/csc/sec/cot) */
int mth_solve_trig6(int func_id, int quad, double val,
                    Trig6Res *res, char *err_out, int err_sz)
{
    if (quad < 1 || quad > 4) {
        set_err(err_out, err_sz, "خطأ: الربع 1..4");
        return 0;
    }
    double sx = (quad == 1 || quad == 4) ? 1.0 : -1.0;
    double sy = (quad == 1 || quad == 2) ? 1.0 : -1.0;
    double st = sx * sy;
    double s = 0.0, c = 0.0;

    if (func_id == TRIG_SIN) {
        if (fabs(val) > 1.0 + 1e-12) { set_err(err_out, err_sz, "خطأ: |sin| <= 1"); return 0; }
        if ((sy > 0.0 && val < -1e-12) || (sy < 0.0 && val > 1e-12)) {
            set_err(err_out, err_sz, "خطأ: إشارة sin لا تطابق الربع"); return 0;
        }
        s = (val > 1.0) ? 1.0 : ((val < -1.0) ? -1.0 : val);
        double c2 = 1.0 - s * s;
        c = sx * sqrt(c2 > 0.0 ? c2 : 0.0);
    } else if (func_id == TRIG_COS) {
        if (fabs(val) > 1.0 + 1e-12) { set_err(err_out, err_sz, "خطأ: |cos| <= 1"); return 0; }
        if ((sx > 0.0 && val < -1e-12) || (sx < 0.0 && val > 1e-12)) {
            set_err(err_out, err_sz, "خطأ: إشارة cos لا تطابق الربع"); return 0;
        }
        c = (val > 1.0) ? 1.0 : ((val < -1.0) ? -1.0 : val);
        double s2 = 1.0 - c * c;
        s = sy * sqrt(s2 > 0.0 ? s2 : 0.0);
    } else if (func_id == TRIG_TAN) {
        if ((st > 0.0 && val < -1e-12) || (st < 0.0 && val > 1e-12)) {
            set_err(err_out, err_sz, "خطأ: إشارة tan لا تطابق الربع"); return 0;
        }
        double den = sqrt(1.0 + val * val);
        c = sx / den;
        s = sy * fabs(val) / den;
    } else if (func_id == TRIG_CSC) {
        if (fabs(val) < 1.0 - 1e-12) { set_err(err_out, err_sz, "خطأ: |csc| >= 1"); return 0; }
        if ((sy > 0.0 && val < 0.0) || (sy < 0.0 && val > 0.0)) {
            set_err(err_out, err_sz, "خطأ: إشارة csc لا تطابق الربع"); return 0;
        }
        s = 1.0 / val;
        if (s > 1.0) s = 1.0;
        if (s < -1.0) s = -1.0;
        double c2 = 1.0 - s * s;
        c = sx * sqrt(c2 > 0.0 ? c2 : 0.0);
    } else if (func_id == TRIG_SEC) {
        if (fabs(val) < 1.0 - 1e-12) { set_err(err_out, err_sz, "خطأ: |sec| >= 1"); return 0; }
        if ((sx > 0.0 && val < 0.0) || (sx < 0.0 && val > 0.0)) {
            set_err(err_out, err_sz, "خطأ: إشارة sec لا تطابق الربع"); return 0;
        }
        c = 1.0 / val;
        if (c > 1.0) c = 1.0;
        if (c < -1.0) c = -1.0;
        double s2 = 1.0 - c * c;
        s = sy * sqrt(s2 > 0.0 ? s2 : 0.0);
    } else if (func_id == TRIG_COT) {
        if ((st > 0.0 && val < -1e-12) || (st < 0.0 && val > 1e-12)) {
            set_err(err_out, err_sz, "خطأ: إشارة cot لا تطابق الربع"); return 0;
        }
        double den = sqrt(1.0 + val * val);
        s = sy / den;
        c = sx * fabs(val) / den;
    } else {
        set_err(err_out, err_sz, "خطأ: دالة غير صالحة");
        return 0;
    }

    res->vals[0] = clean_zero(s); res->defined[0] = 1;
    res->vals[1] = clean_zero(c); res->defined[1] = 1;

    if (fabs(c) < 1e-12) {
        res->vals[2] = 0.0; res->defined[2] = 0;
        res->vals[4] = 0.0; res->defined[4] = 0;
    } else {
        res->vals[2] = clean_zero(s / c); res->defined[2] = 1;
        res->vals[4] = clean_zero(1.0 / c); res->defined[4] = 1;
    }

    if (fabs(s) < 1e-12) {
        res->vals[3] = 0.0; res->defined[3] = 0;
        res->vals[5] = 0.0; res->defined[5] = 0;
    } else {
        res->vals[3] = clean_zero(1.0 / s); res->defined[3] = 1;
        res->vals[5] = clean_zero(c / s); res->defined[5] = 1;
    }

    res->sin_2t = clean_zero(2.0 * s * c);
    res->cos_2t = clean_zero(1.0 - 2.0 * s * s);
    if (fabs(res->cos_2t) < 1e-12) {
        res->tan_2t = 0.0;
        res->tan2t_defined = 0;
    } else {
        res->tan_2t = clean_zero(res->sin_2t / res->cos_2t);
        res->tan2t_defined = 1;
    }
    return 1;
}

static double norm_deg360(double deg)
{
    double r = fmod(deg, 360.0);
    if (r < 0.0) r += 360.0;
    if (fabs(r - 360.0) < 1e-7 || fabs(r) < 1e-7) r = 0.0;
    return r;
}

/* 10. Solve trigonometric equation: a * f(t) + b = c for t in [0, 360) */
int mth_solve_trig_eq(int func_id, double a, double b, double c,
                      TrigEqRes *res, char *err_out, int err_sz)
{
    if (fabs(a) < 1e-12) {
        set_err(err_out, err_sz, "خطأ: a لا يساوي صفرا");
        return 0;
    }
    double val = (c - b) / a;
    if (!isfinite(val)) {
        set_err(err_out, err_sz, "خطأ رياضي");
        return 0;
    }
    res->rhs_val = clean_zero(val);
    res->count = 0;
    res->sol[0] = 0.0;
    res->sol[1] = 0.0;

    if (func_id == TEQ_SIN || func_id == TEQ_COS) {
        if (fabs(val) > 1.0 + 1e-12) {
            set_err(err_out, err_sz, "لا يوجد حل");
            return 0;
        }
        double cl = (val > 1.0) ? 1.0 : ((val < -1.0) ? -1.0 : val);
        double t1, t2;
        if (func_id == TEQ_SIN) {
            double r = asin(cl) * 180.0 / MTH_PI;
            t1 = norm_deg360(r);
            t2 = norm_deg360(180.0 - r);
        } else {
            double r = acos(cl) * 180.0 / MTH_PI;
            t1 = norm_deg360(r);
            t2 = norm_deg360(360.0 - r);
        }
        if (fabs(t1 - t2) < 1e-5) {
            res->count = 1;
            res->sol[0] = t1;
        } else {
            res->count = 2;
            if (t1 < t2) { res->sol[0] = t1; res->sol[1] = t2; }
            else         { res->sol[0] = t2; res->sol[1] = t1; }
        }
        return 1;
    }

    if (func_id == TEQ_TAN) {
        double r = atan(val) * 180.0 / MTH_PI;
        double t1 = norm_deg360(r);
        if (t1 >= 180.0 - 1e-7) t1 = norm_deg360(t1 - 180.0);
        double t2 = norm_deg360(t1 + 180.0);
        res->count = 2;
        res->sol[0] = t1;
        res->sol[1] = t2;
        return 1;
    }

    set_err(err_out, err_sz, "خطأ: دالة غير صالحة");
    return 0;
}

/* 11. Direct-input vertical parabola: (x + A)^2 = M(y + B) -> h=-A, k=-B, c=M/4 */
int mth_solve_parabola_direct_v(double A, double M, double B,
                                ParabolaRes *res, char *err_out, int err_sz)
{
    if (fabs(M) < 1e-12) {
        set_err(err_out, err_sz, "خطأ: M لا يساوي صفرا");
        return 0;
    }
    double h = clean_zero(-A);
    double k = clean_zero(-B);
    double c = clean_zero(M / 4.0);
    res->h = h; res->k = k;
    res->c = c; res->latus = clean_zero(fabs(M));
    res->fx = h; res->fy = clean_zero(k + c);
    res->directrix = clean_zero(k - c);
    res->axis = h;
    res->dir_pos = (c > 0.0) ? 1 : 0;
    res->is_horiz = 0;
    return 1;
}

/* 12. Direct-input horizontal parabola: (y + A)^2 = M(x + B) -> k=-A, h=-B, c=M/4 */
int mth_solve_parabola_direct_h(double A, double M, double B,
                                ParabolaRes *res, char *err_out, int err_sz)
{
    if (fabs(M) < 1e-12) {
        set_err(err_out, err_sz, "خطأ: M لا يساوي صفرا");
        return 0;
    }
    double k = clean_zero(-A);
    double h = clean_zero(-B);
    double c = clean_zero(M / 4.0);
    res->h = h; res->k = k;
    res->c = c; res->latus = clean_zero(fabs(M));
    res->fx = clean_zero(h + c); res->fy = k;
    res->directrix = clean_zero(h - c);
    res->axis = k;
    res->dir_pos = (c > 0.0) ? 1 : 0;
    res->is_horiz = 1;
    return 1;
}

/* 13. Reverse parabola: Vertex (h, k) & Focus (fx, fy) -> clean equation + dir + directrix */
int mth_solve_parabola_rev(double h, double k, double fx, double fy,
                           ParabolaRes *res, char *eq_out, int eq_sz,
                           char *err_out, int err_sz)
{
    int same_x = (fabs(fx - h) < 1e-12);
    int same_y = (fabs(fy - k) < 1e-12);

    if (same_x && same_y) {
        set_err(err_out, err_sz, "خطأ: الرأس والبؤرة متطابقان");
        return 0;
    }
    if (!same_x && !same_y) {
        set_err(err_out, err_sz, "خطأ: يجب تطابق h=fx أو k=fy");
        return 0;
    }

    res->h = clean_zero(h);
    res->k = clean_zero(k);
    res->fx = clean_zero(fx);
    res->fy = clean_zero(fy);

    if (same_x) {
        double c = clean_zero(fy - k);
        double M = clean_zero(4.0 * c);
        res->c = c;
        res->latus = clean_zero(fabs(M));
        res->directrix = clean_zero(k - c);
        res->axis = res->h;
        res->dir_pos = (c > 0.0) ? 1 : 0;
        res->is_horiz = 0;

        if (eq_out && eq_sz > 0) {
            eq_out[0] = '\0';
            append_shifted(eq_out, eq_sz, "x", res->h, 1);
            append_str(eq_out, eq_sz, " = ");
            format_double(M, g_num2, sizeof(g_num2));
            append_str(eq_out, eq_sz, g_num2);
            append_shifted(eq_out, eq_sz, "y", res->k, 0);
        }
    } else {
        double c = clean_zero(fx - h);
        double M = clean_zero(4.0 * c);
        res->c = c;
        res->latus = clean_zero(fabs(M));
        res->directrix = clean_zero(h - c);
        res->axis = res->k;
        res->dir_pos = (c > 0.0) ? 1 : 0;
        res->is_horiz = 1;

        if (eq_out && eq_sz > 0) {
            eq_out[0] = '\0';
            append_shifted(eq_out, eq_sz, "y", res->k, 1);
            append_str(eq_out, eq_sz, " = ");
            format_double(M, g_num2, sizeof(g_num2));
            append_str(eq_out, eq_sz, g_num2);
            append_shifted(eq_out, eq_sz, "x", res->h, 0);
        }
    }
    return 1;
}

static void clear_out(MathSolveOut *out)
{
    out->ok = 0;
    out->err_ar[0] = '\0';
    out->line_count = 0;
    out->two_col = 0;
    for (int i = 0; i < MTH_MAX_RES_ROWS; i++) {
        out->lines_left[i][0] = '\0';
        out->lines_right[i][0] = '\0';
    }
}

static int parse_opt(const char *s, double def_val, double *out)
{
    if (!s || s[0] == '\0') {
        *out = def_val;
        return 1;
    }
    return parse_double(s, out);
}

static int parse_req(const char *s, double *out)
{
    if (!s || s[0] == '\0') return 0;
    return parse_double(s, out);
}

static void fmt_trig_cell(char *dst, int dst_sz, const char *name, double v, int def)
{
    if (!def) {
        set_str(dst, dst_sz, name);
        append_str(dst, dst_sz, "=UNDEF");
        return;
    }
    format_double(v, g_num1, sizeof(g_num1));
    set_str(dst, dst_sz, name);
    append_str(dst, dst_sz, "=");
    append_str(dst, dst_sz, g_num1);
}

static void fill_parabola_out(const ParabolaRes *p, MathSolveOut *out)
{
    out->ok = 1;
    out->line_count = 6;
    out->two_col = 0;
    if (!p->is_horiz) {
        set_str(out->lines_left[0], 56, p->dir_pos ? "الاتجاه: أعلى" : "الاتجاه: أسفل");
        fmt_kv(out->lines_left[1], 56, "c = ", p->c, "");
        fmt_pair_line(out->lines_left[2], 56, "الرأس: ", p->h, p->k);
        fmt_pair_line(out->lines_left[3], 56, "البؤرة: ", p->fx, p->fy);
        fmt_kv(out->lines_left[4], 56, "الدليل: y = ", p->directrix, "");
        fmt_kv(out->lines_left[5], 56, "المحور: x = ", p->axis, " | W=");
        format_double(p->latus, g_num1, sizeof(g_num1));
        append_str(out->lines_left[5], 56, g_num1);
    } else {
        set_str(out->lines_left[0], 56, p->dir_pos ? "الاتجاه: يمين" : "الاتجاه: يسار");
        fmt_kv(out->lines_left[1], 56, "c = ", p->c, "");
        fmt_pair_line(out->lines_left[2], 56, "الرأس: ", p->h, p->k);
        fmt_pair_line(out->lines_left[3], 56, "البؤرة: ", p->fx, p->fy);
        fmt_kv(out->lines_left[4], 56, "الدليل: x = ", p->directrix, "");
        fmt_kv(out->lines_left[5], 56, "المحور: y = ", p->axis, " | W=");
        format_double(p->latus, g_num1, sizeof(g_num1));
        append_str(out->lines_left[5], 56, g_num1);
    }
}

void mth_solve_ui(int tool_id, const char inputs[MTH_MAX_VARS][18],
                  int mode_sel, int quad_sel, MathSolveOut *out)
{
    clear_out(out);

    if (tool_id == TOOL_SECANT) {
        for (int i = 0; i < 4; i++) {
            if (!parse_req(inputs[i], &g_vals_buf[i])) {
                set_str(out->err_ar, sizeof(out->err_ar), "أدخل قيم x1, y1, x2, y2");
                return;
            }
        }
        double m = 0.0;
        if (!mth_solve_secant(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2], g_vals_buf[3],
                              &m, out->err_ar, sizeof(out->err_ar))) return;
        out->ok = 1;
        out->line_count = 1;
        fmt_kv(out->lines_left[0], 56, "m = ", m, "");
        return;
    }

    if (tool_id == TOOL_POLY) {
        for (int i = 0; i < 4; i++) {
            if (!parse_opt(inputs[i], 0.0, &g_vals_buf[i])) {
                set_str(out->err_ar, sizeof(out->err_ar), "صيغة رقم غير صالحة");
                return;
            }
        }
        if (!parse_req(inputs[4], &g_vals_buf[4])) {
            set_str(out->err_ar, sizeof(out->err_ar), "أدخل قيمة x1 على الأقل");
            return;
        }
        int has_x2 = (inputs[5][0] != '\0');
        g_vals_buf[5] = 0.0;
        if (has_x2 && !parse_double(inputs[5], &g_vals_buf[5])) {
            set_str(out->err_ar, sizeof(out->err_ar), "قيمة x2 غير صالحة");
            return;
        }
        if (!mth_solve_poly(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2], g_vals_buf[3],
                            g_vals_buf[4], has_x2, g_vals_buf[5],
                            &g_poly_res, out->err_ar, sizeof(out->err_ar))) return;
        out->ok = 1;
        int ln = 0;
        if (g_poly_res.has_x2) {
            format_double(g_poly_res.fx1, g_num1, sizeof(g_num1));
            format_double(g_poly_res.fx2, g_num2, sizeof(g_num2));
            set_str(out->lines_left[ln], 56, "f(x1)=");
            append_str(out->lines_left[ln], 56, g_num1);
            append_str(out->lines_left[ln], 56, " | f(x2)=");
            append_str(out->lines_left[ln], 56, g_num2);
            ln++;
            if (g_poly_res.has_msec) {
                fmt_kv(out->lines_left[ln++], 56, "m_sec = ", g_poly_res.m_sec, "");
            } else {
                set_str(out->lines_left[ln++], 56, "m_sec: غير معرف (x2=x1)");
            }
        } else {
            fmt_kv(out->lines_left[ln++], 56, "f(x1) = ", g_poly_res.fx1, "");
        }
        fmt_kv(out->lines_left[ln++], 56, "المقطع الصادي: y = ", g_poly_res.y_int, "");
        if (g_poly_res.sym_type == 1)
            set_str(out->lines_left[ln++], 56, "التماثل: زوجية");
        else if (g_poly_res.sym_type == 2)
            set_str(out->lines_left[ln++], 56, "التماثل: فردية");
        else
            set_str(out->lines_left[ln++], 56, "التماثل: ليست زوجية ولا فردية");
        out->line_count = ln;
        return;
    }

    if (tool_id == TOOL_QUAD) {
        if (!parse_req(inputs[0], &g_vals_buf[0]) ||
            !parse_opt(inputs[1], 0.0, &g_vals_buf[1]) ||
            !parse_opt(inputs[2], 0.0, &g_vals_buf[2])) {
            set_str(out->err_ar, sizeof(out->err_ar), "أدخل قيمة صالحة لـ a (و b, c)");
            return;
        }
        if (!mth_solve_quad(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2],
                            &g_quad_res, out->err_ar, sizeof(out->err_ar))) return;
        out->ok = 1;
        out->line_count = 4;
        fmt_kv(out->lines_left[0], 56, "D = ", g_quad_res.disc, "");
        if (g_quad_res.real_roots == 2) {
            format_double(g_quad_res.x1, g_num1, sizeof(g_num1));
            format_double(g_quad_res.x2, g_num2, sizeof(g_num2));
            set_str(out->lines_left[1], 56, "x1=");
            append_str(out->lines_left[1], 56, g_num1);
            append_str(out->lines_left[1], 56, " , x2=");
            append_str(out->lines_left[1], 56, g_num2);
        } else if (g_quad_res.real_roots == 1) {
            fmt_kv(out->lines_left[1], 56, "x1 = x2 = ", g_quad_res.x1, "");
        } else {
            format_double(g_quad_res.x1, g_num1, sizeof(g_num1));
            format_double(g_quad_res.x2, g_num2, sizeof(g_num2));
            set_str(out->lines_left[1], 56, "x = ");
            append_str(out->lines_left[1], 56, g_num1);
            append_str(out->lines_left[1], 56, " +/- ");
            append_str(out->lines_left[1], 56, g_num2);
            append_str(out->lines_left[1], 56, "i");
        }
        fmt_pair_line(out->lines_left[2], 56, "الرأس: ", g_quad_res.xv, g_quad_res.yv);
        set_str(out->lines_left[3], 56, g_quad_res.is_min ? "النوع: قيمة صغرى" : "النوع: قيمة عظمى");
        return;
    }

    if (tool_id == TOOL_INTERVAL) {
        int mode = mode_sel; /* 1..10 */
        if (!parse_req(inputs[0], &g_vals_buf[0])) {
            set_str(out->err_ar, sizeof(out->err_ar), "أدخل قيمة a");
            return;
        }
        g_vals_buf[1] = 0.0;
        if (mode >= 5 && mode <= 9) {
            if (!parse_req(inputs[1], &g_vals_buf[1])) {
                set_str(out->err_ar, sizeof(out->err_ar), "أدخل قيمتي a و b");
                return;
            }
        } else if (mode == 10) {
            if (!parse_opt(inputs[1], 0.0, &g_vals_buf[1])) {
                set_str(out->err_ar, sizeof(out->err_ar), "قيمة b غير صالحة");
                return;
            }
        }
        if (!mth_solve_interval(mode, g_vals_buf[0], g_vals_buf[1],
                                g_eq_buf, sizeof(g_eq_buf),
                                out->err_ar, sizeof(out->err_ar))) return;
        out->ok = 1;
        out->line_count = 2;
        set_str(out->lines_left[0], 56, (mode == 10) ? "مجال الدالة الجذرية:" : "رمز الفترة:");
        set_str(out->lines_left[1], 56, g_eq_buf);
        return;
    }

    if (tool_id == TOOL_COMPOUND) {
        for (int i = 0; i < 4; i++) {
            if (!parse_req(inputs[i], &g_vals_buf[i])) {
                set_str(out->err_ar, sizeof(out->err_ar), "أدخل قيم P, r, n, t");
                return;
            }
        }
        double A = 0.0, I = 0.0;
        if (!mth_solve_compound(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2], g_vals_buf[3],
                                &A, &I, out->err_ar, sizeof(out->err_ar))) return;
        out->ok = 1;
        out->line_count = 2;
        fmt_kv(out->lines_left[0], 56, "A = ", A, "");
        fmt_kv(out->lines_left[1], 56, "I = A - P = ", I, "");
        return;
    }

    if (tool_id == TOOL_LOG) {
        if (!parse_req(inputs[0], &g_vals_buf[0]) || !parse_req(inputs[1], &g_vals_buf[1])) {
            set_str(out->err_ar, sizeof(out->err_ar), "أدخل الأساس a والعدد x");
            return;
        }
        double y = 0.0;
        if (!mth_solve_log_base(g_vals_buf[0], g_vals_buf[1], &y,
                                out->err_ar, sizeof(out->err_ar))) return;
        out->ok = 1;
        out->line_count = 1;
        fmt_kv(out->lines_left[0], 56, "log_a(x) = ", y, "");
        return;
    }

    if (tool_id == TOOL_EXP_GEN) {
        if (!parse_req(inputs[0], &g_vals_buf[0]) ||
            !parse_opt(inputs[1], 1.0, &g_vals_buf[1]) ||
            !parse_opt(inputs[2], 0.0, &g_vals_buf[2]) ||
            !parse_req(inputs[3], &g_vals_buf[3]) ||
            !parse_opt(inputs[4], 0.0, &g_vals_buf[4]) ||
            !parse_opt(inputs[5], 1.0, &g_vals_buf[5])) {
            set_str(out->err_ar, sizeof(out->err_ar), "أدخل قيم a و b (والباقي اختياري)");
            return;
        }
        double x = 0.0;
        if (!mth_solve_exp_gen(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2],
                               g_vals_buf[3], g_vals_buf[4], g_vals_buf[5],
                               &x, out->err_ar, sizeof(out->err_ar))) return;
        out->ok = 1;
        out->line_count = 1;
        fmt_kv(out->lines_left[0], 56, "x = ", x, "");
        return;
    }

    if (tool_id == TOOL_LOG_EQ) {
        if (!parse_req(inputs[0], &g_vals_buf[0]) ||
            !parse_opt(inputs[1], 1.0, &g_vals_buf[1]) ||
            !parse_opt(inputs[2], 0.0, &g_vals_buf[2]) ||
            !parse_req(inputs[3], &g_vals_buf[3])) {
            set_str(out->err_ar, sizeof(out->err_ar), "أدخل الأساس b والطرف k");
            return;
        }
        double x = 0.0;
        if (!mth_solve_log_eq(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2], g_vals_buf[3],
                              &x, out->err_ar, sizeof(out->err_ar))) return;
        out->ok = 1;
        out->line_count = 1;
        fmt_kv(out->lines_left[0], 56, "x = ", x, "");
        return;
    }

    if (tool_id == TOOL_TRIG6) {
        if (!parse_req(inputs[0], &g_vals_buf[0])) {
            set_str(out->err_ar, sizeof(out->err_ar), "أدخل قيمة صحيحة");
            return;
        }
        if (!mth_solve_trig6(mode_sel, quad_sel, g_vals_buf[0],
                             &g_trig_res, out->err_ar, sizeof(out->err_ar))) return;
        out->ok = 1;
        out->two_col = 1;
        out->line_count = 5;
        fmt_trig_cell(out->lines_left[0],  56, "sin",   g_trig_res.vals[0], g_trig_res.defined[0]);
        fmt_trig_cell(out->lines_right[0], 56, "csc",   g_trig_res.vals[3], g_trig_res.defined[3]);
        fmt_trig_cell(out->lines_left[1],  56, "cos",   g_trig_res.vals[1], g_trig_res.defined[1]);
        fmt_trig_cell(out->lines_right[1], 56, "sec",   g_trig_res.vals[4], g_trig_res.defined[4]);
        fmt_trig_cell(out->lines_left[2],  56, "tan",   g_trig_res.vals[2], g_trig_res.defined[2]);
        fmt_trig_cell(out->lines_right[2], 56, "cot",   g_trig_res.vals[5], g_trig_res.defined[5]);
        fmt_trig_cell(out->lines_left[3],  56, "sin2t", g_trig_res.sin_2t,  1);
        fmt_trig_cell(out->lines_right[3], 56, "cos2t", g_trig_res.cos_2t,  1);
        fmt_trig_cell(out->lines_left[4],  56, "tan2t", g_trig_res.tan_2t,  g_trig_res.tan2t_defined);
        out->lines_right[4][0] = '\0';
        return;
    }

    if (tool_id == TOOL_TRIG_EQ) {
        if (!parse_opt(inputs[0], 1.0, &g_vals_buf[0]) ||
            !parse_opt(inputs[1], 0.0, &g_vals_buf[1]) ||
            !parse_opt(inputs[2], 0.0, &g_vals_buf[2])) {
            set_str(out->err_ar, sizeof(out->err_ar), "صيغة رقم غير صالحة");
            return;
        }
        if (!mth_solve_trig_eq(mode_sel, g_vals_buf[0], g_vals_buf[1], g_vals_buf[2],
                               &g_teq_res, out->err_ar, sizeof(out->err_ar))) return;
        out->ok = 1;
        set_str(out->lines_left[0], 56, mth_teq_name(mode_sel));
        append_str(out->lines_left[0], 56, "(t) = ");
        format_double(g_teq_res.rhs_val, g_num1, sizeof(g_num1));
        append_str(out->lines_left[0], 56, g_num1);
        if (g_teq_res.count == 1) {
            out->line_count = 2;
            fmt_kv(out->lines_left[1], 56, "t = ", g_teq_res.sol[0], " deg");
        } else {
            out->line_count = 3;
            fmt_kv(out->lines_left[1], 56, "t1 = ", g_teq_res.sol[0], " deg");
            fmt_kv(out->lines_left[2], 56, "t2 = ", g_teq_res.sol[1], " deg");
        }
        return;
    }

    if (tool_id == TOOL_PARAB_V || tool_id == TOOL_PARAB_H) {
        if (!parse_opt(inputs[0], 0.0, &g_vals_buf[0]) ||
            !parse_req(inputs[1], &g_vals_buf[1]) ||
            !parse_opt(inputs[2], 0.0, &g_vals_buf[2])) {
            set_str(out->err_ar, sizeof(out->err_ar), "أدخل قيمة M (و A, B)");
            return;
        }
        int ok = (tool_id == TOOL_PARAB_V)
            ? mth_solve_parabola_direct_v(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2],
                                          &g_par_res, out->err_ar, sizeof(out->err_ar))
            : mth_solve_parabola_direct_h(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2],
                                          &g_par_res, out->err_ar, sizeof(out->err_ar));
        if (!ok) return;
        fill_parabola_out(&g_par_res, out);
        return;
    }

    if (tool_id == TOOL_PARAB_REV) {
        for (int i = 0; i < 4; i++) {
            if (!parse_req(inputs[i], &g_vals_buf[i])) {
                set_str(out->err_ar, sizeof(out->err_ar), "أدخل الرأس (h,k) والبؤرة (fx,fy)");
                return;
            }
        }
        if (!mth_solve_parabola_rev(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2], g_vals_buf[3],
                                    &g_par_res, g_eq_buf, sizeof(g_eq_buf),
                                    out->err_ar, sizeof(out->err_ar))) return;
        out->ok = 1;
        out->line_count = 4;
        set_str(out->lines_left[0], 56, g_eq_buf);
        if (!g_par_res.is_horiz) {
            set_str(out->lines_left[1], 56, g_par_res.dir_pos ? "الاتجاه: أعلى" : "الاتجاه: أسفل");
            fmt_kv(out->lines_left[2], 56, "الدليل: y = ", g_par_res.directrix, "");
        } else {
            set_str(out->lines_left[1], 56, g_par_res.dir_pos ? "الاتجاه: يمين" : "الاتجاه: يسار");
            fmt_kv(out->lines_left[2], 56, "الدليل: x = ", g_par_res.directrix, "");
        }
        fmt_kv(out->lines_left[3], 56, "c = ", g_par_res.c, "");
        return;
    }
}
