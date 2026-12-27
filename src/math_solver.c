#include "math_solver.h"
#include "numfmt.h"
#include <math.h>
#include <string.h>

static const MathToolDef g_tools[MTH_TOOL_COUNT] = {
    {
        "ف1",
        "كثيرة حدود ومعدل التغير",
        "f(x) = a*x^3 + b*x^2 + c*x + d",
        6,
        {
            { "a",  "معامل x3", "" },
            { "b",  "معامل x2", "" },
            { "c",  "معامل x",  "" },
            { "d",  "الحد الثابت", "" },
            { "x1", "القيمة x1", "" },
            { "x2", "القيمة x2", "" }
        }
    },
    {
        "ف2",
        "الربح المركب",
        "A = P * (1 + r%/n)^(n*t)",
        5,
        {
            { "A", "المبلغ الكلي", "" },
            { "P", "رأس المال", "" },
            { "r", "النسبة %", "%" },
            { "n", "الإضافات/سنة", "" },
            { "t", "السنوات", "yr" }
        }
    },
    {
        "ف2",
        "المعادلة الأسية",
        "a^x = c",
        3,
        {
            { "a", "الأساس", "" },
            { "x", "الأس", "" },
            { "c", "الناتج", "" }
        }
    },
    {
        "ف2",
        "تغيير الأساس واللوغاريتم",
        "y = log_a(n) = log(n)/log(a)",
        3,
        {
            { "a", "الأساس", "" },
            { "n", "العدد", "" },
            { "y", "القيمة", "" }
        }
    },
    {
        "ف3",
        "النسب المثلثية في أي ربع",
        "sin / cos / tan / sec  (Q1..Q4)",
        1,
        {
            { "v", "قيمة النسبة", "" }
        }
    },
    {
        "ف3",
        "ضعف الزاوية",
        "sin(2t), cos(2t), tan(2t)",
        1,
        {
            { "sin", "قيمة sin(t)", "" }
        }
    },
    {
        "ف4",
        "القطع المكافئ الرأسي",
        "(x - h)^2 = 4c(y - k)",
        3,
        {
            { "h",  "إحداثي h", "" },
            { "k",  "إحداثي k", "" },
            { "4c", "قيمة 4c", "" }
        }
    },
    {
        "ف4",
        "القطع المكافئ الأفقي",
        "(y - k)^2 = 4c(x - h)",
        3,
        {
            { "h",  "إحداثي h", "" },
            { "k",  "إحداثي k", "" },
            { "4c", "قيمة 4c", "" }
        }
    }
};

static const char * const g_trig_names[4] = { "sin", "cos", "tan", "sec" };

/* Scratch buffers in static BSS to keep all stack frames tiny (< 512 B) */
static double g_vals_buf[MTH_MAX_VARS];
static char   g_num1[32];
static char   g_num2[32];
static PolyRes      g_poly_res;
static TrigRes      g_trig_res;
static DoubleAngRes g_da_res;
static ParabolaRes  g_par_res;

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

static void fmt_kv(char *dst, int dst_sz, const char *k, double v, const char *suffix)
{
    format_double(v, g_num1, sizeof(g_num1));
    set_str(dst, dst_sz, k);
    append_str(dst, dst_sz, g_num1);
    if (suffix && suffix[0]) append_str(dst, dst_sz, suffix);
}

static void fmt_pair_line(char *dst, int dst_sz, const char *prefix, double x, double y)
{
    format_double(x, g_num1, sizeof(g_num1));
    format_double(y, g_num2, sizeof(g_num2));
    set_str(dst, dst_sz, prefix);
    append_str(dst, dst_sz, "(");
    append_str(dst, dst_sz, g_num1);
    append_str(dst, dst_sz, ", ");
    append_str(dst, dst_sz, g_num2);
    append_str(dst, dst_sz, ")");
}

const MathToolDef *mth_get_tool(int tool_id)
{
    if (tool_id < 0 || tool_id >= MTH_TOOL_COUNT) return &g_tools[0];
    return &g_tools[tool_id];
}

const char *mth_trig_name(int func_id)
{
    if (func_id < 0 || func_id >= 4) return g_trig_names[0];
    return g_trig_names[func_id];
}

int mth_solve_poly(double a, double b, double c, double d, double x1, double x2,
                   PolyRes *res, char *err_out, int err_sz)
{
    if (fabs(x2 - x1) < 1e-12) {
        set_err(err_out, err_sz, "خطأ رياضي: x2 = x1");
        return 0;
    }
    double y1 = ((a * x1 + b) * x1 + c) * x1 + d;
    double y2 = ((a * x2 + b) * x2 + c) * x2 + d;
    double m  = (y2 - y1) / (x2 - x1);
    if (!isfinite(y1) || !isfinite(y2) || !isfinite(m)) {
        set_err(err_out, err_sz, "خطأ رياضي: تجاوز القيمة");
        return 0;
    }
    res->fx1 = y1;
    res->fx2 = y2;
    res->m_sec = m;
    return 1;
}

static double compound_f(double n, double rate, double t)
{
    /* (1 + rate/n)^(n*t) using exp/log for stability across wide n */
    double base = 1.0 + rate / n;
    if (base <= 0.0) return -1.0;
    return exp(n * t * log(base));
}

int mth_solve_compound(int unk, const double *vals, double *ans_out,
                       char *err_out, int err_sz)
{
    double A = vals[0];
    double P = vals[1];
    double r = vals[2];
    double n = vals[3];
    double t = vals[4];
    double ans = 0.0;

    if (unk == 0) {
        /* A = P * (1 + r/(100*n))^(n*t) */
        if (n <= 0.0 || P < 0.0) {
            set_err(err_out, err_sz, "خطأ: P>=0 و n>0 مطلوبان");
            return 0;
        }
        double base = 1.0 + (r / 100.0) / n;
        if (base <= 0.0) {
            set_err(err_out, err_sz, "خطأ رياضي: أساس سالب");
            return 0;
        }
        ans = P * pow(base, n * t);
    } else if (unk == 1) {
        /* P = A / (1 + r/(100*n))^(n*t) */
        if (n <= 0.0) {
            set_err(err_out, err_sz, "خطأ: n يجب أن يكون > 0");
            return 0;
        }
        double base = 1.0 + (r / 100.0) / n;
        if (base <= 0.0) {
            set_err(err_out, err_sz, "خطأ رياضي: أساس سالب");
            return 0;
        }
        double factor = pow(base, n * t);
        if (fabs(factor) < 1e-300) {
            set_err(err_out, err_sz, "خطأ رياضي: قسمة على صفر");
            return 0;
        }
        ans = A / factor;
    } else if (unk == 2) {
        /* r% = 100 * n * ((A/P)^(1/(n*t)) - 1) */
        if (P <= 0.0 || A <= 0.0 || n <= 0.0 || fabs(t) < 1e-12) {
            set_err(err_out, err_sz, "خطأ: A,P,n>0 و t≠0");
            return 0;
        }
        ans = 100.0 * n * (pow(A / P, 1.0 / (n * t)) - 1.0);
    } else if (unk == 3) {
        /* Solve for n via bounded bisection on [1e-4, 1e6] */
        double rate = r / 100.0;
        if (P <= 0.0 || A <= 0.0 || t <= 0.0 || rate <= 0.0) {
            set_err(err_out, err_sz, "خطأ: A,P,r,t>0 مطلوبة");
            return 0;
        }
        double target = A / P;
        double limit = exp(rate * t);
        if (target <= 1.0 || target >= limit) {
            set_err(err_out, err_sz, "خطأ: لا يوجد حل حقيقي لـ n");
            return 0;
        }
        double lo = 1e-4;
        double hi = 1e6;
        for (int i = 0; i < 80; i++) {
            double mid = 0.5 * (lo + hi);
            double f = compound_f(mid, rate, t);
            if (f < target) lo = mid;
            else hi = mid;
        }
        ans = 0.5 * (lo + hi);
    } else if (unk == 4) {
        /* t = ln(A/P) / (n * ln(1 + rate/n)) */
        double rate = r / 100.0;
        if (P <= 0.0 || A <= 0.0 || n <= 0.0) {
            set_err(err_out, err_sz, "خطأ: A,P,n>0 مطلوبة");
            return 0;
        }
        double base = 1.0 + rate / n;
        if (base <= 0.0 || fabs(base - 1.0) < 1e-12) {
            set_err(err_out, err_sz, "خطأ: r لا يساوي صفرا");
            return 0;
        }
        ans = log(A / P) / (n * log(base));
    } else {
        set_err(err_out, err_sz, "خطأ: مجهول غير صالح");
        return 0;
    }

    if (!isfinite(ans)) {
        set_err(err_out, err_sz, "خطأ رياضي");
        return 0;
    }
    *ans_out = ans;
    return 1;
}

int mth_solve_exp(int unk, const double *vals, double *ans_out,
                  char *err_out, int err_sz)
{
    double a = vals[0];
    double x = vals[1];
    double c = vals[2];
    double ans = 0.0;

    if (unk == 0) {
        /* a = c^(1/x) */
        if (c <= 0.0 || fabs(x) < 1e-12) {
            set_err(err_out, err_sz, "خطأ: c>0 و x≠0");
            return 0;
        }
        ans = pow(c, 1.0 / x);
    } else if (unk == 1) {
        /* x = log10(c) / log10(a) */
        if (a <= 0.0 || fabs(a - 1.0) < 1e-12 || c <= 0.0) {
            set_err(err_out, err_sz, "خطأ: a>0, a≠1, c>0");
            return 0;
        }
        ans = log10(c) / log10(a);
    } else if (unk == 2) {
        /* c = a^x */
        if (a < 0.0) {
            set_err(err_out, err_sz, "خطأ: الأساس a>=0");
            return 0;
        }
        if (a == 0.0 && x <= 0.0) {
            set_err(err_out, err_sz, "خطأ رياضي");
            return 0;
        }
        ans = pow(a, x);
    } else {
        set_err(err_out, err_sz, "خطأ: مجهول غير صالح");
        return 0;
    }

    if (!isfinite(ans)) {
        set_err(err_out, err_sz, "خطأ رياضي");
        return 0;
    }
    *ans_out = ans;
    return 1;
}

int mth_solve_log(int unk, const double *vals, double *ans_out,
                  char *err_out, int err_sz)
{
    /* y = log_a(n) => a^y = n */
    double a = vals[0];
    double n = vals[1];
    double y = vals[2];
    double ans = 0.0;

    if (unk == 0) {
        /* a = n^(1/y) */
        if (n <= 0.0 || fabs(y) < 1e-12) {
            set_err(err_out, err_sz, "خطأ: n>0 و y≠0");
            return 0;
        }
        ans = pow(n, 1.0 / y);
        if (ans <= 0.0 || fabs(ans - 1.0) < 1e-12) {
            set_err(err_out, err_sz, "خطأ: أساس غير صالح");
            return 0;
        }
    } else if (unk == 1) {
        /* n = a^y */
        if (a <= 0.0 || fabs(a - 1.0) < 1e-12) {
            set_err(err_out, err_sz, "خطأ: a>0 و a≠1");
            return 0;
        }
        ans = pow(a, y);
    } else if (unk == 2) {
        /* y = log10(n) / log10(a) */
        if (a <= 0.0 || fabs(a - 1.0) < 1e-12 || n <= 0.0) {
            set_err(err_out, err_sz, "خطأ: a>0, a≠1, n>0");
            return 0;
        }
        ans = log10(n) / log10(a);
    } else {
        set_err(err_out, err_sz, "خطأ: مجهول غير صالح");
        return 0;
    }

    if (!isfinite(ans)) {
        set_err(err_out, err_sz, "خطأ رياضي");
        return 0;
    }
    *ans_out = ans;
    return 1;
}

int mth_solve_trig(int func_id, int quad, double val,
                   TrigRes *res, char *err_out, int err_sz)
{
    if (quad < 1 || quad > 4) {
        set_err(err_out, err_sz, "خطأ: الربع 1..4");
        return 0;
    }
    double sx = (quad == 1 || quad == 4) ? 1.0 : -1.0;
    double sy = (quad == 1 || quad == 2) ? 1.0 : -1.0;
    double st = sx * sy; /* tan sign */
    double s = 0.0, c = 0.0;

    if (func_id == TRIG_SIN) {
        if (fabs(val) > 1.0 + 1e-12) {
            set_err(err_out, err_sz, "خطأ: |sin| <= 1");
            return 0;
        }
        if ((sy > 0.0 && val < -1e-12) || (sy < 0.0 && val > 1e-12)) {
            set_err(err_out, err_sz, "خطأ: إشارة sin لا تطابق الربع");
            return 0;
        }
        s = val;
        if (s > 1.0) s = 1.0;
        if (s < -1.0) s = -1.0;
        double c2 = 1.0 - s * s;
        c = sx * sqrt(c2 > 0.0 ? c2 : 0.0);
    } else if (func_id == TRIG_COS) {
        if (fabs(val) > 1.0 + 1e-12) {
            set_err(err_out, err_sz, "خطأ: |cos| <= 1");
            return 0;
        }
        if ((sx > 0.0 && val < -1e-12) || (sx < 0.0 && val > 1e-12)) {
            set_err(err_out, err_sz, "خطأ: إشارة cos لا تطابق الربع");
            return 0;
        }
        c = val;
        if (c > 1.0) c = 1.0;
        if (c < -1.0) c = -1.0;
        double s2 = 1.0 - c * c;
        s = sy * sqrt(s2 > 0.0 ? s2 : 0.0);
    } else if (func_id == TRIG_TAN) {
        if ((st > 0.0 && val < -1e-12) || (st < 0.0 && val > 1e-12)) {
            set_err(err_out, err_sz, "خطأ: إشارة tan لا تطابق الربع");
            return 0;
        }
        double denom = sqrt(1.0 + val * val);
        c = sx / denom;
        s = sy * fabs(val) / denom;
    } else if (func_id == TRIG_SEC) {
        if (fabs(val) < 1.0 - 1e-12) {
            set_err(err_out, err_sz, "خطأ: |sec| >= 1");
            return 0;
        }
        if ((sx > 0.0 && val < 0.0) || (sx < 0.0 && val > 0.0)) {
            set_err(err_out, err_sz, "خطأ: إشارة sec لا تطابق الربع");
            return 0;
        }
        c = 1.0 / val;
        if (c > 1.0) c = 1.0;
        if (c < -1.0) c = -1.0;
        double s2 = 1.0 - c * c;
        s = sy * sqrt(s2 > 0.0 ? s2 : 0.0);
    } else {
        set_err(err_out, err_sz, "خطأ: دالة غير صالحة");
        return 0;
    }

    res->vals[0] = s; res->defined[0] = 1;
    res->vals[1] = c; res->defined[1] = 1;

    if (fabs(c) < 1e-12) {
        res->vals[2] = 0.0; res->defined[2] = 0; /* tan */
        res->vals[4] = 0.0; res->defined[4] = 0; /* sec */
    } else {
        res->vals[2] = s / c; res->defined[2] = 1;
        res->vals[4] = 1.0 / c; res->defined[4] = 1;
    }

    if (fabs(s) < 1e-12) {
        res->vals[3] = 0.0; res->defined[3] = 0; /* csc */
        res->vals[5] = 0.0; res->defined[5] = 0; /* cot */
    } else {
        res->vals[3] = 1.0 / s; res->defined[3] = 1;
        res->vals[5] = c / s; res->defined[5] = 1;
    }

    return 1;
}

int mth_solve_double_angle(int quad, double sin_t,
                           DoubleAngRes *res, char *err_out, int err_sz)
{
    if (quad < 1 || quad > 4) {
        set_err(err_out, err_sz, "خطأ: الربع 1..4");
        return 0;
    }
    if (fabs(sin_t) > 1.0 + 1e-12) {
        set_err(err_out, err_sz, "خطأ: |sin(t)| <= 1");
        return 0;
    }
    double sx = (quad == 1 || quad == 4) ? 1.0 : -1.0;
    double sy = (quad == 1 || quad == 2) ? 1.0 : -1.0;
    if ((sy > 0.0 && sin_t < -1e-12) || (sy < 0.0 && sin_t > 1e-12)) {
        set_err(err_out, err_sz, "خطأ: إشارة sin لا تطابق الربع");
        return 0;
    }

    if (sin_t > 1.0) sin_t = 1.0;
    if (sin_t < -1.0) sin_t = -1.0;
    double c2 = 1.0 - sin_t * sin_t;
    double cos_t = sx * sqrt(c2 > 0.0 ? c2 : 0.0);
    double sin_2t = 2.0 * sin_t * cos_t;
    double cos_2t = 1.0 - 2.0 * sin_t * sin_t;

    res->cos_t = cos_t;
    res->sin_2t = sin_2t;
    res->cos_2t = cos_2t;
    if (fabs(cos_2t) < 1e-12) {
        res->tan_2t = 0.0;
        res->tan_defined = 0;
    } else {
        res->tan_2t = sin_2t / cos_2t;
        res->tan_defined = 1;
    }
    return 1;
}

int mth_solve_parabola_v(double h, double k, double val_4c,
                         ParabolaRes *res, char *err_out, int err_sz)
{
    if (fabs(val_4c) < 1e-12) {
        set_err(err_out, err_sz, "خطأ: 4c لا يساوي صفرا");
        return 0;
    }
    double c = val_4c / 4.0;
    res->c = c;
    res->latus = fabs(val_4c);
    res->vx = h;
    res->vy = k;
    res->fx = h;
    res->fy = k + c;
    res->directrix = k - c;
    res->axis = h;
    res->dir_pos = (c > 0.0) ? 1 : 0;
    res->is_horiz = 0;
    return 1;
}

int mth_solve_parabola_h(double h, double k, double val_4c,
                         ParabolaRes *res, char *err_out, int err_sz)
{
    if (fabs(val_4c) < 1e-12) {
        set_err(err_out, err_sz, "خطأ: 4c لا يساوي صفرا");
        return 0;
    }
    double c = val_4c / 4.0;
    res->c = c;
    res->latus = fabs(val_4c);
    res->vx = h;
    res->vy = k;
    res->fx = h + c;
    res->fy = k;
    res->directrix = h - c;
    res->axis = k;
    res->dir_pos = (c > 0.0) ? 1 : 0;
    res->is_horiz = 1;
    return 1;
}

static void clear_out(MathSolveOut *out)
{
    out->ok = 0;
    out->err_ar[0] = '\0';
    out->line_count = 0;
    out->two_col = 0;
    out->unknown_idx = -1;
    for (int i = 0; i < MTH_MAX_RES_ROWS; i++) {
        out->lines_left[i][0] = '\0';
        out->lines_right[i][0] = '\0';
    }
}

static void fmt_trig_cell(char *dst, int dst_sz, const char *name, double v, int def)
{
    if (!def) {
        set_str(dst, dst_sz, name);
        append_str(dst, dst_sz, " = UNDEF");
        return;
    }
    format_double(v, g_num1, sizeof(g_num1));
    set_str(dst, dst_sz, name);
    append_str(dst, dst_sz, " = ");
    append_str(dst, dst_sz, g_num1);
}

static void fill_parabola_out(const ParabolaRes *p, MathSolveOut *out)
{
    out->ok = 1;
    out->line_count = 6;
    out->two_col = 0;

    if (!p->is_horiz) {
        set_str(out->lines_left[0], 48, p->dir_pos ? "الاتجاه: أعلى" : "الاتجاه: أسفل");
        fmt_kv(out->lines_left[1], 48, "c = ", p->c, "");
        fmt_pair_line(out->lines_left[2], 48, "الرأس: ", p->vx, p->vy);
        fmt_pair_line(out->lines_left[3], 48, "البؤرة: ", p->fx, p->fy);
        fmt_kv(out->lines_left[4], 48, "الدليل: y = ", p->directrix, "");
        fmt_kv(out->lines_left[5], 48, "المحور: x = ", p->axis, " | W=");
        format_double(p->latus, g_num1, sizeof(g_num1));
        append_str(out->lines_left[5], 48, g_num1);
    } else {
        set_str(out->lines_left[0], 48, p->dir_pos ? "الاتجاه: يمين" : "الاتجاه: يسار");
        fmt_kv(out->lines_left[1], 48, "c = ", p->c, "");
        fmt_pair_line(out->lines_left[2], 48, "الرأس: ", p->vx, p->vy);
        fmt_pair_line(out->lines_left[3], 48, "البؤرة: ", p->fx, p->fy);
        fmt_kv(out->lines_left[4], 48, "الدليل: x = ", p->directrix, "");
        fmt_kv(out->lines_left[5], 48, "المحور: y = ", p->axis, " | W=");
        format_double(p->latus, g_num1, sizeof(g_num1));
        append_str(out->lines_left[5], 48, g_num1);
    }
}

void mth_solve_ui(int tool_id, const char inputs[MTH_MAX_VARS][18],
                  int trig_func, int quad, MathSolveOut *out)
{
    clear_out(out);
    const MathToolDef *def = mth_get_tool(tool_id);

    if (tool_id == TOOL_POLY) {
        /* a,b,c,d may be left blank (= 0); x1 and x2 are required */
        for (int i = 0; i < 6; i++) {
            if (inputs[i][0] == '\0') {
                if (i < 4) {
                    g_vals_buf[i] = 0.0;
                } else {
                    set_str(out->err_ar, sizeof(out->err_ar), "أدخل قيمتي x1 و x2");
                    return;
                }
            } else if (!parse_double(inputs[i], &g_vals_buf[i])) {
                set_str(out->err_ar, sizeof(out->err_ar), "صيغة رقم غير صالحة");
                return;
            }
        }
        if (!mth_solve_poly(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2],
                            g_vals_buf[3], g_vals_buf[4], g_vals_buf[5],
                            &g_poly_res, out->err_ar, sizeof(out->err_ar))) {
            return;
        }
        out->ok = 1;
        out->line_count = 3;
        fmt_kv(out->lines_left[0], 48, "f(x1) = ", g_poly_res.fx1, "");
        fmt_kv(out->lines_left[1], 48, "f(x2) = ", g_poly_res.fx2, "");
        fmt_kv(out->lines_left[2], 48, "m_sec = ", g_poly_res.m_sec, "");
        return;
    }

    if (tool_id == TOOL_COMPOUND || tool_id == TOOL_EXP || tool_id == TOOL_LOG) {
        int unk = -1;
        int empty_cnt = 0;
        for (int i = 0; i < def->var_count; i++) {
            if (inputs[i][0] == '\0') {
                unk = i;
                empty_cnt++;
                g_vals_buf[i] = 0.0;
            } else if (!parse_double(inputs[i], &g_vals_buf[i])) {
                set_str(out->err_ar, sizeof(out->err_ar), "صيغة رقم غير صالحة");
                return;
            }
        }
        if (empty_cnt != 1) {
            set_str(out->err_ar, sizeof(out->err_ar), "اترك متغيرا واحدا فقط فارغا (?)");
            return;
        }
        double ans = 0.0;
        int ok = 0;
        if (tool_id == TOOL_COMPOUND)
            ok = mth_solve_compound(unk, g_vals_buf, &ans, out->err_ar, sizeof(out->err_ar));
        else if (tool_id == TOOL_EXP)
            ok = mth_solve_exp(unk, g_vals_buf, &ans, out->err_ar, sizeof(out->err_ar));
        else
            ok = mth_solve_log(unk, g_vals_buf, &ans, out->err_ar, sizeof(out->err_ar));

        if (!ok) return;
        out->ok = 1;
        out->unknown_idx = unk;
        out->line_count = 1;
        set_str(out->lines_left[0], 48, def->vars[unk].sym);
        append_str(out->lines_left[0], 48, " = ");
        format_double(ans, g_num1, sizeof(g_num1));
        append_str(out->lines_left[0], 48, g_num1);
        if (tool_id == TOOL_COMPOUND && unk == 2) {
            append_str(out->lines_left[0], 48, " %");
        } else if (def->vars[unk].unit[0]) {
            append_str(out->lines_left[0], 48, " ");
            append_str(out->lines_left[0], 48, def->vars[unk].unit);
        }
        return;
    }

    if (tool_id == TOOL_TRIG) {
        if (inputs[0][0] == '\0' || !parse_double(inputs[0], &g_vals_buf[0])) {
            set_str(out->err_ar, sizeof(out->err_ar), "أدخل قيمة صحيحة");
            return;
        }
        if (!mth_solve_trig(trig_func, quad, g_vals_buf[0],
                            &g_trig_res, out->err_ar, sizeof(out->err_ar))) {
            return;
        }
        out->ok = 1;
        out->two_col = 1;
        out->line_count = 3;
        fmt_trig_cell(out->lines_left[0],  48, "sin", g_trig_res.vals[0], g_trig_res.defined[0]);
        fmt_trig_cell(out->lines_right[0], 48, "csc", g_trig_res.vals[3], g_trig_res.defined[3]);
        fmt_trig_cell(out->lines_left[1],  48, "cos", g_trig_res.vals[1], g_trig_res.defined[1]);
        fmt_trig_cell(out->lines_right[1], 48, "sec", g_trig_res.vals[4], g_trig_res.defined[4]);
        fmt_trig_cell(out->lines_left[2],  48, "tan", g_trig_res.vals[2], g_trig_res.defined[2]);
        fmt_trig_cell(out->lines_right[2], 48, "cot", g_trig_res.vals[5], g_trig_res.defined[5]);
        return;
    }

    if (tool_id == TOOL_DOUBLE_ANG) {
        if (inputs[0][0] == '\0' || !parse_double(inputs[0], &g_vals_buf[0])) {
            set_str(out->err_ar, sizeof(out->err_ar), "أدخل قيمة sin(t)");
            return;
        }
        if (!mth_solve_double_angle(quad, g_vals_buf[0],
                                    &g_da_res, out->err_ar, sizeof(out->err_ar))) {
            return;
        }
        out->ok = 1;
        out->two_col = 1;
        out->line_count = 2;
        fmt_trig_cell(out->lines_left[0],  48, "cos(t)",  g_da_res.cos_t,  1);
        fmt_trig_cell(out->lines_right[0], 48, "sin(2t)", g_da_res.sin_2t, 1);
        fmt_trig_cell(out->lines_left[1],  48, "cos(2t)", g_da_res.cos_2t, 1);
        fmt_trig_cell(out->lines_right[1], 48, "tan(2t)", g_da_res.tan_2t, g_da_res.tan_defined);
        return;
    }

    if (tool_id == TOOL_PARAB_V || tool_id == TOOL_PARAB_H) {
        for (int i = 0; i < 3; i++) {
            if (inputs[i][0] == '\0') {
                if (i < 2) {
                    g_vals_buf[i] = 0.0;
                } else {
                    set_str(out->err_ar, sizeof(out->err_ar), "أدخل قيمة 4c");
                    return;
                }
            } else if (!parse_double(inputs[i], &g_vals_buf[i])) {
                set_str(out->err_ar, sizeof(out->err_ar), "صيغة رقم غير صالحة");
                return;
            }
        }
        int ok = (tool_id == TOOL_PARAB_V)
            ? mth_solve_parabola_v(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2],
                                   &g_par_res, out->err_ar, sizeof(out->err_ar))
            : mth_solve_parabola_h(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2],
                                   &g_par_res, out->err_ar, sizeof(out->err_ar));
        if (!ok) return;
        fill_parabola_out(&g_par_res, out);
        return;
    }
}
