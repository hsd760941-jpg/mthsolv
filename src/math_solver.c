#include "math_solver.h"
#include "numfmt.h"
#include <math.h>
#include <string.h>

/* All Arabic strings inside g_tools, mth_get_var_desc, error messages, and
   mth_solve_ui_lang(..., is_ar=1) MUST be pure Arabic words with ZERO digits
   (0-9) and ZERO forbidden punctuation (< > <= >= -> / - ( ) [ ]). */

static const MathToolDef g_tools[MTH_TOOL_COUNT] = {
    {
        "ف1", "Ch1",
        "متوسط معدل التغير بين نقطتين",
        "m = (y2 - y1) / (x2 - x1)",
        4,
        {
            { "x1", "إحداثي السين للنقطة الأولى", "First point X",  NULL },
            { "y1", "إحداثي الصاد للنقطة الأولى", "First point Y",  NULL },
            { "x2", "إحداثي السين للنقطة الثانية", "Second point X", NULL },
            { "y2", "إحداثي الصاد للنقطة الثانية", "Second point Y", NULL }
        }
    },
    {
        "ف1", "Ch1",
        "كثيرة الحدود والتماثل ومعدل التغير",
        "f(x) = a*x^3 + b*x^2 + c*x + d",
        6,
        {
            { "a",  "معامل أس تكعيب",  "Coeff of x^3",       "0"   },
            { "b",  "معامل التربيع",   "Coeff of x^2",       "0"   },
            { "c",  "معامل السين",     "Coeff of x",         "0"   },
            { "d",  "الرقم الثابت",    "Constant term",      "0"   },
            { "x1", "قيمة المتغير الأولى", "First value x1", NULL  },
            { "x2", "قيمة المتغير الثانية اختياري", "Second value (opt)", "opt" }
        }
    },
    {
        "ف1", "Ch1",
        "المعادلة التربيعية والقيمة القصوى",
        "a*x^2 + b*x + c = 0   (a != 0)",
        3,
        {
            { "a", "معامل التربيع", "Coeff of x^2",  NULL },
            { "b", "معامل السين",   "Coeff of x",    "0"  },
            { "c", "الرقم الثابت",  "Constant term", "0"  }
        }
    },
    {
        "ف1", "Ch1",
        "محول الفترات والمجال الجذري والكسري",
        "Intervals (1..9) & Domains (10..14)",
        3,
        {
            { "a", "الطرف الأول أو المعامل", "Endpoint or coeff a", NULL  },
            { "b", "الطرف الثاني أو الثابت", "Endpoint or const b", "opt" },
            { "c", "الحد الثابت للمقام التربيعي", "Denom constant c", "opt" }
        }
    },
    {
        "ف2", "Ch2",
        "الربح المركب",
        "A = P * (1 + r/n)^(n*t)",
        4,
        {
            { "P", "رأس المال الابتدائي",           "Principal amount",    NULL },
            { "r", "معدل الفائدة السنوي",           "Annual rate (% or dec)", NULL },
            { "n", "عدد مرات الإضافة في السنة",     "Compounds per year",  NULL },
            { "t", "الزمن بعدد السنوات",            "Time in years",       NULL }
        }
    },
    {
        "ف2", "Ch2",
        "لوغاريتم لأي أساس",
        "y = log_a(x) = log(x) / log(a)",
        2,
        {
            { "a", "أساس اللوغاريتم الموجب", "Log base (a>0, a!=1)", NULL },
            { "x", "العدد داخل اللوغاريتم",  "Argument (x>0)",       NULL }
        }
    },
    {
        "ف2", "Ch2",
        "المعادلة الأسية الشاملة",
        "a^(p*x + q) = b^(r*x + s)",
        6,
        {
            { "a", "أساس الطرف الأيسر",   "Left base a",       NULL },
            { "p", "معامل المجهول الأيسر", "Left x coeff p",   "1" },
            { "q", "ثابت الأس الأيسر",     "Left constant q",  "0" },
            { "b", "أساس الطرف الأيمن",   "Right base b",      NULL },
            { "r", "معامل المجهول الأيمن", "Right x coeff r",  "0" },
            { "s", "ثابت الأس الأيمن",     "Right constant s", "1" }
        }
    },
    {
        "ف2", "Ch2",
        "المعادلة وتغيير أساس اللوغاريتم",
        "log_b(a*x + c) = k",
        4,
        {
            { "b", "أساس اللوغاريتم",       "Log base b",        NULL },
            { "a", "معامل المجهول",         "Inner x coeff a",   "1"  },
            { "c", "الحد الثابت بالداخل",   "Inner constant c",  "0"  },
            { "k", "قيمة الطرف الأيمن",     "Right-hand value k",NULL }
        }
    },
    {
        "ف3", "Ch3",
        "النسب المثلثية الست وضعف الزاوية",
        "sin/cos/tan/csc/sec/cot + 2t",
        1,
        {
            { "v", "قيمة النسبة المثلثية المعطاة", "Given trig ratio value", NULL }
        }
    },
    {
        "ف3", "Ch3",
        "حل المعادلة المثلثية",
        "a * f(t) + b = c   (0 <= t < 360)",
        3,
        {
            { "a", "معامل الدالة المثلثية", "Trig coefficient a", "1" },
            { "b", "الحد الثابت المضاف",    "Added constant b",   "0" },
            { "c", "قيمة الطرف الأيمن",     "Right-hand value c", "0" }
        }
    },
    {
        "ف4", "Ch4",
        "القطع المكافئ الرأسي",
        "(x - h)^2 = 4c(y - k)",
        3,
        {
            { "h",  "إحداثي السين للرأس", "Vertex X coord h",   "0"  },
            { "k",  "إحداثي الصاد للرأس", "Vertex Y coord k",   "0"  },
            { "4c", "طول الوتر مع الإشارة", "Signed latus 4c",  NULL }
        }
    },
    {
        "ف4", "Ch4",
        "القطع المكافئ الأفقي",
        "(y - k)^2 = 4c(x - h)",
        3,
        {
            { "h",  "إحداثي السين للرأس", "Vertex X coord h",   "0"  },
            { "k",  "إحداثي الصاد للرأس", "Vertex Y coord k",   "0"  },
            { "4c", "طول الوتر مع الإشارة", "Signed latus 4c",  NULL }
        }
    },
    {
        "ف4", "Ch4",
        "معادلة القطع من الرأس والبؤرة",
        "Vertex (h, k) & Focus (fx, fy)",
        4,
        {
            { "h",  "إحداثي السين للرأس",   "Vertex X coord h",  NULL },
            { "k",  "إحداثي الصاد للرأس",   "Vertex Y coord k",  NULL },
            { "fx", "إحداثي السين للبؤرة",  "Focus X coord fx",  NULL },
            { "fy", "إحداثي الصاد للبؤرة",  "Focus Y coord fy",  NULL }
        }
    },
    {
        "ف1", "Ch1",
        "دراسة الاتصال وأنواع عدم الاتصال",
        "Piecewise or Rational at x0",
        6,
        {
            { "x0", "نقطة الاختبار",          "Test point x0",     NULL },
            { "a1", "معامل السين للفرع الأول", "Branch 1 slope",   "0"  },
            { "b1", "ثابت الفرع الأول",       "Branch 1 constant", "0"  },
            { "a2", "معامل السين للفرع الثاني", "Branch 2 slope",  "0"  },
            { "b2", "ثابت الفرع الثاني",      "Branch 2 constant", "0"  },
            { "b",  "ثابت المقام الكسري",     "Denom constant b",  "0"  }
        }
    },
    {
        "ف1", "Ch1",
        "الدالة الزوجية والفردية والمقطع",
        "a5*x^5+a4*x^4+...+a1*x+a0",
        6,
        {
            { "a5", "معامل أس خمسة",        "Coeff of x^5",       "0" },
            { "a4", "معامل أس أربعة",       "Coeff of x^4",       "0" },
            { "a3", "معامل أس تكعيب",       "Coeff of x^3",       "0" },
            { "a2", "معامل التربيع",        "Coeff of x^2",       "0" },
            { "a1", "معامل السين",          "Coeff of x",         "0" },
            { "a0", "الرقم الثابت والمقطع", "Constant / y-int",   "0" }
        }
    },
    {
        "ف1", "Ch1",
        "الدالة العكسية والأصفار والمجال",
        "Linear / Rational / Root Inverse",
        4,
        {
            { "a", "معامل المتغير بالبسط",  "Variable coeff a",  NULL },
            { "b", "الرقم الثابت بالبسط",   "Constant term b",   "0"  },
            { "c", "معامل المقام أو الخارج", "Denom/outer coeff c", "0" },
            { "d", "الرقم الثابت بالمقام",  "Denom constant d",  "0"  }
        }
    },
    {
        "ف1", "Ch1",
        "التعويض والضرب وتركيب الدوال",
        "f=ax^2+bx+c | g=mx+n | c",
        6,
        {
            { "a", "معامل التربيع للدالة الأولى", "f(x) x^2 coeff a",  "0" },
            { "b", "معامل السين للدالة الأولى",   "f(x) x coeff b",    "0" },
            { "c", "الرقم الثابت للدالة الأولى",  "f(x) constant c",   "0" },
            { "m", "معامل السين للدالة الثانية",  "g(x) x coeff m",    "0" },
            { "n", "الرقم الثابت للدالة الثانية", "g(x) constant n",   "0" },
            { "x", "قيمة التعويض المطلوبة",       "Eval point c",      "0" }
        }
    }
};

static const char * const g_trig_names[6] = { "sin", "cos", "tan", "csc", "sec", "cot" };
static const char * const g_teq_names[3]  = { "sin", "cos", "tan" };
static const char * const g_int_descs[14] = {
    "1: x >= a",
    "2: x > a",
    "3: x <= a",
    "4: x < a",
    "5: a <= x <= b",
    "6: a < x < b",
    "7: a <= x < b",
    "8: a < x <= b",
    "9: x < a OR x > b",
    "10: sqrt(a*x + b)",
    "11: 1 / sqrt(a*x + b)",
    "12: 1 / (a*x + b)",
    "13: 1 / (a*x^2 + b*x + c)",
    "14: Polynomial domain"
};

/* Scratch buffers in static BSS so every stack frame stays tiny (< 512 B) */
static double      g_vals_buf[MTH_MAX_VARS];
static char        g_num1[32];
static char        g_num2[32];
static char        g_num3[32];
static char        g_eq_buf[56];
static char        g_ineq_buf[56];
static char        g_set_buf[56];
static char        g_exact_buf[32];
static PolyRes     g_poly_res;
static QuadRes     g_quad_res;
static Trig6Res    g_trig_res;
static TrigEqRes   g_teq_res;
static ParabolaRes g_par_res;
static DiscRes     g_disc_res;
static DiscRatRes  g_disc_rat_res;
static EvenOddRes  g_eo_res;
static InvZeroRes  g_inv_res;
static InvRatRes   g_inv_rat_res;
static InvRootRes  g_inv_root_res;
static InvPowRes   g_inv_pow_res;
static CompRes     g_comp_res;
static double      g_echo_rate;
static int         g_yint_def;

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

static void append_u32_str(char *dst, int dst_sz, unsigned int v)
{
    char rev[12];
    int n = 0;
    if (v == 0U) {
        rev[n++] = '0';
    } else {
        while (v > 0U && n < 10) {
            rev[n++] = (char)('0' + (v % 10U));
            v /= 10U;
        }
    }
    int p = 0;
    while (p < dst_sz - 1 && dst[p] != '\0') p++;
    while (n > 0 && p + 1 < dst_sz) {
        dst[p++] = rev[--n];
    }
    dst[p] = '\0';
}

static int gcd_int(int a, int b)
{
    if (a < 0) a = -a;
    if (b < 0) b = -b;
    while (b != 0) {
        int t = a % b;
        a = b;
        b = t;
    }
    return (a == 0) ? 1 : a;
}

static int is_square_free(int n)
{
    if (n < 2) return 0;
    for (int d = 2; d * d <= n; d++) {
        if (n % (d * d) == 0) return 0;
    }
    return 1;
}

static int try_exact_rational(double v, int max_q, char *out, int out_sz)
{
    if (!isfinite(v)) return 0;
    double av = fabs(v);
    if (av < 1e-9) {
        set_str(out, out_sz, "0");
        return 1;
    }
    int neg = (v < 0.0);
    for (int q = 1; q <= max_q; q++) {
        double scaled = av * (double)q;
        if (scaled > 1e6) break;
        int p = (int)(scaled + 0.5);
        if (p <= 0) continue;
        if (fabs(av - (double)p / (double)q) < 1e-6) {
            int g = gcd_int(p, q);
            p /= g;
            q /= g;
            out[0] = '\0';
            if (neg) append_str(out, out_sz, "-");
            append_u32_str(out, out_sz, (unsigned int)p);
            if (q > 1) {
                append_str(out, out_sz, "/");
                append_u32_str(out, out_sz, (unsigned int)q);
            }
            return 1;
        }
    }
    return 0;
}

void mth_format_exact_trig(double v, char *out, int out_sz)
{
    if (!out || out_sz < 8) return;
    if (!isfinite(v)) {
        set_str(out, out_sz, "ERR");
        return;
    }
    if (try_exact_rational(v, 100, out, out_sz)) return;

    double av = fabs(v);
    int neg = (v < 0.0);

    for (int r = 2; r <= 99; r++) {
        if (!is_square_free(r)) continue;
        double sr = sqrt((double)r);
        for (int q = 1; q <= 36; q++) {
            double p_est = av * (double)q / sr;
            if (p_est > 60.5) continue;
            int p = (int)(p_est + 0.5);
            if (p < 1 || p > 60) continue;
            if (fabs(av - ((double)p * sr) / (double)q) < 1e-6) {
                int g = gcd_int(p, q);
                p /= g;
                q /= g;
                out[0] = '\0';
                if (neg) append_str(out, out_sz, "-");
                if (p > 1) {
                    append_u32_str(out, out_sz, (unsigned int)p);
                    append_str(out, out_sz, "*");
                }
                append_str(out, out_sz, "sqrt(");
                append_u32_str(out, out_sz, (unsigned int)r);
                append_str(out, out_sz, ")");
                if (q > 1) {
                    append_str(out, out_sz, "/");
                    append_u32_str(out, out_sz, (unsigned int)q);
                }
                return;
            }
        }
    }

    format_double(fabs(v) < 1e-12 ? 0.0 : v, out, (size_t)out_sz);
}

static void fmt_poly_str(const double coef[], int deg, char *out, int out_sz)
{
    out[0] = '\0';
    int first = 1;
    for (int i = deg; i >= 0; i--) {
        double c = (fabs(coef[i]) < 1e-12) ? 0.0 : coef[i];
        if (c == 0.0) continue;
        int neg = (c < 0.0);
        double ac = neg ? -c : c;

        if (first) {
            if (neg) append_str(out, out_sz, "-");
            first = 0;
        } else {
            append_str(out, out_sz, neg ? " - " : " + ");
        }

        if (i == 0 || fabs(ac - 1.0) >= 1e-12) {
            format_double(ac, g_num1, sizeof(g_num1));
            append_str(out, out_sz, g_num1);
        }
        if (i >= 1) append_str(out, out_sz, "x");
        if (i >= 2) {
            append_str(out, out_sz, "^");
            append_u32_str(out, out_sz, (unsigned int)i);
        }
    }
    if (first) set_str(out, out_sz, "0");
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
    if (mode < 1 || mode > 14) return g_int_descs[0];
    return g_int_descs[mode - 1];
}

const char *mth_get_mode_tag(int tool_id, int mode_sel)
{
    if (tool_id == TOOL_SECANT) {
        if (mode_sel == 1) return "POLY";
        if (mode_sel == 2) return "POW";
        if (mode_sel == 3) return "ROOT";
        if (mode_sel == 4) return "FRAC";
        return "2PTS";
    }
    if (tool_id == TOOL_POLY) {
        return (mode_sel == 1) ? "POW" : "CUBIC";
    }
    if (tool_id == TOOL_INTERVAL) {
        if (mode_sel <= 9)  return "INTV";
        if (mode_sel == 10) return "ROOT";
        if (mode_sel == 11) return "1/RT";
        if (mode_sel == 12) return "RAT1";
        if (mode_sel == 13) return "RAT2";
        return "POLY";
    }
    if (tool_id == TOOL_LOG_EQ) {
        if (mode_sel == 1) return "EVAL";
        if (mode_sel == 2) return "BASE";
        return "SOLV";
    }
    if (tool_id == TOOL_PARAB_V || tool_id == TOOL_PARAB_H) {
        return (mode_sel == 1) ? "DIR" : "STD";
    }
    if (tool_id == TOOL_PARAB_REV) {
        if (mode_sel == 1) return "V+Dy";
        if (mode_sel == 2) return "V+Dx";
        return "V+F";
    }
    if (tool_id == TOOL_DISC) {
        return (mode_sel == 1) ? "RAT" : "PW";
    }
    if (tool_id == TOOL_EVENODD) {
        return (mode_sel == 1) ? "POW" : "POLY5";
    }
    if (tool_id == TOOL_INV_ZERO) {
        if (mode_sel == 1) return "RAT";
        if (mode_sel == 2) return "ROOT";
        if (mode_sel == 3) return "POW";
        return "LIN";
    }
    if (tool_id == TOOL_COMP) {
        if (mode_sel == 1) return "L,Q";
        if (mode_sel == 2) return "P,L";
        return "Q,L";
    }
    if (tool_id == TOOL_TRIG6)   return mth_trig_name(mode_sel);
    if (tool_id == TOOL_TRIG_EQ) return mth_teq_name(mode_sel);
    return "";
}

/* Pure-LTR Gold concrete Saudi Math 3 exam examples (plain & active-field \x01..\x02) */
const char *mth_get_example(int tool_id, int mode_sel)
{
    switch (tool_id) {
    case TOOL_SECANT:
        if (mode_sel == 1) return "Ex: 0x^3+3x^2-8x+2 on [4,8] -> m=28";
        if (mode_sel == 2) return "Ex: 1x^4-2x^2+0 on [1,3] -> m=32";
        if (mode_sel == 3) return "Ex: 1*sqrt(1x+1)+0 on [3,8] -> m=0.2";
        if (mode_sel == 4) return "Ex: 6/(1x+1) on [1,2] -> m=-1";
        return "Ex: (0, 0) & (1, 4) -> m = 4";
    case TOOL_POLY:
        return (mode_sel == 1)
            ? "Ex: 1x^4-2x^2+0x^1+0, x1=1, x2=3 -> m=32"
            : "Ex: x^3+0x^2+3x+0, x1=0, x2=1 -> m=4";
    case TOOL_QUAD:     return "Ex: x^2-5x+6=0 -> x=3,2  V=(2.5,-0.25)";
    case TOOL_INTERVAL:
        if (mode_sel == 10) return "Ex: sqrt(x+2) -> [-2, inf)";
        if (mode_sel == 11) return "Ex: 1/sqrt(x-3) -> (3, inf)";
        if (mode_sel == 12) return "Ex: 1/(2x-6) -> R - {3}";
        if (mode_sel == 13) return "Ex: 1/(x^2+0x-4) -> R - {-2, 2}";
        if (mode_sel == 14) return "Ex: x^2+3x-1 -> (-inf, inf)";
        return "Ex: -3 <= x < 5 -> [-3, 5)";
    case TOOL_COMPOUND: return "Ex: P=100000, r=12%, n=24, t=5";
    case TOOL_LOG:      return "Ex: log_6(8) = 1.16056";
    case TOOL_EXP_GEN:  return "Ex: 2^(3x+1)=4^(1x-2) -> x=-5";
    case TOOL_LOG_EQ:
        if (mode_sel == 1) return "Ex: log_2(8) = 3";
        if (mode_sel == 2) return "Ex: log_6(8) = log(8)/log(6)";
        return "Ex: log_2(3x-1)=3 -> x=3";
    case TOOL_TRIG6:    return "Ex: sin=4/5, 0<\xCE\xB8<90 -> cos2t=-7/25";
    case TOOL_TRIG_EQ:  return "Ex: 2*sin(\xCE\xB8)-1=0 -> 30, 150 deg";
    case TOOL_PARAB_V:
        return (mode_sel == 1)
            ? "Ex: (x-4)^2=8(y+3) -> A=-4, M=8, B=3"
            : "Ex: (x-4)^2=8(y+3) -> h=4, k=-3, 4c=8";
    case TOOL_PARAB_H:
        return (mode_sel == 1)
            ? "Ex: (y+5)^2=24(x-1) -> A=5, M=24, B=-1"
            : "Ex: (y+5)^2=24(x-1) -> h=1, k=-5, 4c=24";
    case TOOL_PARAB_REV:
        if (mode_sel == 1) return "Ex: V=(4,-3), y=-5 -> c=2, 4c=8";
        if (mode_sel == 2) return "Ex: V=(1,-5), x=-5 -> c=6, 4c=24";
        return "Ex: V=(4,-3), F=(4,-1) -> 4c=8";
    case TOOL_DISC:
        return (mode_sel == 1)
            ? "Ex: (x^2+0x-4)/(x-2) @x0=2 -> 0/0"
            : "Ex: P1=3x-1, P2=1x+3 at x0=2 -> L=5";
    case TOOL_EVENODD:
        return (mode_sel == 1)
            ? "Ex: 1x^4-3x^2+0x^1+5 -> Even, y=5"
            : "Ex: 2x^4-3x^2+5 -> Even, y=5";
    case TOOL_INV_ZERO:
        if (mode_sel == 1) return "Ex: (2x+1)/(x-3) -> (3x+1)/(x-2)";
        if (mode_sel == 2) return "Ex: sqrt(x-2)+3 -> (x-3)^2+2";
        if (mode_sel == 3) return "Ex: 1x^3-2 -> cbrt(x+2), z=1.2599";
        return "Ex: 2x-3 -> (x+3)/2, z=3/2";
    case TOOL_COMP:
        if (mode_sel == 1) return "Ex: f=2x-3, g=1x^2+0x+1, c=2 -> gof=2";
        if (mode_sel == 2) return "Ex: f=1x^3+1, g=2x-1, c=2 -> fog=28";
        return "Ex: f=x^2+2x+1, g=3x-2, c=2";
    default:            return "";
    }
}

const char *mth_get_example_hl(int tool_id, int mode_sel, int focus_var)
{
    if (focus_var < 0) return mth_get_example(tool_id, mode_sel);
    switch (tool_id) {
    case TOOL_SECANT:
        if (mode_sel == 1) {
            switch (focus_var) {
            case 0: return "Ex: " "\x01" "0x^3" "\x02" "+3x^2-8x+2 on [4,8] -> m=28";
            case 1: return "Ex: 0x^3+" "\x01" "3x^2" "\x02" "-8x+2 on [4,8] -> m=28";
            case 2: return "Ex: 0x^3+3x^2" "\x01" "-8x" "\x02" "+2 on [4,8] -> m=28";
            case 3: return "Ex: 0x^3+3x^2-8x+" "\x01" "2" "\x02" " on [4,8] -> m=28";
            case 4: return "Ex: 0x^3+3x^2-8x+2 on [" "\x01" "4" "\x02" ",8] -> m=28";
            case 5: return "Ex: 0x^3+3x^2-8x+2 on [4," "\x01" "8" "\x02" "] -> m=28";
            default: break;
            }
        } else if (mode_sel == 2) {
            switch (focus_var) {
            case 0: return "Ex: " "\x01" "1" "\x02" "x^4-2x^2+0 on [1,3] -> m=32";
            case 1: return "Ex: 1x" "\x01" "^4" "\x02" "-2x^2+0 on [1,3] -> m=32";
            case 2: return "Ex: 1x^4" "\x01" "-2" "\x02" "x^2+0 on [1,3] -> m=32";
            case 3: return "Ex: 1x^4-2x" "\x01" "^2" "\x02" "+0 on [1,3] -> m=32";
            case 4: return "Ex: 1x^4-2x^2+" "\x01" "0" "\x02" " on [1,3] -> m=32";
            case 5: return "Ex: 1x^4-2x^2+0 on [" "\x01" "1" "\x02" ",3] -> m=32";
            case 6: return "Ex: 1x^4-2x^2+0 on [1," "\x01" "3" "\x02" "] -> m=32";
            default: break;
            }
        } else if (mode_sel == 3) {
            switch (focus_var) {
            case 0: return "Ex: " "\x01" "1" "\x02" "*sqrt(1x+1)+0 on [3,8] -> m=0.2";
            case 1: return "Ex: 1*sqrt(" "\x01" "1x" "\x02" "+1)+0 on [3,8] -> m=0.2";
            case 2: return "Ex: 1*sqrt(1x+" "\x01" "1" "\x02" ")+0 on [3,8] -> m=0.2";
            case 3: return "Ex: 1*sqrt(1x+1)+" "\x01" "0" "\x02" " on [3,8] -> m=0.2";
            case 4: return "Ex: 1*sqrt(1x+1)+0 on [" "\x01" "3" "\x02" ",8] -> m=0.2";
            case 5: return "Ex: 1*sqrt(1x+1)+0 on [3," "\x01" "8" "\x02" "] -> m=0.2";
            default: break;
            }
        } else if (mode_sel == 4) {
            switch (focus_var) {
            case 0: return "Ex: " "\x01" "6" "\x02" "/(1x+1) on [1,2] -> m=-1";
            case 1: return "Ex: 6/(" "\x01" "1x" "\x02" "+1) on [1,2] -> m=-1";
            case 2: return "Ex: 6/(1x+" "\x01" "1" "\x02" ") on [1,2] -> m=-1";
            case 3: return "Ex: 6/(1x+1) on [" "\x01" "1" "\x02" ",2] -> m=-1";
            case 4: return "Ex: 6/(1x+1) on [1," "\x01" "2" "\x02" "] -> m=-1";
            default: break;
            }
        } else {
            switch (focus_var) {
            case 0: return "Ex: (" "\x01" "0" "\x02" ", 0) & (1, 4) -> m = 4";
            case 1: return "Ex: (0, " "\x01" "0" "\x02" ") & (1, 4) -> m = 4";
            case 2: return "Ex: (0, 0) & (" "\x01" "1" "\x02" ", 4) -> m = 4";
            case 3: return "Ex: (0, 0) & (1, " "\x01" "4" "\x02" ") -> m = 4";
            default: break;
            }
        }
        break;
    case TOOL_POLY:
        if (mode_sel == 1) {
            switch (focus_var) {
            case 0: return "Ex: " "\x01" "1" "\x02" "x^4-2x^2+0x^1+0, x1=1, x2=3 -> m=32";
            case 1: return "Ex: 1x" "\x01" "^4" "\x02" "-2x^2+0x^1+0, x1=1, x2=3 -> m=32";
            case 2: return "Ex: 1x^4" "\x01" "-2" "\x02" "x^2+0x^1+0, x1=1, x2=3 -> m=32";
            case 3: return "Ex: 1x^4-2x" "\x01" "^2" "\x02" "+0x^1+0, x1=1, x2=3 -> m=32";
            case 4: return "Ex: 1x^4-2x^2+" "\x01" "0" "\x02" "x^1+0, x1=1, x2=3 -> m=32";
            case 5: return "Ex: 1x^4-2x^2+0x" "\x01" "^1" "\x02" "+0, x1=1, x2=3 -> m=32";
            case 6: return "Ex: 1x^4-2x^2+0x^1+" "\x01" "0" "\x02" ", x1=1, x2=3 -> m=32";
            case 7: return "Ex: 1x^4-2x^2+0x^1+0, " "\x01" "x1=1" "\x02" ", x2=3 -> m=32";
            case 8: return "Ex: 1x^4-2x^2+0x^1+0, x1=1, " "\x01" "x2=3" "\x02" " -> m=32";
            default: break;
            }
        } else {
            switch (focus_var) {
            case 0: return "Ex: " "\x01" "x^3" "\x02" "+0x^2+3x+0, x1=0, x2=1 -> m=4";
            case 1: return "Ex: x^3+" "\x01" "0x^2" "\x02" "+3x+0, x1=0, x2=1 -> m=4";
            case 2: return "Ex: x^3+0x^2+" "\x01" "3x" "\x02" "+0, x1=0, x2=1 -> m=4";
            case 3: return "Ex: x^3+0x^2+3x+" "\x01" "0" "\x02" ", x1=0, x2=1 -> m=4";
            case 4: return "Ex: x^3+0x^2+3x+0, " "\x01" "x1=0" "\x02" ", x2=1 -> m=4";
            case 5: return "Ex: x^3+0x^2+3x+0, x1=0, " "\x01" "x2=1" "\x02" " -> m=4";
            default: break;
            }
        }
        break;
    case TOOL_QUAD:
        switch (focus_var) {
        case 0: return "Ex: " "\x01" "x^2" "\x02" "-5x+6=0 -> x=3,2  V=(2.5,-0.25)";
        case 1: return "Ex: x^2" "\x01" "-5x" "\x02" "+6=0 -> x=3,2  V=(2.5,-0.25)";
        case 2: return "Ex: x^2-5x+" "\x01" "6" "\x02" "=0 -> x=3,2  V=(2.5,-0.25)";
        default: break;
        }
        break;
    case TOOL_INTERVAL:
        if (mode_sel == 10) {
            if (focus_var == 0) return "Ex: sqrt(" "\x01" "x" "\x02" "+2) -> [-2, inf)";
            if (focus_var == 1) return "Ex: sqrt(x+" "\x01" "2" "\x02" ") -> [-2, inf)";
        } else if (mode_sel == 11) {
            if (focus_var == 0) return "Ex: 1/sqrt(" "\x01" "x" "\x02" "-3) -> (3, inf)";
            if (focus_var == 1) return "Ex: 1/sqrt(x" "\x01" "-3" "\x02" ") -> (3, inf)";
        } else if (mode_sel == 12) {
            if (focus_var == 0) return "Ex: 1/(" "\x01" "2x" "\x02" "-6) -> R - {3}";
            if (focus_var == 1) return "Ex: 1/(2x" "\x01" "-6" "\x02" ") -> R - {3}";
        } else if (mode_sel == 13) {
            if (focus_var == 0) return "Ex: 1/(" "\x01" "x^2" "\x02" "+0x-4) -> R - {-2, 2}";
            if (focus_var == 1) return "Ex: 1/(x^2+" "\x01" "0x" "\x02" "-4) -> R - {-2, 2}";
            if (focus_var == 2) return "Ex: 1/(x^2+0x" "\x01" "-4" "\x02" ") -> R - {-2, 2}";
        } else if (mode_sel >= 1 && mode_sel <= 9) {
            if (focus_var == 0) return "Ex: " "\x01" "-3" "\x02" " <= x < 5 -> [" "\x01" "-3" "\x02" ", 5)";
            if (focus_var == 1) return "Ex: -3 <= x < " "\x01" "5" "\x02" " -> [-3, " "\x01" "5" "\x02" ")";
        }
        break;
    case TOOL_COMPOUND:
        switch (focus_var) {
        case 0: return "Ex: " "\x01" "P=100000" "\x02" ", r=12%, n=24, t=5";
        case 1: return "Ex: P=100000, " "\x01" "r=12%" "\x02" ", n=24, t=5";
        case 2: return "Ex: P=100000, r=12%, " "\x01" "n=24" "\x02" ", t=5";
        case 3: return "Ex: P=100000, r=12%, n=24, " "\x01" "t=5" "\x02";
        default: break;
        }
        break;
    case TOOL_LOG:
        if (focus_var == 0) return "Ex: log_" "\x01" "6" "\x02" "(8) = 1.16056";
        if (focus_var == 1) return "Ex: log_6(" "\x01" "8" "\x02" ") = 1.16056";
        break;
    case TOOL_EXP_GEN:
        switch (focus_var) {
        case 0: return "Ex: " "\x01" "2" "\x02" "^(3x+1)=4^(1x-2) -> x=-5";
        case 1: return "Ex: 2^(" "\x01" "3x" "\x02" "+1)=4^(1x-2) -> x=-5";
        case 2: return "Ex: 2^(3x+" "\x01" "1" "\x02" ")=4^(1x-2) -> x=-5";
        case 3: return "Ex: 2^(3x+1)=" "\x01" "4" "\x02" "^(1x-2) -> x=-5";
        case 4: return "Ex: 2^(3x+1)=4^(" "\x01" "1x" "\x02" "-2) -> x=-5";
        case 5: return "Ex: 2^(3x+1)=4^(1x" "\x01" "-2" "\x02" ") -> x=-5";
        default: break;
        }
        break;
    case TOOL_LOG_EQ:
        if (mode_sel == 1) {
            if (focus_var == 0) return "Ex: log_" "\x01" "2" "\x02" "(8) = 3";
            if (focus_var == 1) return "Ex: log_2(" "\x01" "8" "\x02" ") = 3";
        } else if (mode_sel == 2) {
            if (focus_var == 0) return "Ex: log_" "\x01" "6" "\x02" "(8) = log(8)/log(" "\x01" "6" "\x02" ")";
            if (focus_var == 1) return "Ex: log_6(" "\x01" "8" "\x02" ") = log(" "\x01" "8" "\x02" ")/log(6)";
        } else {
            switch (focus_var) {
            case 0: return "Ex: log_" "\x01" "2" "\x02" "(3x-1)=3 -> x=3";
            case 1: return "Ex: log_2(" "\x01" "3x" "\x02" "-1)=3 -> x=3";
            case 2: return "Ex: log_2(3x" "\x01" "-1" "\x02" ")=3 -> x=3";
            case 3: return "Ex: log_2(3x-1)=" "\x01" "3" "\x02" " -> x=3";
            default: break;
            }
        }
        break;
    case TOOL_TRIG6:
        if (focus_var == 0) return "Ex: sin=" "\x01" "4/5" "\x02" ", 0<\xCE\xB8<90 -> cos2t=-7/25";
        break;
    case TOOL_TRIG_EQ:
        switch (focus_var) {
        case 0: return "Ex: " "\x01" "2" "\x02" "*sin(\xCE\xB8)-1=0 -> 30, 150 deg";
        case 1: return "Ex: 2*sin(\xCE\xB8)" "\x01" "-1" "\x02" "=0 -> 30, 150 deg";
        case 2: return "Ex: 2*sin(\xCE\xB8)-1=" "\x01" "0" "\x02" " -> 30, 150 deg";
        default: break;
        }
        break;
    case TOOL_PARAB_V:
        if (mode_sel == 1) {
            switch (focus_var) {
            case 0: return "Ex: " "\x01" "(x-4)" "\x02" "^2=8(y+3) -> " "\x01" "A=-4" "\x02" ", M=8, B=3";
            case 1: return "Ex: (x-4)^2=" "\x01" "8" "\x02" "(y+3) -> A=-4, " "\x01" "M=8" "\x02" ", B=3";
            case 2: return "Ex: (x-4)^2=8" "\x01" "(y+3)" "\x02" " -> A=-4, M=8, " "\x01" "B=3" "\x02";
            default: break;
            }
        } else {
            switch (focus_var) {
            case 0: return "Ex: " "\x01" "(x-4)" "\x02" "^2=8(y+3) -> " "\x01" "h=4" "\x02" ", k=-3, 4c=8";
            case 1: return "Ex: (x-4)^2=8" "\x01" "(y+3)" "\x02" " -> h=4, " "\x01" "k=-3" "\x02" ", 4c=8";
            case 2: return "Ex: (x-4)^2=" "\x01" "8" "\x02" "(y+3) -> h=4, k=-3, " "\x01" "4c=8" "\x02";
            default: break;
            }
        }
        break;
    case TOOL_PARAB_H:
        if (mode_sel == 1) {
            switch (focus_var) {
            case 0: return "Ex: " "\x01" "(y+5)" "\x02" "^2=24(x-1) -> " "\x01" "A=5" "\x02" ", M=24, B=-1";
            case 1: return "Ex: (y+5)^2=" "\x01" "24" "\x02" "(x-1) -> A=5, " "\x01" "M=24" "\x02" ", B=-1";
            case 2: return "Ex: (y+5)^2=24" "\x01" "(x-1)" "\x02" " -> A=5, M=24, " "\x01" "B=-1" "\x02";
            default: break;
            }
        } else {
            switch (focus_var) {
            case 0: return "Ex: (y+5)^2=24" "\x01" "(x-1)" "\x02" " -> " "\x01" "h=1" "\x02" ", k=-5, 4c=24";
            case 1: return "Ex: " "\x01" "(y+5)" "\x02" "^2=24(x-1) -> h=1, " "\x01" "k=-5" "\x02" ", 4c=24";
            case 2: return "Ex: (y+5)^2=" "\x01" "24" "\x02" "(x-1) -> h=1, k=-5, " "\x01" "4c=24" "\x02";
            default: break;
            }
        }
        break;
    case TOOL_PARAB_REV:
        if (mode_sel == 1) {
            switch (focus_var) {
            case 0: return "Ex: V=(" "\x01" "4" "\x02" ",-3), y=-5 -> c=2, 4c=8";
            case 1: return "Ex: V=(4," "\x01" "-3" "\x02" "), y=-5 -> c=2, 4c=8";
            case 2: return "Ex: V=(4,-3), " "\x01" "y=-5" "\x02" " -> c=2, 4c=8";
            default: break;
            }
        } else if (mode_sel == 2) {
            switch (focus_var) {
            case 0: return "Ex: V=(" "\x01" "1" "\x02" ",-5), x=-5 -> c=6, 4c=24";
            case 1: return "Ex: V=(1," "\x01" "-5" "\x02" "), x=-5 -> c=6, 4c=24";
            case 2: return "Ex: V=(1,-5), " "\x01" "x=-5" "\x02" " -> c=6, 4c=24";
            default: break;
            }
        } else {
            switch (focus_var) {
            case 0: return "Ex: V=(" "\x01" "4" "\x02" ",-3), F=(4,-1) -> 4c=8";
            case 1: return "Ex: V=(4," "\x01" "-3" "\x02" "), F=(4,-1) -> 4c=8";
            case 2: return "Ex: V=(4,-3), F=(" "\x01" "4" "\x02" ",-1) -> 4c=8";
            case 3: return "Ex: V=(4,-3), F=(4," "\x01" "-1" "\x02" ") -> 4c=8";
            default: break;
            }
        }
        break;
    case TOOL_DISC:
        if (mode_sel == 1) {
            switch (focus_var) {
            case 0: return "Ex: (x^2+0x-4)/(x-2) " "\x01" "@x0=2" "\x02" " -> 0/0";
            case 1: return "Ex: (" "\x01" "x^2" "\x02" "+0x-4)/(x-2) @x0=2 -> 0/0";
            case 2: return "Ex: (x^2+" "\x01" "0x" "\x02" "-4)/(x-2) @x0=2 -> 0/0";
            case 3: return "Ex: (x^2+0x" "\x01" "-4" "\x02" ")/(x-2) @x0=2 -> 0/0";
            case 4: return "Ex: (x^2+0x-4)/(" "\x01" "x" "\x02" "-2) @x0=2 -> 0/0";
            case 5: return "Ex: (x^2+0x-4)/(x" "\x01" "-2" "\x02" ") @x0=2 -> 0/0";
            default: break;
            }
        } else {
            switch (focus_var) {
            case 0: return "Ex: P1=3x-1, P2=1x+3 at " "\x01" "x0=2" "\x02" " -> L=5";
            case 1: return "Ex: P1=" "\x01" "3x" "\x02" "-1, P2=1x+3 at x0=2 -> L=5";
            case 2: return "Ex: P1=3x" "\x01" "-1" "\x02" ", P2=1x+3 at x0=2 -> L=5";
            case 3: return "Ex: P1=3x-1, P2=" "\x01" "1x" "\x02" "+3 at x0=2 -> L=5";
            case 4: return "Ex: P1=3x-1, P2=1x+" "\x01" "3" "\x02" " at x0=2 -> L=5";
            default: break;
            }
        }
        break;
    case TOOL_EVENODD:
        if (mode_sel == 1) {
            switch (focus_var) {
            case 0: return "Ex: " "\x01" "1" "\x02" "x^4-3x^2+0x^1+5 -> Even, y=5";
            case 1: return "Ex: 1x" "\x01" "^4" "\x02" "-3x^2+0x^1+5 -> Even, y=5";
            case 2: return "Ex: 1x^4" "\x01" "-3" "\x02" "x^2+0x^1+5 -> Even, y=5";
            case 3: return "Ex: 1x^4-3x" "\x01" "^2" "\x02" "+0x^1+5 -> Even, y=5";
            case 4: return "Ex: 1x^4-3x^2+" "\x01" "0" "\x02" "x^1+5 -> Even, y=5";
            case 5: return "Ex: 1x^4-3x^2+0x" "\x01" "^1" "\x02" "+5 -> Even, y=5";
            case 6: return "Ex: 1x^4-3x^2+0x^1+" "\x01" "5" "\x02" " -> Even, " "\x01" "y=5" "\x02";
            default: break;
            }
        } else {
            switch (focus_var) {
            case 1: return "Ex: " "\x01" "2x^4" "\x02" "-3x^2+5 -> Even, y=5";
            case 3: return "Ex: 2x^4" "\x01" "-3x^2" "\x02" "+5 -> Even, y=5";
            case 5: return "Ex: 2x^4-3x^2+" "\x01" "5" "\x02" " -> Even, " "\x01" "y=5" "\x02";
            default: break;
            }
        }
        break;
    case TOOL_INV_ZERO:
        if (mode_sel == 1) {
            switch (focus_var) {
            case 0: return "Ex: (" "\x01" "2x" "\x02" "+1)/(x-3) -> (3x+1)/(x-2)";
            case 1: return "Ex: (2x+" "\x01" "1" "\x02" ")/(x-3) -> (3x+1)/(x-2)";
            case 2: return "Ex: (2x+1)/(" "\x01" "x" "\x02" "-3) -> (3x+1)/(x-2)";
            case 3: return "Ex: (2x+1)/(x" "\x01" "-3" "\x02" ") -> (3x+1)/(x-2)";
            default: break;
            }
        } else if (mode_sel == 2) {
            switch (focus_var) {
            case 0: return "Ex: sqrt(" "\x01" "x" "\x02" "-2)+3 -> (x-3)^2+2";
            case 1: return "Ex: sqrt(x" "\x01" "-2" "\x02" ")+3 -> (x-3)^2+2";
            case 2: return "Ex: sqrt(x-2)+" "\x01" "3" "\x02" " -> (x-3)^2+2";
            default: break;
            }
        } else if (mode_sel == 3) {
            switch (focus_var) {
            case 0: return "Ex: " "\x01" "1" "\x02" "x^3-2 -> cbrt(x+2), z=1.2599";
            case 1: return "Ex: 1x" "\x01" "^3" "\x02" "-2 -> cbrt(x+2), z=1.2599";
            case 2: return "Ex: 1x^3" "\x01" "-2" "\x02" " -> cbrt(x+2), z=1.2599";
            default: break;
            }
        } else {
            if (focus_var == 0) return "Ex: " "\x01" "2x" "\x02" "-3 -> (x+3)/2, z=3/2";
            if (focus_var == 1) return "Ex: 2x" "\x01" "-3" "\x02" " -> (x+3)/2, z=3/2";
        }
        break;
    case TOOL_COMP:
        if (mode_sel == 1) {
            switch (focus_var) {
            case 0: return "Ex: f=" "\x01" "2x" "\x02" "-3, g=1x^2+0x+1, c=2 -> gof=2";
            case 1: return "Ex: f=2x" "\x01" "-3" "\x02" ", g=1x^2+0x+1, c=2 -> gof=2";
            case 2: return "Ex: f=2x-3, g=" "\x01" "1x^2" "\x02" "+0x+1, c=2 -> gof=2";
            case 3: return "Ex: f=2x-3, g=1x^2+" "\x01" "0x" "\x02" "+1, c=2 -> gof=2";
            case 4: return "Ex: f=2x-3, g=1x^2+0x+" "\x01" "1" "\x02" ", c=2 -> gof=2";
            case 5: return "Ex: f=2x-3, g=1x^2+0x+1, " "\x01" "c=2" "\x02" " -> gof=2";
            default: break;
            }
        } else if (mode_sel == 2) {
            switch (focus_var) {
            case 0: return "Ex: f=" "\x01" "1" "\x02" "x^3+1, g=2x-1, c=2 -> fog=28";
            case 1: return "Ex: f=1x" "\x01" "^3" "\x02" "+1, g=2x-1, c=2 -> fog=28";
            case 2: return "Ex: f=1x^3+" "\x01" "1" "\x02" ", g=2x-1, c=2 -> fog=28";
            case 3: return "Ex: f=1x^3+1, g=" "\x01" "2x" "\x02" "-1, c=2 -> fog=28";
            case 4: return "Ex: f=1x^3+1, g=2x" "\x01" "-1" "\x02" ", c=2 -> fog=28";
            case 5: return "Ex: f=1x^3+1, g=2x-1, " "\x01" "c=2" "\x02" " -> fog=28";
            default: break;
            }
        } else {
            switch (focus_var) {
            case 0: return "Ex: f=" "\x01" "x^2" "\x02" "+2x+1, g=3x-2, c=2";
            case 1: return "Ex: f=x^2+" "\x01" "2x" "\x02" "+1, g=3x-2, c=2";
            case 2: return "Ex: f=x^2+2x+" "\x01" "1" "\x02" ", g=3x-2, c=2";
            case 3: return "Ex: f=x^2+2x+1, g=" "\x01" "3x" "\x02" "-2, c=2";
            case 4: return "Ex: f=x^2+2x+1, g=3x" "\x01" "-2" "\x02" ", c=2";
            case 5: return "Ex: f=x^2+2x+1, g=3x-2, " "\x01" "c=2" "\x02";
            default: break;
            }
        }
        break;
    default:
        break;
    }
    return mth_get_example(tool_id, mode_sel);
}

/* Explicit unabbreviated variable description (pure Arabic when is_ar=1) */
const char *mth_get_var_desc(int tool_id, int mode_sel, int var_idx, int is_ar)
{
    if (tool_id == TOOL_SECANT) {
        if (mode_sel == 1) {
            switch (var_idx) {
            case 0: return is_ar ? "معامل أس تكعيب"  : "Coeff of x^3";
            case 1: return is_ar ? "معامل التربيع"   : "Coeff of x^2";
            case 2: return is_ar ? "معامل السين"     : "Coeff of x";
            case 3: return is_ar ? "الرقم الثابت"    : "Constant term d";
            case 4: return is_ar ? "بداية الفترة"    : "Interval start x1";
            default:return is_ar ? "نهاية الفترة"    : "Interval end x2";
            }
        }
        if (mode_sel == 2) {
            switch (var_idx) {
            case 0: return is_ar ? "معامل الحد الأول"  : "First coeff a";
            case 1: return is_ar ? "أس الحد الأول"     : "First power p";
            case 2: return is_ar ? "معامل الحد الثاني" : "Second coeff b";
            case 3: return is_ar ? "أس الحد الثاني"    : "Second power q";
            case 4: return is_ar ? "الرقم الثابت"      : "Constant term c";
            case 5: return is_ar ? "بداية الفترة"      : "Interval start x1";
            default:return is_ar ? "نهاية الفترة"      : "Interval end x2";
            }
        }
        if (mode_sel == 3) {
            switch (var_idx) {
            case 0: return is_ar ? "معامل الجذر الخارجي"     : "Outer coeff a";
            case 1: return is_ar ? "معامل السين تحت الجذر"   : "Inner x coeff b";
            case 2: return is_ar ? "الرقم الثابت تحت الجذر"  : "Inner constant c";
            case 3: return is_ar ? "الرقم الثابت خارج الجذر" : "Outer constant d";
            case 4: return is_ar ? "بداية الفترة"            : "Interval start x1";
            default:return is_ar ? "نهاية الفترة"            : "Interval end x2";
            }
        }
        if (mode_sel == 4) {
            switch (var_idx) {
            case 0: return is_ar ? "قيمة البسط الثابت"     : "Numerator a";
            case 1: return is_ar ? "معامل السين بالمقام"   : "Denom x coeff b";
            case 2: return is_ar ? "الرقم الثابت بالمقام"  : "Denom constant c";
            case 3: return is_ar ? "بداية الفترة"          : "Interval start x1";
            default:return is_ar ? "نهاية الفترة"          : "Interval end x2";
            }
        }
    }
    if ((tool_id == TOOL_POLY || tool_id == TOOL_EVENODD) && mode_sel == 1) {
        switch (var_idx) {
        case 0: return is_ar ? "معامل الحد الأول"            : "Term 1 coeff c1";
        case 1: return is_ar ? "أس الحد الأول"               : "Term 1 power p1";
        case 2: return is_ar ? "معامل الحد الثاني"           : "Term 2 coeff c2";
        case 3: return is_ar ? "أس الحد الثاني"              : "Term 2 power p2";
        case 4: return is_ar ? "معامل الحد الثالث"           : "Term 3 coeff c3";
        case 5: return is_ar ? "أس الحد الثالث"              : "Term 3 power p3";
        case 6: return is_ar ? "الرقم الثابت والمقطع"        : "Constant / y-int k";
        case 7: return is_ar ? "قيمة المتغير الأولى"         : "First value x1";
        default:return is_ar ? "قيمة المتغير الثانية اختياري": "Second value (opt)";
        }
    }
    if (tool_id == TOOL_PARAB_REV && mode_sel >= 1) {
        if (var_idx == 0) return is_ar ? "إحداثي السين للرأس" : "Vertex X coord h";
        if (var_idx == 1) return is_ar ? "إحداثي الصاد للرأس" : "Vertex Y coord k";
        if (mode_sel == 1) return is_ar ? "قيمة معادلة الدليل الأفقي" : "Directrix y = d";
        return is_ar ? "قيمة معادلة الدليل الرأسي" : "Directrix x = d";
    }
    if (tool_id == TOOL_INTERVAL) {
        if (mode_sel == 13) {
            if (var_idx == 0) return is_ar ? "معامل التربيع بالمقام" : "Coeff of x^2";
            if (var_idx == 1) return is_ar ? "معامل السين بالمقام"   : "Coeff of x";
            return is_ar ? "الرقم الثابت بالمقام" : "Constant term c";
        }
        if (mode_sel >= 10 && mode_sel <= 12) {
            if (var_idx == 0) return is_ar ? "معامل المتغير" : "Variable coeff a";
            return is_ar ? "الرقم الثابت المضاف" : "Constant term b";
        }
        if (mode_sel == 14) {
            return is_ar ? "كثيرة الحدود مجالها جميع الأعداد الحقيقية" : "All real numbers";
        }
        if (var_idx == 0) return is_ar ? "قيمة الطرف الأول" : "Endpoint value a";
        return is_ar ? "قيمة الطرف الثاني" : "Endpoint value b";
    }
    if (tool_id == TOOL_LOG_EQ && mode_sel >= 1) {
        if (var_idx == 0) return is_ar ? "أساس اللوغاريتم الموجب" : "Log base b";
        return is_ar ? "العدد داخل اللوغاريتم" : "Argument x";
    }
    if ((tool_id == TOOL_PARAB_V || tool_id == TOOL_PARAB_H) && mode_sel == 1) {
        if (var_idx == 0) return is_ar ? "الإزاحة داخل القوس التربيعي" : "Shift inside square A";
        if (var_idx == 1) return is_ar ? "المعامل أمام القوس الخطي"     : "Outer coefficient M";
        return is_ar ? "الإزاحة داخل القوس الخطي" : "Shift inside linear B";
    }
    if (tool_id == TOOL_DISC && mode_sel == 1) {
        switch (var_idx) {
        case 0: return is_ar ? "النقطة المختبرة للاتصال" : "Test point x0";
        case 1: return is_ar ? "معامل التربيع بالبسط"    : "Num x^2 coeff p";
        case 2: return is_ar ? "معامل السين بالبسط"      : "Num x coeff q";
        case 3: return is_ar ? "الرقم الثابت بالبسط"     : "Num constant r";
        case 4: return is_ar ? "معامل السين بالمقام"     : "Den x coeff a";
        default:return is_ar ? "الرقم الثابت بالمقام"    : "Den constant b";
        }
    }
    if (tool_id == TOOL_INV_ZERO) {
        if (mode_sel == 1) {
            switch (var_idx) {
            case 0: return is_ar ? "معامل السين بالبسط"  : "Num x coeff a";
            case 1: return is_ar ? "الرقم الثابت بالبسط" : "Num constant b";
            case 2: return is_ar ? "معامل السين بالمقام" : "Den x coeff c";
            default:return is_ar ? "الرقم الثابت بالمقام": "Den constant d";
            }
        }
        if (mode_sel == 2) {
            switch (var_idx) {
            case 0: return is_ar ? "معامل السين تحت الجذر" : "Inner coeff a";
            case 1: return is_ar ? "الرقم الثابت تحت الجذر": "Inner constant b";
            default:return is_ar ? "الرقم الثابت خارج الجذر": "Outer shift c";
            }
        }
        if (mode_sel == 3) {
            switch (var_idx) {
            case 0: return is_ar ? "معامل المتغير" : "Coeff of x^n";
            case 1: return is_ar ? "قيمة الأس"     : "Exponent n";
            default:return is_ar ? "الرقم الثابت"  : "Constant term c";
            }
        }
    }
    if (tool_id == TOOL_COMP && mode_sel == 1) {
        switch (var_idx) {
        case 0: return is_ar ? "معامل السين للدالة الأولى"   : "f(x) x coeff m";
        case 1: return is_ar ? "الرقم الثابت للدالة الأولى"  : "f(x) constant n";
        case 2: return is_ar ? "معامل التربيع للدالة الثانية": "g(x) x^2 coeff a";
        case 3: return is_ar ? "معامل السين للدالة الثانية"  : "g(x) x coeff b";
        case 4: return is_ar ? "الرقم الثابت للدالة الثانية" : "g(x) constant c";
        default:return is_ar ? "قيمة التعويض المطلوبة"       : "Eval point c";
        }
    }
    if (tool_id == TOOL_COMP && mode_sel == 2) {
        switch (var_idx) {
        case 0: return is_ar ? "معامل القوة للدالة الأولى"   : "f(x) coeff a";
        case 1: return is_ar ? "أس الدالة الأولى"            : "f(x) power p";
        case 2: return is_ar ? "الرقم الثابت للدالة الأولى"  : "f(x) constant c";
        case 3: return is_ar ? "معامل السين للدالة الثانية"  : "g(x) x coeff m";
        case 4: return is_ar ? "الرقم الثابت للدالة الثانية" : "g(x) constant n";
        default:return is_ar ? "قيمة التعويض المطلوبة"       : "Eval point c";
        }
    }

    const MathToolDef *t = mth_get_tool(tool_id);
    if (var_idx < 0 || var_idx >= t->var_count) return "";
    return is_ar ? t->vars[var_idx].label_ar : t->vars[var_idx].label_en;
}

static const char *echo_val(const char *s, const char *def)
{
    return (s && s[0] != '\0') ? s : def;
}

static void hl_on(char *out, int out_sz, int cond)
{
    if (cond) append_str(out, out_sz, "\x01");
}

static void hl_off(char *out, int out_sz, int cond)
{
    if (cond) append_str(out, out_sz, "\x02");
}

static void append_echo_term(char *out, int out_sz, const char *raw, const char *def,
                             const char *suffix, int is_first, int hl)
{
    const char *val = echo_val(raw, def);
    if (!is_first && val[0] != '-') {
        append_str(out, out_sz, "+");
    }
    hl_on(out, out_sz, hl);
    append_str(out, out_sz, val);
    if (suffix && suffix[0]) append_str(out, out_sz, suffix);
    hl_off(out, out_sz, hl);
}

static void append_echo_shift(char *out, int out_sz, const char *var,
                              const char *raw, int sub_mode, int squared, int hl)
{
    const char *val = echo_val(raw, "0");
    hl_on(out, out_sz, hl);
    append_str(out, out_sz, "(");
    append_str(out, out_sz, var);
    if (sub_mode) {
        if (val[0] == '-') {
            append_str(out, out_sz, "+");
            append_str(out, out_sz, (val[1] != '\0') ? (val + 1) : "_");
        } else {
            append_str(out, out_sz, "-");
            append_str(out, out_sz, val);
        }
    } else {
        if (val[0] == '-') {
            append_str(out, out_sz, "-");
            append_str(out, out_sz, (val[1] != '\0') ? (val + 1) : "_");
        } else {
            append_str(out, out_sz, "+");
            append_str(out, out_sz, val);
        }
    }
    append_str(out, out_sz, ")");
    hl_off(out, out_sz, hl);
    if (squared) append_str(out, out_sz, "^2");
}

static void append_echo_pow_term(char *out, int out_sz,
                                 const char *raw_c, const char *def_c,
                                 const char *raw_p, const char *def_p,
                                 int is_first, int hl_c, int hl_p)
{
    const char *vc = echo_val(raw_c, def_c);
    const char *vp = echo_val(raw_p, def_p);
    if (!is_first && vc[0] != '-') {
        append_str(out, out_sz, "+");
    }
    hl_on(out, out_sz, hl_c);
    append_str(out, out_sz, vc);
    hl_off(out, out_sz, hl_c);
    append_str(out, out_sz, "x");
    hl_on(out, out_sz, hl_p);
    append_str(out, out_sz, "^");
    append_str(out, out_sz, vp);
    hl_off(out, out_sz, hl_p);
}

/* Pure-LTR entered-equation echo line with active-field \x01..\x02 Gold markers */
void mth_build_echo_hl(int tool_id, const char inputs[MTH_MAX_VARS][18],
                       int mode_sel, int quad_sel, int focus_var,
                       char *out, int out_sz)
{
    (void)quad_sel;
    out[0] = '\0';
    switch (tool_id) {
    case TOOL_SECANT:
        if (mode_sel == 1) {
            append_echo_term(out, out_sz, inputs[0], "0", "x^3", 1, focus_var == 0);
            append_echo_term(out, out_sz, inputs[1], "0", "x^2", 0, focus_var == 1);
            append_echo_term(out, out_sz, inputs[2], "0", "x",   0, focus_var == 2);
            append_echo_term(out, out_sz, inputs[3], "0", "",    0, focus_var == 3);
            append_str(out, out_sz, " on [");
            hl_on(out, out_sz, focus_var == 4);
            append_str(out, out_sz, echo_val(inputs[4], "_"));
            hl_off(out, out_sz, focus_var == 4);
            append_str(out, out_sz, ",");
            hl_on(out, out_sz, focus_var == 5);
            append_str(out, out_sz, echo_val(inputs[5], "_"));
            hl_off(out, out_sz, focus_var == 5);
            append_str(out, out_sz, "]");
        } else if (mode_sel == 2) {
            append_echo_pow_term(out, out_sz, inputs[0], "0", inputs[1], "4", 1, focus_var == 0, focus_var == 1);
            append_echo_pow_term(out, out_sz, inputs[2], "0", inputs[3], "2", 0, focus_var == 2, focus_var == 3);
            append_echo_term(out, out_sz, inputs[4], "0", "", 0, focus_var == 4);
            append_str(out, out_sz, " on [");
            hl_on(out, out_sz, focus_var == 5);
            append_str(out, out_sz, echo_val(inputs[5], "_"));
            hl_off(out, out_sz, focus_var == 5);
            append_str(out, out_sz, ",");
            hl_on(out, out_sz, focus_var == 6);
            append_str(out, out_sz, echo_val(inputs[6], "_"));
            hl_off(out, out_sz, focus_var == 6);
            append_str(out, out_sz, "]");
        } else if (mode_sel == 3) {
            hl_on(out, out_sz, focus_var == 0);
            append_str(out, out_sz, echo_val(inputs[0], "1"));
            hl_off(out, out_sz, focus_var == 0);
            append_str(out, out_sz, "*sqrt(");
            append_echo_term(out, out_sz, inputs[1], "1", "x", 1, focus_var == 1);
            append_echo_term(out, out_sz, inputs[2], "0", "",  0, focus_var == 2);
            append_str(out, out_sz, ")");
            append_echo_term(out, out_sz, inputs[3], "0", "",  0, focus_var == 3);
            append_str(out, out_sz, " [");
            hl_on(out, out_sz, focus_var == 4);
            append_str(out, out_sz, echo_val(inputs[4], "_"));
            hl_off(out, out_sz, focus_var == 4);
            append_str(out, out_sz, ",");
            hl_on(out, out_sz, focus_var == 5);
            append_str(out, out_sz, echo_val(inputs[5], "_"));
            hl_off(out, out_sz, focus_var == 5);
            append_str(out, out_sz, "]");
        } else if (mode_sel == 4) {
            hl_on(out, out_sz, focus_var == 0);
            append_str(out, out_sz, echo_val(inputs[0], "1"));
            hl_off(out, out_sz, focus_var == 0);
            append_str(out, out_sz, "/(");
            append_echo_term(out, out_sz, inputs[1], "1", "x", 1, focus_var == 1);
            append_echo_term(out, out_sz, inputs[2], "0", "",  0, focus_var == 2);
            append_str(out, out_sz, ") on [");
            hl_on(out, out_sz, focus_var == 3);
            append_str(out, out_sz, echo_val(inputs[3], "_"));
            hl_off(out, out_sz, focus_var == 3);
            append_str(out, out_sz, ",");
            hl_on(out, out_sz, focus_var == 4);
            append_str(out, out_sz, echo_val(inputs[4], "_"));
            hl_off(out, out_sz, focus_var == 4);
            append_str(out, out_sz, "]");
        } else {
            append_str(out, out_sz, "(");
            hl_on(out, out_sz, focus_var == 0);
            append_str(out, out_sz, echo_val(inputs[0], "_"));
            hl_off(out, out_sz, focus_var == 0);
            append_str(out, out_sz, ",");
            hl_on(out, out_sz, focus_var == 1);
            append_str(out, out_sz, echo_val(inputs[1], "_"));
            hl_off(out, out_sz, focus_var == 1);
            append_str(out, out_sz, ") -> (");
            hl_on(out, out_sz, focus_var == 2);
            append_str(out, out_sz, echo_val(inputs[2], "_"));
            hl_off(out, out_sz, focus_var == 2);
            append_str(out, out_sz, ",");
            hl_on(out, out_sz, focus_var == 3);
            append_str(out, out_sz, echo_val(inputs[3], "_"));
            hl_off(out, out_sz, focus_var == 3);
            append_str(out, out_sz, ")");
        }
        break;
    case TOOL_POLY:
        if (mode_sel == 1) {
            append_echo_pow_term(out, out_sz, inputs[0], "0", inputs[1], "4", 1, focus_var == 0, focus_var == 1);
            append_echo_pow_term(out, out_sz, inputs[2], "0", inputs[3], "2", 0, focus_var == 2, focus_var == 3);
            append_echo_pow_term(out, out_sz, inputs[4], "0", inputs[5], "1", 0, focus_var == 4, focus_var == 5);
            append_echo_term(out, out_sz, inputs[6], "0", "", 0, focus_var == 6);
            append_str(out, out_sz, " ");
            hl_on(out, out_sz, focus_var == 7);
            append_str(out, out_sz, "x1=");
            append_str(out, out_sz, echo_val(inputs[7], "_"));
            hl_off(out, out_sz, focus_var == 7);
            if (focus_var == 8 || inputs[8][0] != '\0') {
                append_str(out, out_sz, " ");
                hl_on(out, out_sz, focus_var == 8);
                append_str(out, out_sz, "x2=");
                append_str(out, out_sz, echo_val(inputs[8], "_"));
                hl_off(out, out_sz, focus_var == 8);
            }
        } else {
            append_echo_term(out, out_sz, inputs[0], "0", "x^3", 1, focus_var == 0);
            append_echo_term(out, out_sz, inputs[1], "0", "x^2", 0, focus_var == 1);
            append_echo_term(out, out_sz, inputs[2], "0", "x",   0, focus_var == 2);
            append_echo_term(out, out_sz, inputs[3], "0", "",    0, focus_var == 3);
            append_str(out, out_sz, "  ");
            hl_on(out, out_sz, focus_var == 4);
            append_str(out, out_sz, "x1=");
            append_str(out, out_sz, echo_val(inputs[4], "_"));
            hl_off(out, out_sz, focus_var == 4);
            if (focus_var == 5 || inputs[5][0] != '\0') {
                append_str(out, out_sz, " ");
                hl_on(out, out_sz, focus_var == 5);
                append_str(out, out_sz, "x2=");
                append_str(out, out_sz, echo_val(inputs[5], "_"));
                hl_off(out, out_sz, focus_var == 5);
            }
        }
        break;
    case TOOL_QUAD:
        append_echo_term(out, out_sz, inputs[0], "_", "x^2", 1, focus_var == 0);
        append_echo_term(out, out_sz, inputs[1], "0", "x",   0, focus_var == 1);
        append_echo_term(out, out_sz, inputs[2], "0", "",    0, focus_var == 2);
        append_str(out, out_sz, " = 0");
        break;
    case TOOL_INTERVAL:
        if (mode_sel == 10) {
            append_str(out, out_sz, "sqrt(");
            append_echo_term(out, out_sz, inputs[0], "_", "x", 1, focus_var == 0);
            append_echo_term(out, out_sz, inputs[1], "0", "",  0, focus_var == 1);
            append_str(out, out_sz, ")");
        } else if (mode_sel == 11) {
            append_str(out, out_sz, "1/sqrt(");
            append_echo_term(out, out_sz, inputs[0], "_", "x", 1, focus_var == 0);
            append_echo_term(out, out_sz, inputs[1], "0", "",  0, focus_var == 1);
            append_str(out, out_sz, ")");
        } else if (mode_sel == 12) {
            append_str(out, out_sz, "1/(");
            append_echo_term(out, out_sz, inputs[0], "_", "x", 1, focus_var == 0);
            append_echo_term(out, out_sz, inputs[1], "0", "",  0, focus_var == 1);
            append_str(out, out_sz, ")");
        } else if (mode_sel == 13) {
            append_str(out, out_sz, "1/(");
            append_echo_term(out, out_sz, inputs[0], "_", "x^2", 1, focus_var == 0);
            append_echo_term(out, out_sz, inputs[1], "0", "x",   0, focus_var == 1);
            append_echo_term(out, out_sz, inputs[2], "0", "",    0, focus_var == 2);
            append_str(out, out_sz, ")");
        } else if (mode_sel == 14) {
            set_str(out, out_sz, "Polynomial -> all real R");
        } else {
            hl_on(out, out_sz, focus_var == 0);
            append_str(out, out_sz, "a=");
            append_str(out, out_sz, echo_val(inputs[0], "_"));
            hl_off(out, out_sz, focus_var == 0);
            if (mode_sel >= 5) {
                append_str(out, out_sz, "  ");
                hl_on(out, out_sz, focus_var == 1);
                append_str(out, out_sz, "b=");
                append_str(out, out_sz, echo_val(inputs[1], "_"));
                hl_off(out, out_sz, focus_var == 1);
            }
        }
        break;
    case TOOL_COMPOUND:
        hl_on(out, out_sz, focus_var == 0);
        append_str(out, out_sz, "P="); append_str(out, out_sz, echo_val(inputs[0], "_"));
        hl_off(out, out_sz, focus_var == 0);
        append_str(out, out_sz, " ");
        hl_on(out, out_sz, focus_var == 1);
        append_str(out, out_sz, "r="); append_str(out, out_sz, echo_val(inputs[1], "_"));
        if (inputs[1][0] != '\0' && parse_double(inputs[1], &g_echo_rate) && g_echo_rate > 1.0) {
            append_str(out, out_sz, "%");
        }
        hl_off(out, out_sz, focus_var == 1);
        append_str(out, out_sz, " ");
        hl_on(out, out_sz, focus_var == 2);
        append_str(out, out_sz, "n="); append_str(out, out_sz, echo_val(inputs[2], "_"));
        hl_off(out, out_sz, focus_var == 2);
        append_str(out, out_sz, " ");
        hl_on(out, out_sz, focus_var == 3);
        append_str(out, out_sz, "t="); append_str(out, out_sz, echo_val(inputs[3], "_"));
        hl_off(out, out_sz, focus_var == 3);
        break;
    case TOOL_LOG:
        append_str(out, out_sz, "log_");
        hl_on(out, out_sz, focus_var == 0);
        append_str(out, out_sz, echo_val(inputs[0], "_"));
        hl_off(out, out_sz, focus_var == 0);
        append_str(out, out_sz, "(");
        hl_on(out, out_sz, focus_var == 1);
        append_str(out, out_sz, echo_val(inputs[1], "_"));
        hl_off(out, out_sz, focus_var == 1);
        append_str(out, out_sz, ")");
        break;
    case TOOL_EXP_GEN:
        hl_on(out, out_sz, focus_var == 0);
        append_str(out, out_sz, echo_val(inputs[0], "_"));
        hl_off(out, out_sz, focus_var == 0);
        append_str(out, out_sz, "^(");
        append_echo_term(out, out_sz, inputs[1], "1", "x", 1, focus_var == 1);
        append_echo_term(out, out_sz, inputs[2], "0", "",  0, focus_var == 2);
        append_str(out, out_sz, ")=");
        hl_on(out, out_sz, focus_var == 3);
        append_str(out, out_sz, echo_val(inputs[3], "_"));
        hl_off(out, out_sz, focus_var == 3);
        append_str(out, out_sz, "^(");
        append_echo_term(out, out_sz, inputs[4], "0", "x", 1, focus_var == 4);
        append_echo_term(out, out_sz, inputs[5], "1", "",  0, focus_var == 5);
        append_str(out, out_sz, ")");
        break;
    case TOOL_LOG_EQ:
        if (mode_sel == 0) {
            append_str(out, out_sz, "log_");
            hl_on(out, out_sz, focus_var == 0);
            append_str(out, out_sz, echo_val(inputs[0], "_"));
            hl_off(out, out_sz, focus_var == 0);
            append_str(out, out_sz, "(");
            append_echo_term(out, out_sz, inputs[1], "1", "x", 1, focus_var == 1);
            append_echo_term(out, out_sz, inputs[2], "0", "",  0, focus_var == 2);
            append_str(out, out_sz, ") = ");
            hl_on(out, out_sz, focus_var == 3);
            append_str(out, out_sz, echo_val(inputs[3], "_"));
            hl_off(out, out_sz, focus_var == 3);
        } else if (mode_sel == 1) {
            append_str(out, out_sz, "log_");
            hl_on(out, out_sz, focus_var == 0);
            append_str(out, out_sz, echo_val(inputs[0], "_"));
            hl_off(out, out_sz, focus_var == 0);
            append_str(out, out_sz, "(");
            hl_on(out, out_sz, focus_var == 1);
            append_str(out, out_sz, echo_val(inputs[1], "_"));
            hl_off(out, out_sz, focus_var == 1);
            append_str(out, out_sz, ")");
        } else {
            append_str(out, out_sz, "log(");
            hl_on(out, out_sz, focus_var == 1);
            append_str(out, out_sz, echo_val(inputs[1], "_"));
            hl_off(out, out_sz, focus_var == 1);
            append_str(out, out_sz, ") / log(");
            hl_on(out, out_sz, focus_var == 0);
            append_str(out, out_sz, echo_val(inputs[0], "_"));
            hl_off(out, out_sz, focus_var == 0);
            append_str(out, out_sz, ")");
        }
        break;
    case TOOL_TRIG_EQ:
        hl_on(out, out_sz, focus_var == 0);
        append_str(out, out_sz, echo_val(inputs[0], "1"));
        hl_off(out, out_sz, focus_var == 0);
        append_str(out, out_sz, "*");
        append_str(out, out_sz, mth_teq_name(mode_sel));
        append_str(out, out_sz, "(\xCE\xB8)");
        append_echo_term(out, out_sz, inputs[1], "0", "", 0, focus_var == 1);
        append_str(out, out_sz, " = ");
        hl_on(out, out_sz, focus_var == 2);
        append_str(out, out_sz, echo_val(inputs[2], "0"));
        hl_off(out, out_sz, focus_var == 2);
        break;
    case TOOL_PARAB_V:
        if (mode_sel == 1) {
            append_echo_shift(out, out_sz, "x", inputs[0], 0, 1, focus_var == 0);
            append_str(out, out_sz, " = ");
            hl_on(out, out_sz, focus_var == 1);
            append_str(out, out_sz, echo_val(inputs[1], "_"));
            hl_off(out, out_sz, focus_var == 1);
            append_echo_shift(out, out_sz, "y", inputs[2], 0, 0, focus_var == 2);
        } else {
            append_echo_shift(out, out_sz, "x", inputs[0], 1, 1, focus_var == 0);
            append_str(out, out_sz, " = ");
            hl_on(out, out_sz, focus_var == 2);
            append_str(out, out_sz, echo_val(inputs[2], "_"));
            hl_off(out, out_sz, focus_var == 2);
            append_echo_shift(out, out_sz, "y", inputs[1], 1, 0, focus_var == 1);
        }
        break;
    case TOOL_PARAB_H:
        if (mode_sel == 1) {
            append_echo_shift(out, out_sz, "y", inputs[0], 0, 1, focus_var == 0);
            append_str(out, out_sz, " = ");
            hl_on(out, out_sz, focus_var == 1);
            append_str(out, out_sz, echo_val(inputs[1], "_"));
            hl_off(out, out_sz, focus_var == 1);
            append_echo_shift(out, out_sz, "x", inputs[2], 0, 0, focus_var == 2);
        } else {
            append_echo_shift(out, out_sz, "y", inputs[1], 1, 1, focus_var == 1);
            append_str(out, out_sz, " = ");
            hl_on(out, out_sz, focus_var == 2);
            append_str(out, out_sz, echo_val(inputs[2], "_"));
            hl_off(out, out_sz, focus_var == 2);
            append_echo_shift(out, out_sz, "x", inputs[0], 1, 0, focus_var == 0);
        }
        break;
    case TOOL_PARAB_REV:
        if (mode_sel == 1 || mode_sel == 2) {
            append_str(out, out_sz, "V=(");
            hl_on(out, out_sz, focus_var == 0);
            append_str(out, out_sz, echo_val(inputs[0], "_"));
            hl_off(out, out_sz, focus_var == 0);
            append_str(out, out_sz, ",");
            hl_on(out, out_sz, focus_var == 1);
            append_str(out, out_sz, echo_val(inputs[1], "_"));
            hl_off(out, out_sz, focus_var == 1);
            append_str(out, out_sz, ")  Dir: ");
            hl_on(out, out_sz, focus_var == 2);
            append_str(out, out_sz, (mode_sel == 1) ? "y=" : "x=");
            append_str(out, out_sz, echo_val(inputs[2], "_"));
            hl_off(out, out_sz, focus_var == 2);
        } else {
            append_str(out, out_sz, "V=(");
            hl_on(out, out_sz, focus_var == 0);
            append_str(out, out_sz, echo_val(inputs[0], "_"));
            hl_off(out, out_sz, focus_var == 0);
            append_str(out, out_sz, ",");
            hl_on(out, out_sz, focus_var == 1);
            append_str(out, out_sz, echo_val(inputs[1], "_"));
            hl_off(out, out_sz, focus_var == 1);
            append_str(out, out_sz, ")  F=(");
            hl_on(out, out_sz, focus_var == 2);
            append_str(out, out_sz, echo_val(inputs[2], "_"));
            hl_off(out, out_sz, focus_var == 2);
            append_str(out, out_sz, ",");
            hl_on(out, out_sz, focus_var == 3);
            append_str(out, out_sz, echo_val(inputs[3], "_"));
            hl_off(out, out_sz, focus_var == 3);
            append_str(out, out_sz, ")");
        }
        break;
    case TOOL_DISC:
        if (mode_sel == 1) {
            append_str(out, out_sz, "(");
            append_echo_term(out, out_sz, inputs[1], "0", "x^2", 1, focus_var == 1);
            append_echo_term(out, out_sz, inputs[2], "0", "x",   0, focus_var == 2);
            append_echo_term(out, out_sz, inputs[3], "0", "",    0, focus_var == 3);
            append_str(out, out_sz, ")/(");
            append_echo_term(out, out_sz, inputs[4], "0", "x",   1, focus_var == 4);
            append_echo_term(out, out_sz, inputs[5], "0", "",    0, focus_var == 5);
            append_str(out, out_sz, ") ");
            hl_on(out, out_sz, focus_var == 0);
            append_str(out, out_sz, "@");
            append_str(out, out_sz, echo_val(inputs[0], "_"));
            hl_off(out, out_sz, focus_var == 0);
        } else {
            hl_on(out, out_sz, focus_var == 0);
            append_str(out, out_sz, "x0=");
            append_str(out, out_sz, echo_val(inputs[0], "_"));
            hl_off(out, out_sz, focus_var == 0);
            append_str(out, out_sz, "  P1=");
            append_echo_term(out, out_sz, inputs[1], "0", "x", 1, focus_var == 1);
            append_echo_term(out, out_sz, inputs[2], "0", "",  0, focus_var == 2);
            append_str(out, out_sz, "  P2=");
            append_echo_term(out, out_sz, inputs[3], "0", "x", 1, focus_var == 3);
            append_echo_term(out, out_sz, inputs[4], "0", "",  0, focus_var == 4);
        }
        break;
    case TOOL_EVENODD:
        if (mode_sel == 1) {
            append_echo_pow_term(out, out_sz, inputs[0], "0", inputs[1], "4", 1, focus_var == 0, focus_var == 1);
            append_echo_pow_term(out, out_sz, inputs[2], "0", inputs[3], "2", 0, focus_var == 2, focus_var == 3);
            append_echo_pow_term(out, out_sz, inputs[4], "0", inputs[5], "1", 0, focus_var == 4, focus_var == 5);
            append_echo_term(out, out_sz, inputs[6], "0", "", 0, focus_var == 6);
        } else {
            hl_on(out, out_sz, focus_var == 0);
            append_str(out, out_sz, "a5="); append_str(out, out_sz, echo_val(inputs[0], "0"));
            hl_off(out, out_sz, focus_var == 0);
            append_str(out, out_sz, " ");
            hl_on(out, out_sz, focus_var == 1);
            append_str(out, out_sz, "a4="); append_str(out, out_sz, echo_val(inputs[1], "0"));
            hl_off(out, out_sz, focus_var == 1);
            append_str(out, out_sz, " ");
            hl_on(out, out_sz, focus_var == 2);
            append_str(out, out_sz, "a3="); append_str(out, out_sz, echo_val(inputs[2], "0"));
            hl_off(out, out_sz, focus_var == 2);
            append_str(out, out_sz, " ");
            hl_on(out, out_sz, focus_var == 3);
            append_str(out, out_sz, "a2="); append_str(out, out_sz, echo_val(inputs[3], "0"));
            hl_off(out, out_sz, focus_var == 3);
            append_str(out, out_sz, " ");
            hl_on(out, out_sz, focus_var == 4);
            append_str(out, out_sz, "a1="); append_str(out, out_sz, echo_val(inputs[4], "0"));
            hl_off(out, out_sz, focus_var == 4);
            append_str(out, out_sz, " ");
            hl_on(out, out_sz, focus_var == 5);
            append_str(out, out_sz, "a0="); append_str(out, out_sz, echo_val(inputs[5], "0"));
            hl_off(out, out_sz, focus_var == 5);
        }
        break;
    case TOOL_INV_ZERO:
        if (mode_sel == 1) {
            append_str(out, out_sz, "(");
            append_echo_term(out, out_sz, inputs[0], "_", "x", 1, focus_var == 0);
            append_echo_term(out, out_sz, inputs[1], "0", "",  0, focus_var == 1);
            append_str(out, out_sz, ")/(");
            append_echo_term(out, out_sz, inputs[2], "0", "x", 1, focus_var == 2);
            append_echo_term(out, out_sz, inputs[3], "0", "",  0, focus_var == 3);
            append_str(out, out_sz, ")");
        } else if (mode_sel == 2) {
            append_str(out, out_sz, "sqrt(");
            append_echo_term(out, out_sz, inputs[0], "_", "x", 1, focus_var == 0);
            append_echo_term(out, out_sz, inputs[1], "0", "",  0, focus_var == 1);
            append_str(out, out_sz, ")");
            append_echo_term(out, out_sz, inputs[2], "0", "",  0, focus_var == 2);
        } else if (mode_sel == 3) {
            append_str(out, out_sz, "f(x) = ");
            append_echo_pow_term(out, out_sz, inputs[0], "1", inputs[1], "3", 1, focus_var == 0, focus_var == 1);
            append_echo_term(out, out_sz, inputs[2], "0", "", 0, focus_var == 2);
        } else {
            append_str(out, out_sz, "f(x) = ");
            append_echo_term(out, out_sz, inputs[0], "_", "x", 1, focus_var == 0);
            append_echo_term(out, out_sz, inputs[1], "0", "",  0, focus_var == 1);
        }
        break;
    case TOOL_COMP:
        if (mode_sel == 1) {
            append_str(out, out_sz, "f=");
            append_echo_term(out, out_sz, inputs[0], "0", "x", 1, focus_var == 0);
            append_echo_term(out, out_sz, inputs[1], "0", "",  0, focus_var == 1);
            append_str(out, out_sz, " g=");
            append_echo_term(out, out_sz, inputs[2], "0", "x^2", 1, focus_var == 2);
            append_echo_term(out, out_sz, inputs[3], "0", "x",   0, focus_var == 3);
            append_echo_term(out, out_sz, inputs[4], "0", "",    0, focus_var == 4);
        } else if (mode_sel == 2) {
            append_str(out, out_sz, "f=");
            append_echo_pow_term(out, out_sz, inputs[0], "1", inputs[1], "3", 1, focus_var == 0, focus_var == 1);
            append_echo_term(out, out_sz, inputs[2], "0", "", 0, focus_var == 2);
            append_str(out, out_sz, " g=");
            append_echo_term(out, out_sz, inputs[3], "1", "x", 1, focus_var == 3);
            append_echo_term(out, out_sz, inputs[4], "0", "",  0, focus_var == 4);
        } else {
            append_str(out, out_sz, "f=");
            append_echo_term(out, out_sz, inputs[0], "0", "x^2", 1, focus_var == 0);
            append_echo_term(out, out_sz, inputs[1], "0", "x",   0, focus_var == 1);
            append_echo_term(out, out_sz, inputs[2], "0", "",    0, focus_var == 2);
            append_str(out, out_sz, " g=");
            append_echo_term(out, out_sz, inputs[3], "0", "x",   1, focus_var == 3);
            append_echo_term(out, out_sz, inputs[4], "0", "",    0, focus_var == 4);
        }
        append_str(out, out_sz, " ");
        hl_on(out, out_sz, focus_var == 5);
        append_str(out, out_sz, "c=");
        append_str(out, out_sz, echo_val(inputs[5], "0"));
        hl_off(out, out_sz, focus_var == 5);
        break;
    default:
        break;
    }
}

void mth_build_echo(int tool_id, const char inputs[MTH_MAX_VARS][18],
                    int mode_sel, int quad_sel, char *out, int out_sz)
{
    mth_build_echo_hl(tool_id, inputs, mode_sel, quad_sel, -1, out, out_sz);
}

/* Safe real power x^p supporting negative bases with integer exponents */
static int safe_pow(double x, double p, double *out)
{
    if (!isfinite(x) || !isfinite(p)) return 0;
    if (fabs(p) < 1e-12) {
        *out = 1.0;
        return 1;
    }
    if (x > 0.0) {
        double r = pow(x, p);
        if (!isfinite(r)) return 0;
        *out = clean_zero(r);
        return 1;
    }
    if (fabs(x) < 1e-12) {
        if (p > 0.0) {
            *out = 0.0;
            return 1;
        }
        return 0;
    }
    /* x < 0: allow integer exponents only */
    double rp = floor(p + 0.5);
    if (fabs(p - rp) < 1e-9 && fabs(rp) <= 1000.0) {
        double r = pow(-x, rp);
        if (!isfinite(r)) return 0;
        int ip = (int)rp;
        *out = clean_zero((ip & 1) ? -r : r);
        return 1;
    }
    return 0;
}

/* 1. Secant slope from 2 points */
int mth_solve_secant(double x1, double y1, double x2, double y2,
                     double *m_out, char *err_out, int err_sz)
{
    if (fabs(x2 - x1) < 1e-12) {
        set_err(err_out, err_sz, "خطأ رياضي المقام يساوي صفرا");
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

static int eval_pow2(double a, double p, double b, double q, double c,
                     double x, double *y_out, char *err_out, int err_sz)
{
    double t1 = 0.0, t2 = 0.0;
    if (fabs(a) >= 1e-12) {
        if (!safe_pow(x, p, &t1)) {
            set_err(err_out, err_sz, "خطأ القيمة غير معرفة عند هذه النقطة");
            return 0;
        }
        t1 *= a;
    }
    if (fabs(b) >= 1e-12) {
        if (!safe_pow(x, q, &t2)) {
            set_err(err_out, err_sz, "خطأ القيمة غير معرفة عند هذه النقطة");
            return 0;
        }
        t2 *= b;
    }
    double y = t1 + t2 + c;
    if (!isfinite(y)) {
        set_err(err_out, err_sz, "خطأ رياضي تجاوز القيمة");
        return 0;
    }
    *y_out = clean_zero(y);
    return 1;
}

/* 1c. Secant slope for free-exponent function a*x^p + b*x^q + c on [x1, x2] */
int mth_solve_secant_pow(double a, double p, double b, double q, double c,
                         double x1, double x2,
                         double *fx1_out, double *fx2_out, double *m_out,
                         char *err_out, int err_sz)
{
    if (fabs(x2 - x1) < 1e-12) {
        set_err(err_out, err_sz, "خطأ رياضي المقام يساوي صفرا");
        return 0;
    }
    double y1 = 0.0, y2 = 0.0;
    if (!eval_pow2(a, p, b, q, c, x1, &y1, err_out, err_sz)) return 0;
    if (!eval_pow2(a, p, b, q, c, x2, &y2, err_out, err_sz)) return 0;
    double m = (y2 - y1) / (x2 - x1);
    if (!isfinite(m)) {
        set_err(err_out, err_sz, "خطأ رياضي");
        return 0;
    }
    *fx1_out = y1;
    *fx2_out = y2;
    *m_out = clean_zero(m);
    return 1;
}

/* 1d. Secant slope for root function a*sqrt(b*x + c) + d on [x1, x2] */
int mth_solve_secant_root(double a, double b, double c, double d,
                          double x1, double x2,
                          double *fx1_out, double *fx2_out, double *m_out,
                          char *err_out, int err_sz)
{
    if (fabs(x2 - x1) < 1e-12) {
        set_err(err_out, err_sz, "خطأ رياضي المقام يساوي صفرا");
        return 0;
    }
    double u1 = b * x1 + c;
    double u2 = b * x2 + c;
    if (u1 < -1e-12 || u2 < -1e-12) {
        set_err(err_out, err_sz, "خطأ ما تحت الجذر سالب");
        return 0;
    }
    double y1 = a * sqrt(u1 > 0.0 ? u1 : 0.0) + d;
    double y2 = a * sqrt(u2 > 0.0 ? u2 : 0.0) + d;
    double m = (y2 - y1) / (x2 - x1);
    if (!isfinite(y1) || !isfinite(y2) || !isfinite(m)) {
        set_err(err_out, err_sz, "خطأ رياضي");
        return 0;
    }
    *fx1_out = clean_zero(y1);
    *fx2_out = clean_zero(y2);
    *m_out = clean_zero(m);
    return 1;
}

/* 1e. Secant slope for fraction function a / (b*x + c) on [x1, x2] */
int mth_solve_secant_frac(double a, double b, double c,
                          double x1, double x2,
                          double *fx1_out, double *fx2_out, double *m_out,
                          char *err_out, int err_sz)
{
    if (fabs(x2 - x1) < 1e-12) {
        set_err(err_out, err_sz, "خطأ رياضي المقام يساوي صفرا");
        return 0;
    }
    double d1 = b * x1 + c;
    double d2 = b * x2 + c;
    if (fabs(d1) < 1e-12 || fabs(d2) < 1e-12) {
        set_err(err_out, err_sz, "خطأ المقام يساوي صفرا");
        return 0;
    }
    double y1 = a / d1;
    double y2 = a / d2;
    double m = (y2 - y1) / (x2 - x1);
    if (!isfinite(y1) || !isfinite(y2) || !isfinite(m)) {
        set_err(err_out, err_sz, "خطأ رياضي");
        return 0;
    }
    *fx1_out = clean_zero(y1);
    *fx2_out = clean_zero(y2);
    *m_out = clean_zero(m);
    return 1;
}

/* 2b. Free-exponent polynomial/power: c1*x^p1 + c2*x^p2 + c3*x^p3 + k */
static int eval_pow3(double c1, double p1, double c2, double p2,
                     double c3, double p3, double k,
                     double x, double *y_out, char *err_out, int err_sz)
{
    double y = k;
    double cs[3] = { c1, c2, c3 };
    double ps[3] = { p1, p2, p3 };
    for (int i = 0; i < 3; i++) {
        if (fabs(cs[i]) >= 1e-12) {
            double t = 0.0;
            if (!safe_pow(x, ps[i], &t)) {
                set_err(err_out, err_sz, "خطأ القيمة غير معرفة عند هذه النقطة");
                return 0;
            }
            y += cs[i] * t;
        }
    }
    if (!isfinite(y)) {
        set_err(err_out, err_sz, "خطأ رياضي تجاوز القيمة");
        return 0;
    }
    *y_out = clean_zero(y);
    return 1;
}

int mth_solve_pow_poly(double c1, double p1, double c2, double p2,
                       double c3, double p3, double k,
                       int eval_x1, double x1, int has_x2, double x2,
                       PolyRes *res, int *yint_def_out,
                       char *err_out, int err_sz)
{
    res->fx1 = 0.0;
    res->fx2 = 0.0;
    res->has_x2 = has_x2;
    res->has_msec = 0;
    res->m_sec = 0.0;

    int has_even = (fabs(k) >= 1e-12);
    int has_odd = 0;
    int has_non_int = 0;
    int yint_def = 1;
    double yint = k;

    double cs[3] = { c1, c2, c3 };
    double ps[3] = { p1, p2, p3 };
    for (int i = 0; i < 3; i++) {
        if (fabs(cs[i]) < 1e-12) continue;
        if (ps[i] < -1e-12) yint_def = 0;
        else if (fabs(ps[i]) < 1e-12) yint += cs[i];

        double rp = floor(ps[i] + 0.5);
        if (fabs(ps[i] - rp) < 1e-9 && fabs(rp) <= 1000.0) {
            int ip = (int)rp;
            if ((ip & 1) == 0) has_even = 1;
            else               has_odd  = 1;
        } else {
            has_non_int = 1;
        }
    }

    if (has_non_int)            res->sym_type = 0;
    else if (!has_even && !has_odd) res->sym_type = 3;
    else if (has_even && !has_odd)  res->sym_type = 1;
    else if (has_odd && !has_even)  res->sym_type = 2;
    else                            res->sym_type = 0;

    res->y_int = yint_def ? clean_zero(yint) : 0.0;
    if (yint_def_out) *yint_def_out = yint_def;

    if (eval_x1) {
        if (!eval_pow3(c1, p1, c2, p2, c3, p3, k, x1, &res->fx1, err_out, err_sz)) return 0;
        if (has_x2) {
            if (!eval_pow3(c1, p1, c2, p2, c3, p3, k, x2, &res->fx2, err_out, err_sz)) return 0;
            if (fabs(x2 - x1) >= 1e-12) {
                res->m_sec = clean_zero((res->fx2 - res->fx1) / (x2 - x1));
                res->has_msec = 1;
            }
        }
    }
    return 1;
}

/* 2. Cubic polynomial eval + y-intercept + symmetry + optional m_sec */
int mth_solve_poly(double a, double b, double c, double d,
                   double x1, int has_x2, double x2,
                   PolyRes *res, char *err_out, int err_sz)
{
    double y1 = ((a * x1 + b) * x1 + c) * x1 + d;
    if (!isfinite(y1)) {
        set_err(err_out, err_sz, "خطأ رياضي تجاوز القيمة");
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
            set_err(err_out, err_sz, "خطأ رياضي تجاوز القيمة");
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
    if (za && zc) res->sym_type = 1;
    else if (zb && zd) res->sym_type = 2;
    else res->sym_type = 0;
    return 1;
}

/* 3. Quadratic equation + vertex + min/max */
int mth_solve_quad(double a, double b, double c,
                   QuadRes *res, char *err_out, int err_sz)
{
    if (fabs(a) < 1e-12) {
        set_err(err_out, err_sz, "خطأ يجب أن لا يساوي المعامل التربيعي صفرا");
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

/* 4. Interval notation converter & domain patterns (modes 1..14): all 3 forms */
int mth_solve_interval_all(int mode, double a, double b,
                           char *int_out, int int_sz,
                           char *ineq_out, int ineq_sz,
                           char *set_out, int set_sz,
                           char *err_out, int err_sz)
{
    if (mode < 1 || mode > 14 || !int_out || int_sz < 16) {
        set_err(err_out, err_sz, "خطأ نوع غير صالح");
        return 0;
    }

    if (mode == 14) {
        set_str(int_out, int_sz, "(-inf, inf)");
        if (ineq_out && ineq_sz > 0) set_str(ineq_out, ineq_sz, "x in R");
        if (set_out && set_sz > 0)   set_str(set_out, set_sz, "{x | x in R}");
        return 1;
    }

    if (mode == 10 || mode == 11) {
        if (fabs(a) < 1e-12) {
            set_err(err_out, err_sz, "خطأ معامل المتغير لا يساوي صفرا");
            return 0;
        }
        double r = clean_zero(-b / a);
        format_double(r, g_num1, sizeof(g_num1));
        int closed = (mode == 10);
        if (a > 0.0) {
            set_str(int_out, int_sz, closed ? "[" : "(");
            append_str(int_out, int_sz, g_num1);
            append_str(int_out, int_sz, ", inf)");
            if (ineq_out && ineq_sz > 0) {
                set_str(ineq_out, ineq_sz, closed ? "x >= " : "x > ");
                append_str(ineq_out, ineq_sz, g_num1);
            }
        } else {
            set_str(int_out, int_sz, "(-inf, ");
            append_str(int_out, int_sz, g_num1);
            append_str(int_out, int_sz, closed ? "]" : ")");
            if (ineq_out && ineq_sz > 0) {
                set_str(ineq_out, ineq_sz, closed ? "x <= " : "x < ");
                append_str(ineq_out, ineq_sz, g_num1);
            }
        }
        if (set_out && set_sz > 0 && ineq_out) {
            set_str(set_out, set_sz, "{x | ");
            append_str(set_out, set_sz, ineq_out);
            append_str(set_out, set_sz, ", x in R}");
        }
        return 1;
    }

    if (mode == 12) {
        if (fabs(a) < 1e-12) {
            set_err(err_out, err_sz, "خطأ معامل المتغير لا يساوي صفرا");
            return 0;
        }
        double r = clean_zero(-b / a);
        format_double(r, g_num1, sizeof(g_num1));
        set_str(int_out, int_sz, "R - {");
        append_str(int_out, int_sz, g_num1);
        append_str(int_out, int_sz, "}");
        if (ineq_out && ineq_sz > 0) {
            set_str(ineq_out, ineq_sz, "x != ");
            append_str(ineq_out, ineq_sz, g_num1);
        }
        if (set_out && set_sz > 0) {
            set_str(set_out, set_sz, "{x | x != ");
            append_str(set_out, set_sz, g_num1);
            append_str(set_out, set_sz, ", x in R}");
        }
        return 1;
    }

    if (mode >= 5 && mode <= 9 && a > b + 1e-12) {
        set_err(err_out, err_sz, "خطأ يجب أن يكون الطرف الأول أصغر من الثاني");
        return 0;
    }

    format_double(clean_zero(a), g_num1, sizeof(g_num1));
    format_double(clean_zero(b), g_num2, sizeof(g_num2));

    switch (mode) {
    case 1:
        set_str(int_out, int_sz, "["); append_str(int_out, int_sz, g_num1); append_str(int_out, int_sz, ", inf)");
        if (ineq_out && ineq_sz > 0) { set_str(ineq_out, ineq_sz, "x >= "); append_str(ineq_out, ineq_sz, g_num1); }
        break;
    case 2:
        set_str(int_out, int_sz, "("); append_str(int_out, int_sz, g_num1); append_str(int_out, int_sz, ", inf)");
        if (ineq_out && ineq_sz > 0) { set_str(ineq_out, ineq_sz, "x > "); append_str(ineq_out, ineq_sz, g_num1); }
        break;
    case 3:
        set_str(int_out, int_sz, "(-inf, "); append_str(int_out, int_sz, g_num1); append_str(int_out, int_sz, "]");
        if (ineq_out && ineq_sz > 0) { set_str(ineq_out, ineq_sz, "x <= "); append_str(ineq_out, ineq_sz, g_num1); }
        break;
    case 4:
        set_str(int_out, int_sz, "(-inf, "); append_str(int_out, int_sz, g_num1); append_str(int_out, int_sz, ")");
        if (ineq_out && ineq_sz > 0) { set_str(ineq_out, ineq_sz, "x < "); append_str(ineq_out, ineq_sz, g_num1); }
        break;
    case 5:
        set_str(int_out, int_sz, "["); append_str(int_out, int_sz, g_num1); append_str(int_out, int_sz, ", "); append_str(int_out, int_sz, g_num2); append_str(int_out, int_sz, "]");
        if (ineq_out && ineq_sz > 0) { set_str(ineq_out, ineq_sz, g_num1); append_str(ineq_out, ineq_sz, " <= x <= "); append_str(ineq_out, ineq_sz, g_num2); }
        break;
    case 6:
        set_str(int_out, int_sz, "("); append_str(int_out, int_sz, g_num1); append_str(int_out, int_sz, ", "); append_str(int_out, int_sz, g_num2); append_str(int_out, int_sz, ")");
        if (ineq_out && ineq_sz > 0) { set_str(ineq_out, ineq_sz, g_num1); append_str(ineq_out, ineq_sz, " < x < "); append_str(ineq_out, ineq_sz, g_num2); }
        break;
    case 7:
        set_str(int_out, int_sz, "["); append_str(int_out, int_sz, g_num1); append_str(int_out, int_sz, ", "); append_str(int_out, int_sz, g_num2); append_str(int_out, int_sz, ")");
        if (ineq_out && ineq_sz > 0) { set_str(ineq_out, ineq_sz, g_num1); append_str(ineq_out, ineq_sz, " <= x < "); append_str(ineq_out, ineq_sz, g_num2); }
        break;
    case 8:
        set_str(int_out, int_sz, "("); append_str(int_out, int_sz, g_num1); append_str(int_out, int_sz, ", "); append_str(int_out, int_sz, g_num2); append_str(int_out, int_sz, "]");
        if (ineq_out && ineq_sz > 0) { set_str(ineq_out, ineq_sz, g_num1); append_str(ineq_out, ineq_sz, " < x <= "); append_str(ineq_out, ineq_sz, g_num2); }
        break;
    case 9:
        set_str(int_out, int_sz, "(-inf, ");
        append_str(int_out, int_sz, g_num1);
        append_str(int_out, int_sz, ") U (");
        append_str(int_out, int_sz, g_num2);
        append_str(int_out, int_sz, ", inf)");
        if (ineq_out && ineq_sz > 0) {
            set_str(ineq_out, ineq_sz, "x < ");
            append_str(ineq_out, ineq_sz, g_num1);
            append_str(ineq_out, ineq_sz, " or x > ");
            append_str(ineq_out, ineq_sz, g_num2);
        }
        break;
    default:
        set_err(err_out, err_sz, "خطأ نوع غير صالح");
        return 0;
    }

    if (set_out && set_sz > 0 && ineq_out && ineq_sz > 0) {
        set_str(set_out, set_sz, "{x | ");
        append_str(set_out, set_sz, ineq_out);
        append_str(set_out, set_sz, ", x in R}");
    }
    return 1;
}

int mth_solve_interval(int mode, double a, double b,
                       char *out_str, int out_sz, char *err_out, int err_sz)
{
    return mth_solve_interval_all(mode, a, b, out_str, out_sz,
                                  NULL, 0, NULL, 0, err_out, err_sz);
}

/* 5. Compound interest with auto-percent detection (r > 1.0 -> r / 100.0) */
int mth_solve_compound(double P, double r, double n, double t,
                       double *A_out, double *I_out, char *err_out, int err_sz)
{
    if (P < 0.0 || n <= 0.0) {
        set_err(err_out, err_sz, "خطأ يجب إدخال قيم موجبة صالحة");
        return 0;
    }
    double rate = (r > 1.0) ? (r / 100.0) : r;
    double base = 1.0 + rate / n;
    if (base <= 0.0) {
        set_err(err_out, err_sz, "خطأ رياضي أساس سالب");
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
int mth_solve_exp_gen_ex(double a, double p, double q, double b, double r, double s,
                         double *x_out, int *denom_sign_out,
                         char *err_out, int err_sz)
{
    if (a <= 0.0 || b <= 0.0) {
        set_err(err_out, err_sz, "خطأ يجب أن يكون الأساس موجبا");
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
    if (denom_sign_out) *denom_sign_out = (denom > 0.0) ? 1 : -1;
    return 1;
}

int mth_solve_exp_gen(double a, double p, double q, double b, double r, double s,
                      double *x_out, char *err_out, int err_sz)
{
    return mth_solve_exp_gen_ex(a, p, q, b, r, s, x_out, NULL, err_out, err_sz);
}

/* 8. Logarithmic equation: log_b(a*x + c) = k */
int mth_solve_log_eq(double b, double a, double c, double k,
                     double *x_out, char *err_out, int err_sz)
{
    if (b <= 0.0 || fabs(b - 1.0) < 1e-12) {
        set_err(err_out, err_sz, "خطأ أساس اللوغاريتم غير صالح");
        return 0;
    }
    if (fabs(a) < 1e-12) {
        set_err(err_out, err_sz, "خطأ معامل المجهول لا يساوي صفرا");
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

/* 9. All 6 trig functions + double angle */
int mth_trig6_sign_ok(int func_id, int quad, double val)
{
    if (quad < 1 || quad > 4) return 0;
    double sx = (quad == 1 || quad == 4) ? 1.0 : -1.0;
    double sy = (quad == 1 || quad == 2) ? 1.0 : -1.0;
    double st = sx * sy;
    double req = 0.0;

    if (func_id == TRIG_SIN || func_id == TRIG_CSC)      req = sy;
    else if (func_id == TRIG_COS || func_id == TRIG_SEC) req = sx;
    else if (func_id == TRIG_TAN || func_id == TRIG_COT) req = st;
    else return 0;

    if (req > 0.0 && val < -1e-12) return 0;
    if (req < 0.0 && val >  1e-12) return 0;
    return 1;
}

int mth_solve_trig6(int func_id, int quad, double val,
                    Trig6Res *res, char *err_out, int err_sz)
{
    if (quad < 1 || quad > 4) {
        set_err(err_out, err_sz, "خطأ اختر ربعا صحيحا");
        return 0;
    }
    double sx = (quad == 1 || quad == 4) ? 1.0 : -1.0;
    double sy = (quad == 1 || quad == 2) ? 1.0 : -1.0;
    double s = 0.0, c = 0.0;

    if (func_id == TRIG_SIN) {
        if (fabs(val) > 1.0 + 1e-12) { set_err(err_out, err_sz, "خطأ القيمة خارج مدى الجيب"); return 0; }
        if (!mth_trig6_sign_ok(func_id, quad, val)) {
            set_err(err_out, err_sz, "إشارة القيمة لا تطابق الربع المختار"); return 0;
        }
        s = (val > 1.0) ? 1.0 : ((val < -1.0) ? -1.0 : val);
        double c2 = 1.0 - s * s;
        c = sx * sqrt(c2 > 0.0 ? c2 : 0.0);
    } else if (func_id == TRIG_COS) {
        if (fabs(val) > 1.0 + 1e-12) { set_err(err_out, err_sz, "خطأ القيمة خارج مدى جيب التمام"); return 0; }
        if (!mth_trig6_sign_ok(func_id, quad, val)) {
            set_err(err_out, err_sz, "إشارة القيمة لا تطابق الربع المختار"); return 0;
        }
        c = (val > 1.0) ? 1.0 : ((val < -1.0) ? -1.0 : val);
        double s2 = 1.0 - c * c;
        s = sy * sqrt(s2 > 0.0 ? s2 : 0.0);
    } else if (func_id == TRIG_TAN) {
        if (!mth_trig6_sign_ok(func_id, quad, val)) {
            set_err(err_out, err_sz, "إشارة القيمة لا تطابق الربع المختار"); return 0;
        }
        double den = sqrt(1.0 + val * val);
        c = sx / den;
        s = sy * fabs(val) / den;
    } else if (func_id == TRIG_CSC) {
        if (fabs(val) < 1.0 - 1e-12) { set_err(err_out, err_sz, "خطأ القيمة خارج مدى قاطع التمام"); return 0; }
        if (!mth_trig6_sign_ok(func_id, quad, val)) {
            set_err(err_out, err_sz, "إشارة القيمة لا تطابق الربع المختار"); return 0;
        }
        s = 1.0 / val;
        if (s > 1.0) s = 1.0;
        if (s < -1.0) s = -1.0;
        double c2 = 1.0 - s * s;
        c = sx * sqrt(c2 > 0.0 ? c2 : 0.0);
    } else if (func_id == TRIG_SEC) {
        if (fabs(val) < 1.0 - 1e-12) { set_err(err_out, err_sz, "خطأ القيمة خارج مدى القاطع"); return 0; }
        if (!mth_trig6_sign_ok(func_id, quad, val)) {
            set_err(err_out, err_sz, "إشارة القيمة لا تطابق الربع المختار"); return 0;
        }
        c = 1.0 / val;
        if (c > 1.0) c = 1.0;
        if (c < -1.0) c = -1.0;
        double s2 = 1.0 - c * c;
        s = sy * sqrt(s2 > 0.0 ? s2 : 0.0);
    } else if (func_id == TRIG_COT) {
        if (!mth_trig6_sign_ok(func_id, quad, val)) {
            set_err(err_out, err_sz, "إشارة القيمة لا تطابق الربع المختار"); return 0;
        }
        double den = sqrt(1.0 + val * val);
        s = sy / den;
        c = sx * fabs(val) / den;
    } else {
        set_err(err_out, err_sz, "خطأ دالة غير صالحة");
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
        set_err(err_out, err_sz, "خطأ معامل الدالة لا يساوي صفرا");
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

    set_err(err_out, err_sz, "خطأ دالة غير صالحة");
    return 0;
}

/* 11. Vertical parabola: standard (h, k, 4c) and direct (A, M, B) */
int mth_solve_parabola_std_v(double h, double k, double val_4c,
                             ParabolaRes *res, char *err_out, int err_sz)
{
    if (fabs(val_4c) < 1e-12) {
        set_err(err_out, err_sz, "خطأ طول الوتر لا يساوي صفرا");
        return 0;
    }
    double c = clean_zero(val_4c / 4.0);
    res->h = clean_zero(h);
    res->k = clean_zero(k);
    res->c = c;
    res->latus = clean_zero(fabs(val_4c));
    res->fx = res->h;
    res->fy = clean_zero(res->k + c);
    res->directrix = clean_zero(res->k - c);
    res->axis = res->h;
    res->dir_pos = (c > 0.0) ? 1 : 0;
    res->is_horiz = 0;
    return 1;
}

int mth_solve_parabola_direct_v(double A, double M, double B,
                                ParabolaRes *res, char *err_out, int err_sz)
{
    return mth_solve_parabola_std_v(-A, -B, M, res, err_out, err_sz);
}

/* 12. Horizontal parabola: standard (h, k, 4c) and direct (A, M, B) */
int mth_solve_parabola_std_h(double h, double k, double val_4c,
                             ParabolaRes *res, char *err_out, int err_sz)
{
    if (fabs(val_4c) < 1e-12) {
        set_err(err_out, err_sz, "خطأ طول الوتر لا يساوي صفرا");
        return 0;
    }
    double c = clean_zero(val_4c / 4.0);
    res->h = clean_zero(h);
    res->k = clean_zero(k);
    res->c = c;
    res->latus = clean_zero(fabs(val_4c));
    res->fx = clean_zero(res->h + c);
    res->fy = res->k;
    res->directrix = clean_zero(res->h - c);
    res->axis = res->k;
    res->dir_pos = (c > 0.0) ? 1 : 0;
    res->is_horiz = 1;
    return 1;
}

int mth_solve_parabola_direct_h(double A, double M, double B,
                                ParabolaRes *res, char *err_out, int err_sz)
{
    return mth_solve_parabola_std_h(-B, -A, M, res, err_out, err_sz);
}

/* 13b. Reverse parabola: Vertex (h, k) & Directrix (y = d or x = d) */
int mth_solve_parabola_vdir(double h, double k, double d, int is_horiz,
                            ParabolaRes *res, char *eq_out, int eq_sz,
                            char *err_out, int err_sz)
{
    double c = is_horiz ? (h - d) : (k - d);
    if (fabs(c) < 1e-12) {
        set_err(err_out, err_sz, "خطأ الرأس يقع على الدليل");
        return 0;
    }
    c = clean_zero(c);
    double M = clean_zero(4.0 * c);
    res->h = clean_zero(h);
    res->k = clean_zero(k);
    res->c = c;
    res->latus = clean_zero(fabs(M));
    res->directrix = clean_zero(d);
    res->dir_pos = (c > 0.0) ? 1 : 0;
    res->is_horiz = is_horiz ? 1 : 0;

    if (!is_horiz) {
        res->fx = res->h;
        res->fy = clean_zero(res->k + c);
        res->axis = res->h;
        if (eq_out && eq_sz > 0) {
            eq_out[0] = '\0';
            append_shifted(eq_out, eq_sz, "x", res->h, 1);
            append_str(eq_out, eq_sz, " = ");
            format_double(M, g_num2, sizeof(g_num2));
            append_str(eq_out, eq_sz, g_num2);
            append_shifted(eq_out, eq_sz, "y", res->k, 0);
        }
    } else {
        res->fx = clean_zero(res->h + c);
        res->fy = res->k;
        res->axis = res->k;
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

/* 13. Reverse parabola: Vertex (h, k) & Focus (fx, fy) */
int mth_solve_parabola_rev(double h, double k, double fx, double fy,
                           ParabolaRes *res, char *eq_out, int eq_sz,
                           char *err_out, int err_sz)
{
    int same_x = (fabs(fx - h) < 1e-12);
    int same_y = (fabs(fy - k) < 1e-12);

    if (same_x && same_y) {
        set_err(err_out, err_sz, "خطأ الرأس والبؤرة متطابقان");
        return 0;
    }
    if (!same_x && !same_y) {
        set_err(err_out, err_sz, "خطأ يجب أن يقع الرأس والبؤرة على خط واحد");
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

/* 14a. Piecewise linear discontinuity check at x0 */
int mth_solve_disc(double x0, double a1, double b1, double a2, double b2,
                   DiscRes *res, char *err_out, int err_sz)
{
    double L1 = a1 * x0 + b1;
    double L2 = a2 * x0 + b2;
    if (!isfinite(L1) || !isfinite(L2)) {
        set_err(err_out, err_sz, "خطأ رياضي");
        return 0;
    }
    res->L1 = clean_zero(L1);
    res->L2 = clean_zero(L2);
    res->is_cont = (fabs(L1 - L2) < 1e-9) ? 1 : 0;
    return 1;
}

/* 14b. Rational discontinuity check: (p*x^2 + q*x + r) / (a*x + b) at x0 */
int mth_solve_disc_rat(double x0, double p, double q, double r, double a, double b,
                       DiscRatRes *res, char *err_out, int err_sz)
{
    double num = (p * x0 + q) * x0 + r;
    double den = a * x0 + b;
    if (!isfinite(num) || !isfinite(den)) {
        set_err(err_out, err_sz, "خطأ رياضي");
        return 0;
    }
    res->num = clean_zero(num);
    res->den = clean_zero(den);
    res->has_limit = 0;
    res->limit_val = 0.0;

    if (fabs(den) >= 1e-9) {
        res->type = 0; /* Continuous */
        res->has_limit = 1;
        res->limit_val = clean_zero(num / den);
    } else if (fabs(num) < 1e-9) {
        res->type = 1; /* Removable 0/0 */
        if (fabs(a) >= 1e-9) {
            res->has_limit = 1;
            res->limit_val = clean_zero((2.0 * p * x0 + q) / a);
        }
    } else {
        res->type = 2; /* Infinite c/0 */
    }
    return 1;
}

/* 15. Even/Odd polynomial symmetry + y-intercept */
int mth_solve_evenodd(double a5, double a4, double a3, double a2, double a1, double a0,
                      EvenOddRes *res, char *err_out, int err_sz)
{
    (void)err_out; (void)err_sz;
    int has_odd  = (fabs(a5) >= 1e-12 || fabs(a3) >= 1e-12 || fabs(a1) >= 1e-12);
    int has_even = (fabs(a4) >= 1e-12 || fabs(a2) >= 1e-12 || fabs(a0) >= 1e-12);

    if (has_even && !has_odd)       res->sym_type = 1;
    else if (has_odd && !has_even)  res->sym_type = 2;
    else if (!has_odd && !has_even) res->sym_type = 3;
    else                            res->sym_type = 0;

    res->y_int = clean_zero(a0);
    return 1;
}

/* 16a. Linear inverse, zero (exact fraction + decimal), rational & root domains */
int mth_solve_inv_zero(double a, double b,
                       InvZeroRes *res, char *err_out, int err_sz)
{
    if (fabs(a) < 1e-12) {
        set_err(err_out, err_sz, "خطأ معامل المتغير لا يساوي صفرا");
        return 0;
    }
    double z = clean_zero(-b / a);
    if (!isfinite(z)) {
        set_err(err_out, err_sz, "خطأ رياضي");
        return 0;
    }
    res->zero = z;

    double bc = clean_zero(b);
    double ac = clean_zero(a);
    int a_is_1 = (fabs(ac - 1.0) < 1e-12);
    set_str(res->inv_eq, sizeof(res->inv_eq), "f^-1(x) = ");
    if (bc == 0.0) {
        append_str(res->inv_eq, sizeof(res->inv_eq), "x");
    } else if (a_is_1) {
        append_str(res->inv_eq, sizeof(res->inv_eq), "x");
        if (bc > 0.0) {
            append_str(res->inv_eq, sizeof(res->inv_eq), " - ");
            format_double(bc, g_num1, sizeof(g_num1));
        } else {
            append_str(res->inv_eq, sizeof(res->inv_eq), " + ");
            format_double(-bc, g_num1, sizeof(g_num1));
        }
        append_str(res->inv_eq, sizeof(res->inv_eq), g_num1);
    } else {
        append_str(res->inv_eq, sizeof(res->inv_eq), "(x");
        if (bc > 0.0) {
            append_str(res->inv_eq, sizeof(res->inv_eq), " - ");
            format_double(bc, g_num1, sizeof(g_num1));
        } else {
            append_str(res->inv_eq, sizeof(res->inv_eq), " + ");
            format_double(-bc, g_num1, sizeof(g_num1));
        }
        append_str(res->inv_eq, sizeof(res->inv_eq), g_num1);
        append_str(res->inv_eq, sizeof(res->inv_eq), ")");
    }
    if (!a_is_1) {
        append_str(res->inv_eq, sizeof(res->inv_eq), " / ");
        if (ac < 0.0) {
            append_str(res->inv_eq, sizeof(res->inv_eq), "(");
            format_double(ac, g_num1, sizeof(g_num1));
            append_str(res->inv_eq, sizeof(res->inv_eq), g_num1);
            append_str(res->inv_eq, sizeof(res->inv_eq), ")");
        } else {
            format_double(ac, g_num1, sizeof(g_num1));
            append_str(res->inv_eq, sizeof(res->inv_eq), g_num1);
        }
    }

    if (!try_exact_rational(z, 100, g_exact_buf, sizeof(g_exact_buf))) {
        format_double(z, g_exact_buf, sizeof(g_exact_buf));
    }
    set_str(res->zero_str, sizeof(res->zero_str), "x = ");
    append_str(res->zero_str, sizeof(res->zero_str), g_exact_buf);
    if (strchr(g_exact_buf, '/') != NULL) {
        format_double(z, g_num2, sizeof(g_num2));
        append_str(res->zero_str, sizeof(res->zero_str), " (");
        append_str(res->zero_str, sizeof(res->zero_str), g_num2);
        append_str(res->zero_str, sizeof(res->zero_str), ")");
    }

    set_str(res->rat_dom, sizeof(res->rat_dom), "R - {");
    append_str(res->rat_dom, sizeof(res->rat_dom), g_exact_buf);
    append_str(res->rat_dom, sizeof(res->rat_dom), "}");

    if (a > 0.0) {
        set_str(res->root_dom, sizeof(res->root_dom), "[");
        append_str(res->root_dom, sizeof(res->root_dom), g_exact_buf);
        append_str(res->root_dom, sizeof(res->root_dom), ", inf)");

        set_str(res->den_root_dom, sizeof(res->den_root_dom), "(");
        append_str(res->den_root_dom, sizeof(res->den_root_dom), g_exact_buf);
        append_str(res->den_root_dom, sizeof(res->den_root_dom), ", inf)");
    } else {
        set_str(res->root_dom, sizeof(res->root_dom), "(-inf, ");
        append_str(res->root_dom, sizeof(res->root_dom), g_exact_buf);
        append_str(res->root_dom, sizeof(res->root_dom), "]");

        set_str(res->den_root_dom, sizeof(res->den_root_dom), "(-inf, ");
        append_str(res->den_root_dom, sizeof(res->den_root_dom), g_exact_buf);
        append_str(res->den_root_dom, sizeof(res->den_root_dom), ")");
    }
    return 1;
}

/* 16b. Rational inverse: f(x) = (a*x + b) / (c*x + d) */
int mth_solve_inv_rat(double a, double b, double c, double d,
                      InvRatRes *res, char *err_out, int err_sz)
{
    double det = a * d - b * c;
    if (fabs(det) < 1e-12) {
        set_err(err_out, err_sz, "خطأ الدالة ثابتة لا تقبل العكس");
        return 0;
    }
    double nc[2] = { clean_zero(b), clean_zero(-d) };
    double dc[2] = { clean_zero(-a), clean_zero(c) };
    set_str(res->inv_eq, sizeof(res->inv_eq), "(");
    fmt_poly_str(nc, 1, g_eq_buf, sizeof(g_eq_buf));
    append_str(res->inv_eq, sizeof(res->inv_eq), g_eq_buf);
    append_str(res->inv_eq, sizeof(res->inv_eq), ")/(");
    fmt_poly_str(dc, 1, g_eq_buf, sizeof(g_eq_buf));
    append_str(res->inv_eq, sizeof(res->inv_eq), g_eq_buf);
    append_str(res->inv_eq, sizeof(res->inv_eq), ")");

    if (fabs(a) >= 1e-12) {
        double z = clean_zero(-b / a);
        if (!try_exact_rational(z, 100, g_exact_buf, sizeof(g_exact_buf))) {
            format_double(z, g_exact_buf, sizeof(g_exact_buf));
        }
        set_str(res->zero_str, sizeof(res->zero_str), "x = ");
        append_str(res->zero_str, sizeof(res->zero_str), g_exact_buf);
    } else {
        set_str(res->zero_str, sizeof(res->zero_str), "None");
    }

    if (fabs(c) >= 1e-12) {
        double ex = clean_zero(-d / c);
        if (!try_exact_rational(ex, 100, g_exact_buf, sizeof(g_exact_buf))) {
            format_double(ex, g_exact_buf, sizeof(g_exact_buf));
        }
        set_str(res->dom_str, sizeof(res->dom_str), "R - {");
        append_str(res->dom_str, sizeof(res->dom_str), g_exact_buf);
        append_str(res->dom_str, sizeof(res->dom_str), "}");

        double rg = clean_zero(a / c);
        if (!try_exact_rational(rg, 100, g_exact_buf, sizeof(g_exact_buf))) {
            format_double(rg, g_exact_buf, sizeof(g_exact_buf));
        }
        set_str(res->rng_str, sizeof(res->rng_str), "R - {");
        append_str(res->rng_str, sizeof(res->rng_str), g_exact_buf);
        append_str(res->rng_str, sizeof(res->rng_str), "}");
    } else {
        set_str(res->dom_str, sizeof(res->dom_str), "(-inf, inf)");
        set_str(res->rng_str, sizeof(res->rng_str), "(-inf, inf)");
    }
    return 1;
}

/* 16c. Root inverse: f(x) = sqrt(a*x + b) + c */
int mth_solve_inv_root(double a, double b, double c,
                       InvRootRes *res, char *err_out, int err_sz)
{
    if (fabs(a) < 1e-12) {
        set_err(err_out, err_sz, "خطأ معامل المتغير لا يساوي صفرا");
        return 0;
    }
    double cc = clean_zero(c);
    double bc = clean_zero(b);
    double ac = clean_zero(a);

    set_str(res->inv_eq, sizeof(res->inv_eq), "");
    append_shifted(res->inv_eq, sizeof(res->inv_eq), "x", cc, 1);
    if (bc > 0.0) {
        append_str(res->inv_eq, sizeof(res->inv_eq), " - ");
        format_double(bc, g_num1, sizeof(g_num1));
        append_str(res->inv_eq, sizeof(res->inv_eq), g_num1);
    } else if (bc < 0.0) {
        append_str(res->inv_eq, sizeof(res->inv_eq), " + ");
        format_double(-bc, g_num1, sizeof(g_num1));
        append_str(res->inv_eq, sizeof(res->inv_eq), g_num1);
    }
    if (fabs(ac - 1.0) >= 1e-12) {
        set_str(g_eq_buf, sizeof(g_eq_buf), "(");
        append_str(g_eq_buf, sizeof(g_eq_buf), res->inv_eq);
        append_str(g_eq_buf, sizeof(g_eq_buf), ")/");
        format_double(ac, g_num1, sizeof(g_num1));
        append_str(g_eq_buf, sizeof(g_eq_buf), g_num1);
        set_str(res->inv_eq, sizeof(res->inv_eq), g_eq_buf);
    }

    format_double(cc, g_num1, sizeof(g_num1));
    set_str(res->cond_str, sizeof(res->cond_str), "x >= ");
    append_str(res->cond_str, sizeof(res->cond_str), g_num1);

    double r = clean_zero(-bc / ac);
    if (!try_exact_rational(r, 100, g_exact_buf, sizeof(g_exact_buf))) {
        format_double(r, g_exact_buf, sizeof(g_exact_buf));
    }
    if (ac > 0.0) {
        set_str(res->dom_str, sizeof(res->dom_str), "[");
        append_str(res->dom_str, sizeof(res->dom_str), g_exact_buf);
        append_str(res->dom_str, sizeof(res->dom_str), ", inf)");
    } else {
        set_str(res->dom_str, sizeof(res->dom_str), "(-inf, ");
        append_str(res->dom_str, sizeof(res->dom_str), g_exact_buf);
        append_str(res->dom_str, sizeof(res->dom_str), "]");
    }

    if (cc > 1e-12) {
        set_str(res->zero_str, sizeof(res->zero_str), "None");
    } else {
        double z = clean_zero((cc * cc - bc) / ac);
        if (!try_exact_rational(z, 100, g_exact_buf, sizeof(g_exact_buf))) {
            format_double(z, g_exact_buf, sizeof(g_exact_buf));
        }
        set_str(res->zero_str, sizeof(res->zero_str), "x = ");
        append_str(res->zero_str, sizeof(res->zero_str), g_exact_buf);
    }
    return 1;
}

/* 16d. Power inverse: f(x) = a*x^n + c */
int mth_solve_inv_pow(double a, double n, double c,
                      InvPowRes *res, char *err_out, int err_sz)
{
    if (fabs(a) < 1e-12) {
        set_err(err_out, err_sz, "خطأ معامل المتغير لا يساوي صفرا");
        return 0;
    }
    if (fabs(n) < 1e-12) {
        set_err(err_out, err_sz, "خطأ الأس لا يساوي صفرا");
        return 0;
    }

    double ac = clean_zero(a);
    double nc = clean_zero(n);
    double cc = clean_zero(c);

    double rn = floor(nc + 0.5);
    int is_int = (fabs(nc - rn) < 1e-9 && fabs(rn) <= 1000.0);
    int in_val = is_int ? (int)rn : 0;
    int is_even = (is_int && ((in_val & 1) == 0));
    int is_odd  = (is_int && ((in_val & 1) != 0));
    res->is_even_pow = is_even;

    /* Build inner u = (x - c) / a */
    g_eq_buf[0] = '\0';
    if (fabs(cc) < 1e-12) {
        append_str(g_eq_buf, sizeof(g_eq_buf), "x");
    } else {
        append_str(g_eq_buf, sizeof(g_eq_buf), "x");
        if (cc > 0.0) {
            append_str(g_eq_buf, sizeof(g_eq_buf), " - ");
            format_double(cc, g_num1, sizeof(g_num1));
        } else {
            append_str(g_eq_buf, sizeof(g_eq_buf), " + ");
            format_double(-cc, g_num1, sizeof(g_num1));
        }
        append_str(g_eq_buf, sizeof(g_eq_buf), g_num1);
    }
    if (fabs(ac - 1.0) >= 1e-12) {
        if (fabs(cc) >= 1e-12) {
            set_str(g_ineq_buf, sizeof(g_ineq_buf), "(");
            append_str(g_ineq_buf, sizeof(g_ineq_buf), g_eq_buf);
            append_str(g_ineq_buf, sizeof(g_ineq_buf), ")/");
        } else {
            set_str(g_ineq_buf, sizeof(g_ineq_buf), g_eq_buf);
            append_str(g_ineq_buf, sizeof(g_ineq_buf), "/");
        }
        if (ac < 0.0) {
            append_str(g_ineq_buf, sizeof(g_ineq_buf), "(");
            format_double(ac, g_num1, sizeof(g_num1));
            append_str(g_ineq_buf, sizeof(g_ineq_buf), g_num1);
            append_str(g_ineq_buf, sizeof(g_ineq_buf), ")");
        } else {
            format_double(ac, g_num1, sizeof(g_num1));
            append_str(g_ineq_buf, sizeof(g_ineq_buf), g_num1);
        }
        set_str(g_eq_buf, sizeof(g_eq_buf), g_ineq_buf);
    }

    set_str(res->inv_eq, sizeof(res->inv_eq), "f^-1(x) = ");
    if (is_int && in_val == 1) {
        append_str(res->inv_eq, sizeof(res->inv_eq), g_eq_buf);
    } else if (is_int && in_val == 2) {
        append_str(res->inv_eq, sizeof(res->inv_eq), "sqrt(");
        append_str(res->inv_eq, sizeof(res->inv_eq), g_eq_buf);
        append_str(res->inv_eq, sizeof(res->inv_eq), ")");
    } else if (is_int && in_val == 3) {
        append_str(res->inv_eq, sizeof(res->inv_eq), "cbrt(");
        append_str(res->inv_eq, sizeof(res->inv_eq), g_eq_buf);
        append_str(res->inv_eq, sizeof(res->inv_eq), ")");
    } else {
        append_str(res->inv_eq, sizeof(res->inv_eq), "(");
        append_str(res->inv_eq, sizeof(res->inv_eq), g_eq_buf);
        append_str(res->inv_eq, sizeof(res->inv_eq), ")^(1/");
        format_double(nc, g_num1, sizeof(g_num1));
        append_str(res->inv_eq, sizeof(res->inv_eq), g_num1);
        append_str(res->inv_eq, sizeof(res->inv_eq), ")");
    }

    /* Real zeros: a*x^n + c = 0 => x^n = -c/a */
    double rhs = clean_zero(-cc / ac);
    if (fabs(rhs) < 1e-12) {
        if (nc > 0.0) set_str(res->zero_str, sizeof(res->zero_str), "x = 0");
        else          set_str(res->zero_str, sizeof(res->zero_str), "None");
    } else if (rhs > 0.0) {
        double z = pow(rhs, 1.0 / nc);
        if (!isfinite(z)) {
            set_str(res->zero_str, sizeof(res->zero_str), "ERR");
        } else {
            z = clean_zero(z);
            if (!try_exact_rational(z, 100, g_exact_buf, sizeof(g_exact_buf))) {
                format_double(z, g_exact_buf, sizeof(g_exact_buf));
            }
            set_str(res->zero_str, sizeof(res->zero_str), is_even ? "x = +/- " : "x = ");
            append_str(res->zero_str, sizeof(res->zero_str), g_exact_buf);
        }
    } else {
        if (is_odd) {
            double z = -pow(-rhs, 1.0 / nc);
            if (!isfinite(z)) {
                set_str(res->zero_str, sizeof(res->zero_str), "ERR");
            } else {
                z = clean_zero(z);
                if (!try_exact_rational(z, 100, g_exact_buf, sizeof(g_exact_buf))) {
                    format_double(z, g_exact_buf, sizeof(g_exact_buf));
                }
                set_str(res->zero_str, sizeof(res->zero_str), "x = ");
                append_str(res->zero_str, sizeof(res->zero_str), g_exact_buf);
            }
        } else {
            set_str(res->zero_str, sizeof(res->zero_str), "None");
        }
    }

    if (is_even && nc > 0.0) {
        set_str(res->dom_str, sizeof(res->dom_str), "(-inf, inf)");
        set_str(res->cond_str, sizeof(res->cond_str), "Restrict x >= 0");
    } else if (is_odd && nc > 0.0) {
        set_str(res->dom_str, sizeof(res->dom_str), "(-inf, inf)");
        set_str(res->cond_str, sizeof(res->cond_str), "One-to-one");
    } else if (nc < 0.0) {
        set_str(res->dom_str, sizeof(res->dom_str), is_int ? "R - {0}" : "(0, inf)");
        set_str(res->cond_str, sizeof(res->cond_str), is_even ? "Restrict x > 0" : "x != 0");
    } else {
        set_str(res->dom_str, sizeof(res->dom_str), "[0, inf)");
        set_str(res->cond_str, sizeof(res->cond_str), "x >= 0");
    }
    return 1;
}

/* 17. Function evaluation, product (f*g)(x)/(f*g)(c), and compositions */
int mth_solve_comp(double a, double b, double c, double m, double n, double x0,
                   CompRes *res, char *err_out, int err_sz)
{
    double fx0 = (a * x0 + b) * x0 + c;
    double gx0 = m * x0 + n;
    double fgx0 = (a * gx0 + b) * gx0 + c;
    double gfx0 = m * fx0 + n;
    double prod_x0 = fx0 * gx0;
    if (!isfinite(fx0) || !isfinite(gx0) || !isfinite(fgx0) || !isfinite(gfx0) || !isfinite(prod_x0)) {
        set_err(err_out, err_sz, "خطأ رياضي تجاوز القيمة");
        return 0;
    }

    res->fx0 = clean_zero(fx0);
    res->gx0 = clean_zero(gx0);
    res->fgx0 = clean_zero(fgx0);
    res->gfx0 = clean_zero(gfx0);
    res->prod_x0 = clean_zero(prod_x0);

    res->fg_coef[3] = clean_zero(a * m);
    res->fg_coef[2] = clean_zero(a * n + b * m);
    res->fg_coef[1] = clean_zero(b * n + c * m);
    res->fg_coef[0] = clean_zero(c * n);
    fmt_poly_str(res->fg_coef, 3, res->fg_str, sizeof(res->fg_str));

    res->gf_coef[2] = clean_zero(m * a);
    res->gf_coef[1] = clean_zero(m * b);
    res->gf_coef[0] = clean_zero(m * c + n);
    fmt_poly_str(res->gf_coef, 2, res->gf_str, sizeof(res->gf_str));
    return 1;
}

/* 17b. Mode 2 (f: Lin = mx+n, g: Quad = ax^2+bx+c) */
int mth_solve_comp_lq(double m, double n, double a, double b, double c, double x0,
                      CompRes *res, char *err_out, int err_sz)
{
    double fx0 = m * x0 + n;
    double gx0 = (a * x0 + b) * x0 + c;
    double fgx0 = m * gx0 + n;
    double gfx0 = (a * fx0 + b) * fx0 + c;
    double prod_x0 = fx0 * gx0;
    if (!isfinite(fx0) || !isfinite(gx0) || !isfinite(fgx0) || !isfinite(gfx0) || !isfinite(prod_x0)) {
        set_err(err_out, err_sz, "خطأ رياضي تجاوز القيمة");
        return 0;
    }

    res->fx0 = clean_zero(fx0);
    res->gx0 = clean_zero(gx0);
    res->fgx0 = clean_zero(fgx0);
    res->gfx0 = clean_zero(gfx0);
    res->prod_x0 = clean_zero(prod_x0);

    res->fg_coef[3] = clean_zero(a * m);
    res->fg_coef[2] = clean_zero(a * n + b * m);
    res->fg_coef[1] = clean_zero(b * n + c * m);
    res->fg_coef[0] = clean_zero(c * n);
    fmt_poly_str(res->fg_coef, 3, res->fg_str, sizeof(res->fg_str));

    res->gf_coef[2] = clean_zero(m * a);
    res->gf_coef[1] = clean_zero(m * b);
    res->gf_coef[0] = clean_zero(m * c + n);
    fmt_poly_str(res->gf_coef, 2, res->gf_str, sizeof(res->gf_str));
    return 1;
}

/* 17c. Mode 3 (f: Pow = a*x^p + c, g: Lin = mx+n) */
int mth_solve_comp_pl(double a, double p, double c, double m, double n, double x0,
                      CompRes *res, char *err_out, int err_sz)
{
    double t1 = 0.0, t2 = 0.0;
    if (fabs(a) >= 1e-12 && !safe_pow(x0, p, &t1)) {
        set_err(err_out, err_sz, "خطأ القيمة غير معرفة عند هذه النقطة");
        return 0;
    }
    double fx0 = a * t1 + c;
    double gx0 = m * x0 + n;
    if (fabs(a) >= 1e-12 && !safe_pow(gx0, p, &t2)) {
        set_err(err_out, err_sz, "خطأ القيمة غير معرفة عند تركيب الدالة");
        return 0;
    }
    double fgx0 = a * t2 + c;
    double gfx0 = m * fx0 + n;
    double prod_x0 = fx0 * gx0;
    if (!isfinite(fx0) || !isfinite(gx0) || !isfinite(fgx0) || !isfinite(gfx0) || !isfinite(prod_x0)) {
        set_err(err_out, err_sz, "خطأ رياضي تجاوز القيمة");
        return 0;
    }

    res->fx0 = clean_zero(fx0);
    res->gx0 = clean_zero(gx0);
    res->fgx0 = clean_zero(fgx0);
    res->gfx0 = clean_zero(gfx0);
    res->prod_x0 = clean_zero(prod_x0);
    res->fg_str[0] = '\0';
    res->gf_str[0] = '\0';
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

static void fmt_trig_cell_mode(char *dst, int dst_sz, const char *name,
                               double v, int def, int exact_mode)
{
    if (!def) {
        set_str(dst, dst_sz, name);
        append_str(dst, dst_sz, "=UNDEF");
        return;
    }
    if (exact_mode) mth_format_exact_trig(v, g_num1, sizeof(g_num1));
    else            format_double(v, g_num1, sizeof(g_num1));
    set_str(dst, dst_sz, name);
    append_str(dst, dst_sz, "=");
    append_str(dst, dst_sz, g_num1);
}

void mth_trig6_format_out(const Trig6Res *tr, int exact_mode, MathSolveOut *out)
{
    out->ok = 1;
    out->two_col = 1;
    out->line_count = 5;
    fmt_trig_cell_mode(out->lines_left[0],  56, "sin",   tr->vals[0], tr->defined[0], exact_mode);
    fmt_trig_cell_mode(out->lines_right[0], 56, "csc",   tr->vals[3], tr->defined[3], exact_mode);
    fmt_trig_cell_mode(out->lines_left[1],  56, "cos",   tr->vals[1], tr->defined[1], exact_mode);
    fmt_trig_cell_mode(out->lines_right[1], 56, "sec",   tr->vals[4], tr->defined[4], exact_mode);
    fmt_trig_cell_mode(out->lines_left[2],  56, "tan",   tr->vals[2], tr->defined[2], exact_mode);
    fmt_trig_cell_mode(out->lines_right[2], 56, "cot",   tr->vals[5], tr->defined[5], exact_mode);
    fmt_trig_cell_mode(out->lines_left[3],  56, "sin2t", tr->sin_2t,  1,              exact_mode);
    fmt_trig_cell_mode(out->lines_right[3], 56, "cos2t", tr->cos_2t,  1,              exact_mode);
    fmt_trig_cell_mode(out->lines_left[4],  56, "tan2t", tr->tan_2t,  tr->tan2t_defined, exact_mode);
    set_str(out->lines_right[4], 56, exact_mode ? "S<->D: Exact" : "S<->D: Dec");
}

static void fill_parabola_out(const ParabolaRes *p, int is_ar, MathSolveOut *out)
{
    out->ok = 1;
    out->two_col = 2;
    out->line_count = 5;

    if (!p->is_horiz) {
        set_str(out->lines_left[0], 56, p->dir_pos ? "Opens UP" : "Opens DOWN");
        set_str(out->lines_right[0], 56,
                is_ar ? (p->dir_pos ? "مفتوح للأعلى" : "مفتوح للأسفل") : "Direction");

        fmt_pair_line(out->lines_left[1], 56, "V=", p->h, p->k);
        set_str(out->lines_right[1], 56, is_ar ? "الرأس" : "Vertex");

        fmt_pair_line(out->lines_left[2], 56, "F=", p->fx, p->fy);
        set_str(out->lines_right[2], 56, is_ar ? "البؤرة" : "Focus");

        fmt_kv(out->lines_left[3], 56, "y=", p->directrix, "  |  x=");
        format_double(p->axis, g_num1, sizeof(g_num1));
        append_str(out->lines_left[3], 56, g_num1);
        set_str(out->lines_right[3], 56, is_ar ? "الدليل والمحور" : "Dir & Axis");
    } else {
        set_str(out->lines_left[0], 56, p->dir_pos ? "Opens RIGHT" : "Opens LEFT");
        set_str(out->lines_right[0], 56,
                is_ar ? (p->dir_pos ? "مفتوح لليمين" : "مفتوح لليسار") : "Direction");

        fmt_pair_line(out->lines_left[1], 56, "V=", p->h, p->k);
        set_str(out->lines_right[1], 56, is_ar ? "الرأس" : "Vertex");

        fmt_pair_line(out->lines_left[2], 56, "F=", p->fx, p->fy);
        set_str(out->lines_right[2], 56, is_ar ? "البؤرة" : "Focus");

        fmt_kv(out->lines_left[3], 56, "x=", p->directrix, "  |  y=");
        format_double(p->axis, g_num1, sizeof(g_num1));
        append_str(out->lines_left[3], 56, g_num1);
        set_str(out->lines_right[3], 56, is_ar ? "الدليل والمحور" : "Dir & Axis");
    }

    fmt_kv(out->lines_left[4], 56, "c=", p->c, "  |  |4c|=");
    format_double(p->latus, g_num1, sizeof(g_num1));
    append_str(out->lines_left[4], 56, g_num1);
    set_str(out->lines_right[4], 56, is_ar ? "الوتر البؤري" : "Latus");
}

static void fill_secant_3rows(double fx1, double fx2, double m, int is_ar, MathSolveOut *out)
{
    out->ok = 1;
    out->two_col = 2;
    out->line_count = 3;
    fmt_kv(out->lines_left[0], 56, "f(x1) = ", fx1, "");
    set_str(out->lines_right[0], 56, is_ar ? "القيمة الأولى" : "f(x1)");
    fmt_kv(out->lines_left[1], 56, "f(x2) = ", fx2, "");
    set_str(out->lines_right[1], 56, is_ar ? "القيمة الثانية" : "f(x2)");
    fmt_kv(out->lines_left[2], 56, "m = ", m, "");
    set_str(out->lines_right[2], 56, is_ar ? "متوسط معدل التغير" : "Avg Rate");
}

static void solve_ui_secant(const char inputs[MTH_MAX_VARS][18],
                            int mode_sel, int is_ar, MathSolveOut *out)
{
    double fx1 = 0.0, fx2 = 0.0, m = 0.0;
    if (mode_sel == 1) {
        for (int i = 0; i < 4; i++) {
            if (!parse_opt(inputs[i], 0.0, &g_vals_buf[i])) {
                set_str(out->err_ar, sizeof(out->err_ar), "صيغة رقم غير صالحة");
                return;
            }
        }
        if (!parse_req(inputs[4], &g_vals_buf[4]) ||
            !parse_req(inputs[5], &g_vals_buf[5])) {
            set_str(out->err_ar, sizeof(out->err_ar), "أدخل بداية ونهاية الفترة");
            return;
        }
        if (!mth_solve_poly(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2], g_vals_buf[3],
                            g_vals_buf[4], 1, g_vals_buf[5],
                            &g_poly_res, out->err_ar, sizeof(out->err_ar))) return;
        if (!g_poly_res.has_msec) {
            set_str(out->err_ar, sizeof(out->err_ar), "خطأ رياضي المقام يساوي صفرا");
            return;
        }
        fill_secant_3rows(g_poly_res.fx1, g_poly_res.fx2, g_poly_res.m_sec, is_ar, out);
        return;
    }
    if (mode_sel == 2) {
        if (!parse_opt(inputs[0], 0.0, &g_vals_buf[0]) ||
            !parse_opt(inputs[1], 4.0, &g_vals_buf[1]) ||
            !parse_opt(inputs[2], 0.0, &g_vals_buf[2]) ||
            !parse_opt(inputs[3], 2.0, &g_vals_buf[3]) ||
            !parse_opt(inputs[4], 0.0, &g_vals_buf[4])) {
            set_str(out->err_ar, sizeof(out->err_ar), "صيغة رقم غير صالحة");
            return;
        }
        if (!parse_req(inputs[5], &g_vals_buf[5]) ||
            !parse_req(inputs[6], &g_vals_buf[6])) {
            set_str(out->err_ar, sizeof(out->err_ar), "أدخل بداية ونهاية الفترة");
            return;
        }
        if (!mth_solve_secant_pow(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2],
                                  g_vals_buf[3], g_vals_buf[4], g_vals_buf[5], g_vals_buf[6],
                                  &fx1, &fx2, &m, out->err_ar, sizeof(out->err_ar))) return;
        fill_secant_3rows(fx1, fx2, m, is_ar, out);
        return;
    }
    if (mode_sel == 3) {
        if (!parse_opt(inputs[0], 1.0, &g_vals_buf[0]) ||
            !parse_opt(inputs[1], 1.0, &g_vals_buf[1]) ||
            !parse_opt(inputs[2], 0.0, &g_vals_buf[2]) ||
            !parse_opt(inputs[3], 0.0, &g_vals_buf[3])) {
            set_str(out->err_ar, sizeof(out->err_ar), "صيغة رقم غير صالحة");
            return;
        }
        if (!parse_req(inputs[4], &g_vals_buf[4]) ||
            !parse_req(inputs[5], &g_vals_buf[5])) {
            set_str(out->err_ar, sizeof(out->err_ar), "أدخل بداية ونهاية الفترة");
            return;
        }
        if (!mth_solve_secant_root(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2], g_vals_buf[3],
                                   g_vals_buf[4], g_vals_buf[5],
                                   &fx1, &fx2, &m, out->err_ar, sizeof(out->err_ar))) return;
        fill_secant_3rows(fx1, fx2, m, is_ar, out);
        return;
    }
    if (mode_sel == 4) {
        if (!parse_opt(inputs[0], 1.0, &g_vals_buf[0]) ||
            !parse_opt(inputs[1], 1.0, &g_vals_buf[1]) ||
            !parse_opt(inputs[2], 0.0, &g_vals_buf[2])) {
            set_str(out->err_ar, sizeof(out->err_ar), "صيغة رقم غير صالحة");
            return;
        }
        if (!parse_req(inputs[3], &g_vals_buf[3]) ||
            !parse_req(inputs[4], &g_vals_buf[4])) {
            set_str(out->err_ar, sizeof(out->err_ar), "أدخل بداية ونهاية الفترة");
            return;
        }
        if (!mth_solve_secant_frac(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2],
                                   g_vals_buf[3], g_vals_buf[4],
                                   &fx1, &fx2, &m, out->err_ar, sizeof(out->err_ar))) return;
        fill_secant_3rows(fx1, fx2, m, is_ar, out);
        return;
    }
    for (int i = 0; i < 4; i++) {
        if (!parse_req(inputs[i], &g_vals_buf[i])) {
            set_str(out->err_ar, sizeof(out->err_ar), "أدخل إحداثيات النقطتين كاملة");
            return;
        }
    }
    if (!mth_solve_secant(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2], g_vals_buf[3],
                          &m, out->err_ar, sizeof(out->err_ar))) return;
    out->ok = 1;
    out->two_col = 2;
    out->line_count = 1;
    fmt_kv(out->lines_left[0], 56, "m = ", m, "");
    set_str(out->lines_right[0], 56, is_ar ? "متوسط معدل التغير" : "Avg Rate");
}

static void solve_ui_poly(const char inputs[MTH_MAX_VARS][18],
                          int mode_sel, int is_ar, MathSolveOut *out)
{
    g_yint_def = 1;
    if (mode_sel == 1) {
        if (!parse_opt(inputs[0], 0.0, &g_vals_buf[0]) ||
            !parse_opt(inputs[1], 4.0, &g_vals_buf[1]) ||
            !parse_opt(inputs[2], 0.0, &g_vals_buf[2]) ||
            !parse_opt(inputs[3], 2.0, &g_vals_buf[3]) ||
            !parse_opt(inputs[4], 0.0, &g_vals_buf[4]) ||
            !parse_opt(inputs[5], 1.0, &g_vals_buf[5]) ||
            !parse_opt(inputs[6], 0.0, &g_vals_buf[6])) {
            set_str(out->err_ar, sizeof(out->err_ar), "صيغة رقم غير صالحة");
            return;
        }
        if (!parse_req(inputs[7], &g_vals_buf[7])) {
            set_str(out->err_ar, sizeof(out->err_ar), "أدخل القيمة الأولى على الأقل");
            return;
        }
        int has_x2 = (inputs[8][0] != '\0');
        g_vals_buf[8] = 0.0;
        if (has_x2 && !parse_double(inputs[8], &g_vals_buf[8])) {
            set_str(out->err_ar, sizeof(out->err_ar), "القيمة الثانية غير صالحة");
            return;
        }
        if (!mth_solve_pow_poly(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2], g_vals_buf[3],
                                g_vals_buf[4], g_vals_buf[5], g_vals_buf[6],
                                1, g_vals_buf[7], has_x2, g_vals_buf[8],
                                &g_poly_res, &g_yint_def, out->err_ar, sizeof(out->err_ar))) return;
    } else {
        for (int i = 0; i < 4; i++) {
            if (!parse_opt(inputs[i], 0.0, &g_vals_buf[i])) {
                set_str(out->err_ar, sizeof(out->err_ar), "صيغة رقم غير صالحة");
                return;
            }
        }
        if (!parse_req(inputs[4], &g_vals_buf[4])) {
            set_str(out->err_ar, sizeof(out->err_ar), "أدخل القيمة الأولى على الأقل");
            return;
        }
        int has_x2 = (inputs[5][0] != '\0');
        g_vals_buf[5] = 0.0;
        if (has_x2 && !parse_double(inputs[5], &g_vals_buf[5])) {
            set_str(out->err_ar, sizeof(out->err_ar), "القيمة الثانية غير صالحة");
            return;
        }
        if (!mth_solve_poly(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2], g_vals_buf[3],
                            g_vals_buf[4], has_x2, g_vals_buf[5],
                            &g_poly_res, out->err_ar, sizeof(out->err_ar))) return;
    }
    out->ok = 1;
    out->two_col = 2;
    int ln = 0;
    if (g_poly_res.has_x2) {
        format_double(g_poly_res.fx1, g_num1, sizeof(g_num1));
        format_double(g_poly_res.fx2, g_num2, sizeof(g_num2));
        set_str(out->lines_left[ln], 56, "f(x1)=");
        append_str(out->lines_left[ln], 56, g_num1);
        append_str(out->lines_left[ln], 56, " , f(x2)=");
        append_str(out->lines_left[ln], 56, g_num2);
        set_str(out->lines_right[ln], 56, is_ar ? "التعويض" : "Eval");
        ln++;
        if (g_poly_res.has_msec) {
            fmt_kv(out->lines_left[ln], 56, "m_sec = ", g_poly_res.m_sec, "");
        } else {
            set_str(out->lines_left[ln], 56, "UNDEF");
        }
        set_str(out->lines_right[ln], 56, is_ar ? "معدل التغير" : "Rate");
        ln++;
    } else {
        fmt_kv(out->lines_left[ln], 56, "f(x1) = ", g_poly_res.fx1, "");
        set_str(out->lines_right[ln], 56, is_ar ? "التعويض" : "Eval");
        ln++;
    }
    if (g_yint_def) fmt_kv(out->lines_left[ln], 56, "f(0) = ", g_poly_res.y_int, "");
    else            set_str(out->lines_left[ln], 56, "f(0) = UNDEF");
    set_str(out->lines_right[ln], 56, is_ar ? "المقطع الصادي" : "y-int");
    ln++;
    if (g_poly_res.sym_type == 1) {
        set_str(out->lines_left[ln], 56, is_ar ? "" : "Even (y-axis)");
        set_str(out->lines_right[ln], 56, is_ar ? "دالة زوجية" : "Symmetry");
    } else if (g_poly_res.sym_type == 2) {
        set_str(out->lines_left[ln], 56, is_ar ? "" : "Odd (origin)");
        set_str(out->lines_right[ln], 56, is_ar ? "دالة فردية" : "Symmetry");
    } else if (g_poly_res.sym_type == 3) {
        set_str(out->lines_left[ln], 56, is_ar ? "" : "Zero (Even & Odd)");
        set_str(out->lines_right[ln], 56, is_ar ? "دالة صفرية زوجية وفردية معا" : "Symmetry");
    } else {
        set_str(out->lines_left[ln], 56, is_ar ? "" : "Neither");
        set_str(out->lines_right[ln], 56, is_ar ? "ليست زوجية ولا فردية" : "Symmetry");
    }
    out->line_count = ln + 1;
}

void mth_solve_ui_lang(int tool_id, const char inputs[MTH_MAX_VARS][18],
                       int mode_sel, int quad_sel, int exact_mode, int is_ar,
                       MathSolveOut *out)
{
    clear_out(out);

    if (tool_id == TOOL_SECANT) {
        solve_ui_secant(inputs, mode_sel, is_ar, out);
        return;
    }

    if (tool_id == TOOL_POLY) {
        solve_ui_poly(inputs, mode_sel, is_ar, out);
        return;
    }

    if (tool_id == TOOL_QUAD) {
        if (!parse_req(inputs[0], &g_vals_buf[0]) ||
            !parse_opt(inputs[1], 0.0, &g_vals_buf[1]) ||
            !parse_opt(inputs[2], 0.0, &g_vals_buf[2])) {
            set_str(out->err_ar, sizeof(out->err_ar), "أدخل معاملات المعادلة التربيعية");
            return;
        }
        if (!mth_solve_quad(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2],
                            &g_quad_res, out->err_ar, sizeof(out->err_ar))) return;
        out->ok = 1;
        out->two_col = 2;
        out->line_count = 4;
        fmt_kv(out->lines_left[0], 56, "D = ", g_quad_res.disc, "");
        set_str(out->lines_right[0], 56, is_ar ? "المميز" : "Disc.");
        if (g_quad_res.real_roots == 2) {
            format_double(g_quad_res.x1, g_num1, sizeof(g_num1));
            format_double(g_quad_res.x2, g_num2, sizeof(g_num2));
            set_str(out->lines_left[1], 56, "x1=");
            append_str(out->lines_left[1], 56, g_num1);
            append_str(out->lines_left[1], 56, " , x2=");
            append_str(out->lines_left[1], 56, g_num2);
        } else if (g_quad_res.real_roots == 1) {
            fmt_kv(out->lines_left[1], 56, "x = ", g_quad_res.x1, "");
        } else {
            format_double(g_quad_res.x1, g_num1, sizeof(g_num1));
            format_double(g_quad_res.x2, g_num2, sizeof(g_num2));
            set_str(out->lines_left[1], 56, g_num1);
            append_str(out->lines_left[1], 56, " +/- ");
            append_str(out->lines_left[1], 56, g_num2);
            append_str(out->lines_left[1], 56, "i");
        }
        set_str(out->lines_right[1], 56, is_ar ? "الجذور" : "Roots");
        fmt_pair_line(out->lines_left[2], 56, "V=", g_quad_res.xv, g_quad_res.yv);
        set_str(out->lines_right[2], 56, is_ar ? "الرأس" : "Vertex");
        set_str(out->lines_left[3], 56, g_quad_res.is_min ? "Minimum" : "Maximum");
        set_str(out->lines_right[3], 56,
                is_ar ? (g_quad_res.is_min ? "قيمة صغرى" : "قيمة عظمى") : "Extrema");
        return;
    }

    if (tool_id == TOOL_INTERVAL) {
        int mode = mode_sel;
        if (mode == 13) {
            if (!parse_req(inputs[0], &g_vals_buf[0]) ||
                !parse_opt(inputs[1], 0.0, &g_vals_buf[1]) ||
                !parse_opt(inputs[2], 0.0, &g_vals_buf[2])) {
                set_str(out->err_ar, sizeof(out->err_ar), "أدخل معاملات المقام التربيعي");
                return;
            }
            if (!mth_solve_quad(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2],
                                &g_quad_res, out->err_ar, sizeof(out->err_ar))) return;
            out->ok = 1;
            out->two_col = 2;
            out->line_count = 3;
            if (g_quad_res.real_roots == 2) {
                double r1 = g_quad_res.x1 < g_quad_res.x2 ? g_quad_res.x1 : g_quad_res.x2;
                double r2 = g_quad_res.x1 < g_quad_res.x2 ? g_quad_res.x2 : g_quad_res.x1;
                format_double(r1, g_num1, sizeof(g_num1));
                format_double(r2, g_num2, sizeof(g_num2));
                set_str(out->lines_left[0], 56, "R - {");
                append_str(out->lines_left[0], 56, g_num1);
                append_str(out->lines_left[0], 56, ", ");
                append_str(out->lines_left[0], 56, g_num2);
                append_str(out->lines_left[0], 56, "}");
                set_str(out->lines_left[1], 56, "x != ");
                append_str(out->lines_left[1], 56, g_num1);
                append_str(out->lines_left[1], 56, ", ");
                append_str(out->lines_left[1], 56, g_num2);
                set_str(out->lines_left[2], 56, "{x | x!=");
                append_str(out->lines_left[2], 56, g_num1);
                append_str(out->lines_left[2], 56, ", x!=");
                append_str(out->lines_left[2], 56, g_num2);
                append_str(out->lines_left[2], 56, "}");
            } else if (g_quad_res.real_roots == 1) {
                format_double(g_quad_res.x1, g_num1, sizeof(g_num1));
                set_str(out->lines_left[0], 56, "R - {");
                append_str(out->lines_left[0], 56, g_num1);
                append_str(out->lines_left[0], 56, "}");
                set_str(out->lines_left[1], 56, "x != ");
                append_str(out->lines_left[1], 56, g_num1);
                set_str(out->lines_left[2], 56, "{x | x!=");
                append_str(out->lines_left[2], 56, g_num1);
                append_str(out->lines_left[2], 56, ", x in R}");
            } else {
                set_str(out->lines_left[0], 56, "(-inf, inf)");
                set_str(out->lines_left[1], 56, "x in R");
                set_str(out->lines_left[2], 56, "{x | x in R}");
            }
            set_str(out->lines_right[0], 56, is_ar ? "المجال" : "Domain");
            set_str(out->lines_right[1], 56, is_ar ? "الشرط" : "Condition");
            set_str(out->lines_right[2], 56, is_ar ? "الصفة المميزة" : "Set-builder");
            return;
        }

        if (mode != 14) {
            if (!parse_req(inputs[0], &g_vals_buf[0])) {
                set_str(out->err_ar, sizeof(out->err_ar), "أدخل القيمة الأولى المطلوبة");
                return;
            }
        } else {
            g_vals_buf[0] = 0.0;
        }
        g_vals_buf[1] = 0.0;
        if (mode >= 5 && mode <= 9) {
            if (!parse_req(inputs[1], &g_vals_buf[1])) {
                set_str(out->err_ar, sizeof(out->err_ar), "أدخل قيمتي الطرفين كاملة");
                return;
            }
        } else if (mode >= 10 && mode <= 12) {
            if (!parse_opt(inputs[1], 0.0, &g_vals_buf[1])) {
                set_str(out->err_ar, sizeof(out->err_ar), "قيمة الثابت غير صالحة");
                return;
            }
        }
        if (!mth_solve_interval_all(mode, g_vals_buf[0], g_vals_buf[1],
                                    g_eq_buf, sizeof(g_eq_buf),
                                    g_ineq_buf, sizeof(g_ineq_buf),
                                    g_set_buf, sizeof(g_set_buf),
                                    out->err_ar, sizeof(out->err_ar))) return;
        out->ok = 1;
        out->two_col = 2;
        out->line_count = 3;
        set_str(out->lines_left[0],  56, g_eq_buf);
        set_str(out->lines_right[0], 56, is_ar ? "الفترة" : "Interval");
        set_str(out->lines_left[1],  56, g_ineq_buf);
        set_str(out->lines_right[1], 56, is_ar ? "المتباينة" : "Ineq");
        set_str(out->lines_left[2],  56, g_set_buf);
        set_str(out->lines_right[2], 56, is_ar ? "الصفة المميزة" : "Set-builder");
        return;
    }

    if (tool_id == TOOL_COMPOUND) {
        for (int i = 0; i < 4; i++) {
            if (!parse_req(inputs[i], &g_vals_buf[i])) {
                set_str(out->err_ar, sizeof(out->err_ar), "أدخل جميع قيم الربح المركب");
                return;
            }
        }
        double A = 0.0, I = 0.0;
        if (!mth_solve_compound(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2], g_vals_buf[3],
                                &A, &I, out->err_ar, sizeof(out->err_ar))) return;
        out->ok = 1;
        out->two_col = 2;
        out->line_count = 2;
        fmt_kv(out->lines_left[0], 56, "A = ", A, "");
        set_str(out->lines_right[0], 56, is_ar ? "المبلغ الكلي" : "Total A");
        fmt_kv(out->lines_left[1], 56, "I = ", I, "");
        set_str(out->lines_right[1], 56, is_ar ? "صافي الربح" : "Profit I");
        return;
    }

    if (tool_id == TOOL_LOG) {
        if (!parse_req(inputs[0], &g_vals_buf[0]) || !parse_req(inputs[1], &g_vals_buf[1])) {
            set_str(out->err_ar, sizeof(out->err_ar), "أدخل الأساس والعدد داخل اللوغاريتم");
            return;
        }
        double y = 0.0;
        if (!mth_solve_log_base(g_vals_buf[0], g_vals_buf[1], &y,
                                out->err_ar, sizeof(out->err_ar))) return;
        out->ok = 1;
        out->two_col = 2;
        out->line_count = 1;
        fmt_kv(out->lines_left[0], 56, "y = ", y, "");
        set_str(out->lines_right[0], 56, is_ar ? "قيمة اللوغاريتم" : "Value");
        return;
    }

    if (tool_id == TOOL_EXP_GEN) {
        if (!parse_req(inputs[0], &g_vals_buf[0]) ||
            !parse_opt(inputs[1], 1.0, &g_vals_buf[1]) ||
            !parse_opt(inputs[2], 0.0, &g_vals_buf[2]) ||
            !parse_req(inputs[3], &g_vals_buf[3]) ||
            !parse_opt(inputs[4], 0.0, &g_vals_buf[4]) ||
            !parse_opt(inputs[5], 1.0, &g_vals_buf[5])) {
            set_str(out->err_ar, sizeof(out->err_ar), "أدخل الأساس الأيسر والأساس الأيمن");
            return;
        }
        double x = 0.0;
        int dsign = 1;
        if (!mth_solve_exp_gen_ex(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2],
                                  g_vals_buf[3], g_vals_buf[4], g_vals_buf[5],
                                  &x, &dsign, out->err_ar, sizeof(out->err_ar))) return;
        out->ok = 1;
        out->two_col = 2;
        out->line_count = 2;
        fmt_kv(out->lines_left[0], 56, "x = ", x, "");
        set_str(out->lines_right[0], 56, is_ar ? "الحل" : "Solution");
        if (dsign > 0) {
            set_str(out->lines_left[1], 56, is_ar ? "" : "Ineq: Keep sign");
            set_str(out->lines_right[1], 56, is_ar ? "المتباينة نفس الإشارة" : "Sign");
        } else {
            set_str(out->lines_left[1], 56, is_ar ? "" : "Ineq: Flip sign!");
            set_str(out->lines_right[1], 56, is_ar ? "المتباينة اعكس الإشارة" : "Sign");
        }
        return;
    }

    if (tool_id == TOOL_LOG_EQ) {
        if (mode_sel == 1 || mode_sel == 2) {
            if (!parse_req(inputs[0], &g_vals_buf[0]) || !parse_req(inputs[1], &g_vals_buf[1])) {
                set_str(out->err_ar, sizeof(out->err_ar), "أدخل الأساس والعدد داخل اللوغاريتم");
                return;
            }
            double y = 0.0;
            if (!mth_solve_log_base(g_vals_buf[0], g_vals_buf[1], &y,
                                    out->err_ar, sizeof(out->err_ar))) return;
            out->ok = 1;
            out->two_col = 2;
            if (mode_sel == 1) {
                out->line_count = 1;
                fmt_kv(out->lines_left[0], 56, "y = ", y, "");
                set_str(out->lines_right[0], 56, is_ar ? "قيمة اللوغاريتم" : "Value");
            } else {
                out->line_count = 3;
                fmt_kv(out->lines_left[0], 56, "log(x) = ", log10(g_vals_buf[1]), "");
                set_str(out->lines_right[0], 56, is_ar ? "البسط" : "Num");
                fmt_kv(out->lines_left[1], 56, "log(b) = ", log10(g_vals_buf[0]), "");
                set_str(out->lines_right[1], 56, is_ar ? "المقام" : "Den");
                fmt_kv(out->lines_left[2], 56, "y = ", y, "");
                set_str(out->lines_right[2], 56, is_ar ? "الناتج" : "Result");
            }
            return;
        }
        if (!parse_req(inputs[0], &g_vals_buf[0]) ||
            !parse_opt(inputs[1], 1.0, &g_vals_buf[1]) ||
            !parse_opt(inputs[2], 0.0, &g_vals_buf[2]) ||
            !parse_req(inputs[3], &g_vals_buf[3])) {
            set_str(out->err_ar, sizeof(out->err_ar), "أدخل الأساس وقيمة الطرف الأيمن");
            return;
        }
        double x = 0.0;
        if (!mth_solve_log_eq(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2], g_vals_buf[3],
                              &x, out->err_ar, sizeof(out->err_ar))) return;
        out->ok = 1;
        out->two_col = 2;
        out->line_count = 1;
        fmt_kv(out->lines_left[0], 56, "x = ", x, "");
        set_str(out->lines_right[0], 56, is_ar ? "حل المعادلة" : "Solution");
        return;
    }

    if (tool_id == TOOL_TRIG6) {
        if (!parse_req(inputs[0], &g_vals_buf[0])) {
            set_str(out->err_ar, sizeof(out->err_ar),
                    is_ar ? "أدخل قيمة صحيحة للنسبة" : "Enter a valid trig ratio");
            return;
        }
        int out_of_range = ((mode_sel == TRIG_SIN || mode_sel == TRIG_COS) && fabs(g_vals_buf[0]) > 1.0 + 1e-12) ||
                           ((mode_sel == TRIG_CSC || mode_sel == TRIG_SEC) && fabs(g_vals_buf[0]) < 1.0 - 1e-12);
        if (!out_of_range && !mth_trig6_sign_ok(mode_sel, quad_sel, g_vals_buf[0])) {
            set_str(out->err_ar, sizeof(out->err_ar),
                    is_ar ? "إشارة القيمة لا تطابق الربع المختار"
                          : "Sign mismatch with quadrant!");
            return;
        }
        if (!mth_solve_trig6(mode_sel, quad_sel, g_vals_buf[0],
                             &g_trig_res, out->err_ar, sizeof(out->err_ar))) return;
        mth_trig6_format_out(&g_trig_res, exact_mode, out);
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
        out->two_col = 2;
        set_str(out->lines_left[0], 56, mth_teq_name(mode_sel));
        append_str(out->lines_left[0], 56, "(t) = ");
        format_double(g_teq_res.rhs_val, g_num1, sizeof(g_num1));
        append_str(out->lines_left[0], 56, g_num1);
        set_str(out->lines_right[0], 56, is_ar ? "المعادلة" : "Equation");
        if (g_teq_res.count == 1) {
            out->line_count = 2;
            fmt_kv(out->lines_left[1], 56, "t = ", g_teq_res.sol[0], " deg");
            set_str(out->lines_right[1], 56, is_ar ? "الزاوية" : "Angle");
        } else {
            out->line_count = 3;
            fmt_kv(out->lines_left[1], 56, "t1 = ", g_teq_res.sol[0], " deg");
            set_str(out->lines_right[1], 56, is_ar ? "الحل الأول" : "Angle 1");
            fmt_kv(out->lines_left[2], 56, "t2 = ", g_teq_res.sol[1], " deg");
            set_str(out->lines_right[2], 56, is_ar ? "الحل الثاني" : "Angle 2");
        }
        return;
    }

    if (tool_id == TOOL_PARAB_V || tool_id == TOOL_PARAB_H) {
        int ok = 0;
        if (mode_sel == 1) {
            if (!parse_opt(inputs[0], 0.0, &g_vals_buf[0]) ||
                !parse_req(inputs[1], &g_vals_buf[1]) ||
                !parse_opt(inputs[2], 0.0, &g_vals_buf[2])) {
                set_str(out->err_ar, sizeof(out->err_ar), "أدخل المعامل أمام القوس الخطي");
                return;
            }
            ok = (tool_id == TOOL_PARAB_V)
                ? mth_solve_parabola_direct_v(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2],
                                              &g_par_res, out->err_ar, sizeof(out->err_ar))
                : mth_solve_parabola_direct_h(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2],
                                              &g_par_res, out->err_ar, sizeof(out->err_ar));
        } else {
            if (!parse_opt(inputs[0], 0.0, &g_vals_buf[0]) ||
                !parse_opt(inputs[1], 0.0, &g_vals_buf[1]) ||
                !parse_req(inputs[2], &g_vals_buf[2])) {
                set_str(out->err_ar, sizeof(out->err_ar), "أدخل قيمة الوتر البؤري مع الإشارة");
                return;
            }
            ok = (tool_id == TOOL_PARAB_V)
                ? mth_solve_parabola_std_v(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2],
                                           &g_par_res, out->err_ar, sizeof(out->err_ar))
                : mth_solve_parabola_std_h(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2],
                                           &g_par_res, out->err_ar, sizeof(out->err_ar));
        }
        if (!ok) return;
        fill_parabola_out(&g_par_res, is_ar, out);
        return;
    }

    if (tool_id == TOOL_PARAB_REV) {
        if (mode_sel == 1 || mode_sel == 2) {
            for (int i = 0; i < 3; i++) {
                if (!parse_req(inputs[i], &g_vals_buf[i])) {
                    set_str(out->err_ar, sizeof(out->err_ar), "أدخل إحداثيات الرأس وقيمة الدليل");
                    return;
                }
            }
            if (!mth_solve_parabola_vdir(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2],
                                         (mode_sel == 2),
                                         &g_par_res, g_eq_buf, sizeof(g_eq_buf),
                                         out->err_ar, sizeof(out->err_ar))) return;
            out->ok = 1;
            out->two_col = 2;
            out->line_count = 4;
            set_str(out->lines_left[0], 56, g_eq_buf);
            set_str(out->lines_right[0], 56, is_ar ? "المعادلة" : "Equation");
            if (!g_par_res.is_horiz) {
                set_str(out->lines_left[1], 56, g_par_res.dir_pos ? "Opens UP" : "Opens DOWN");
                set_str(out->lines_right[1], 56, is_ar ? (g_par_res.dir_pos ? "مفتوح للأعلى" : "مفتوح للأسفل") : "Dir");
            } else {
                set_str(out->lines_left[1], 56, g_par_res.dir_pos ? "Opens RIGHT" : "Opens LEFT");
                set_str(out->lines_right[1], 56, is_ar ? (g_par_res.dir_pos ? "مفتوح لليمين" : "مفتوح لليسار") : "Dir");
            }
            fmt_pair_line(out->lines_left[2], 56, "F=", g_par_res.fx, g_par_res.fy);
            set_str(out->lines_right[2], 56, is_ar ? "البؤرة" : "Focus");
            fmt_kv(out->lines_left[3], 56, "c=", g_par_res.c, "  |  4c=");
            format_double(clean_zero(4.0 * g_par_res.c), g_num1, sizeof(g_num1));
            append_str(out->lines_left[3], 56, g_num1);
            set_str(out->lines_right[3], 56, is_ar ? "البعد والوتر" : "c & 4c");
            return;
        }
        for (int i = 0; i < 4; i++) {
            if (!parse_req(inputs[i], &g_vals_buf[i])) {
                set_str(out->err_ar, sizeof(out->err_ar), "أدخل إحداثيات الرأس والبؤرة كاملة");
                return;
            }
        }
        if (!mth_solve_parabola_rev(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2], g_vals_buf[3],
                                    &g_par_res, g_eq_buf, sizeof(g_eq_buf),
                                    out->err_ar, sizeof(out->err_ar))) return;
        out->ok = 1;
        out->two_col = 2;
        out->line_count = 4;
        set_str(out->lines_left[0], 56, g_eq_buf);
        set_str(out->lines_right[0], 56, is_ar ? "المعادلة" : "Equation");
        if (!g_par_res.is_horiz) {
            set_str(out->lines_left[1], 56, g_par_res.dir_pos ? "Opens UP" : "Opens DOWN");
            set_str(out->lines_right[1], 56, is_ar ? (g_par_res.dir_pos ? "مفتوح للأعلى" : "مفتوح للأسفل") : "Dir");
            fmt_kv(out->lines_left[2], 56, "y = ", g_par_res.directrix, "");
        } else {
            set_str(out->lines_left[1], 56, g_par_res.dir_pos ? "Opens RIGHT" : "Opens LEFT");
            set_str(out->lines_right[1], 56, is_ar ? (g_par_res.dir_pos ? "مفتوح لليمين" : "مفتوح لليسار") : "Dir");
            fmt_kv(out->lines_left[2], 56, "x = ", g_par_res.directrix, "");
        }
        set_str(out->lines_right[2], 56, is_ar ? "الدليل" : "Directrix");
        fmt_kv(out->lines_left[3], 56, "c = ", g_par_res.c, "");
        set_str(out->lines_right[3], 56, is_ar ? "البعد البؤري" : "Focus c");
        return;
    }

    if (tool_id == TOOL_DISC) {
        if (!parse_req(inputs[0], &g_vals_buf[0])) {
            set_str(out->err_ar, sizeof(out->err_ar), "أدخل النقطة المختبرة");
            return;
        }
        if (mode_sel == 1) {
            for (int i = 1; i < 6; i++) {
                if (!parse_opt(inputs[i], 0.0, &g_vals_buf[i])) {
                    set_str(out->err_ar, sizeof(out->err_ar), "صيغة رقم غير صالحة");
                    return;
                }
            }
            if (!mth_solve_disc_rat(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2],
                                    g_vals_buf[3], g_vals_buf[4], g_vals_buf[5],
                                    &g_disc_rat_res, out->err_ar, sizeof(out->err_ar))) return;
            out->ok = 1;
            out->two_col = 2;
            out->line_count = 3;
            format_double(g_disc_rat_res.num, g_num1, sizeof(g_num1));
            format_double(g_disc_rat_res.den, g_num2, sizeof(g_num2));
            set_str(out->lines_left[0], 56, "N=");
            append_str(out->lines_left[0], 56, g_num1);
            append_str(out->lines_left[0], 56, "  ,  D=");
            append_str(out->lines_left[0], 56, g_num2);
            set_str(out->lines_right[0], 56, is_ar ? "البسط والمقام" : "Num/Den");
            if (g_disc_rat_res.type == 0) {
                set_str(out->lines_left[1], 56, is_ar ? "" : "Continuous");
                set_str(out->lines_right[1], 56, is_ar ? "متصلة" : "Type");
            } else if (g_disc_rat_res.type == 1) {
                set_str(out->lines_left[1], 56, "0/0");
                set_str(out->lines_right[1], 56, is_ar ? "عدم اتصال قابل للإزالة" : "Removable");
            } else {
                set_str(out->lines_left[1], 56, "c/0");
                set_str(out->lines_right[1], 56, is_ar ? "عدم اتصال لانهائي" : "Infinite");
            }
            if (g_disc_rat_res.has_limit) {
                fmt_kv(out->lines_left[2], 56, "lim = ", g_disc_rat_res.limit_val, "");
                set_str(out->lines_right[2], 56, is_ar ? "النهاية" : "Limit");
            } else {
                set_str(out->lines_left[2], 56, "DNE");
                set_str(out->lines_right[2], 56, is_ar ? "النهاية غير موجودة" : "Limit");
            }
            return;
        }
        for (int i = 1; i < 5; i++) {
            if (!parse_opt(inputs[i], 0.0, &g_vals_buf[i])) {
                set_str(out->err_ar, sizeof(out->err_ar), "صيغة رقم غير صالحة");
                return;
            }
        }
        if (!mth_solve_disc(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2],
                            g_vals_buf[3], g_vals_buf[4],
                            &g_disc_res, out->err_ar, sizeof(out->err_ar))) return;
        out->ok = 1;
        out->two_col = 2;
        out->line_count = 3;
        format_double(g_disc_res.L1, g_num1, sizeof(g_num1));
        format_double(g_disc_res.L2, g_num2, sizeof(g_num2));
        set_str(out->lines_left[0], 56, "L1=");
        append_str(out->lines_left[0], 56, g_num1);
        append_str(out->lines_left[0], 56, "  ,  L2=");
        append_str(out->lines_left[0], 56, g_num2);
        set_str(out->lines_right[0], 56, is_ar ? "النهايتان" : "Limits");
        if (g_disc_res.is_cont) {
            set_str(out->lines_left[1], 56, is_ar ? "" : "Continuous");
            set_str(out->lines_right[1], 56, is_ar ? "متصلة" : "Type");
        } else {
            set_str(out->lines_left[1], 56, is_ar ? "" : "Jump Discontinuity");
            set_str(out->lines_right[1], 56, is_ar ? "عدم اتصال قفزي" : "Type");
        }
        set_str(out->lines_left[2], 56, "0/0: hole | c/0: inf");
        set_str(out->lines_right[2], 56, is_ar ? "قاعدة" : "Rule");
        return;
    }

    if (tool_id == TOOL_EVENODD) {
        g_yint_def = 1;
        int sym_type = 0;
        double y_int = 0.0;
        if (mode_sel == 1) {
            if (!parse_opt(inputs[0], 0.0, &g_vals_buf[0]) ||
                !parse_opt(inputs[1], 4.0, &g_vals_buf[1]) ||
                !parse_opt(inputs[2], 0.0, &g_vals_buf[2]) ||
                !parse_opt(inputs[3], 2.0, &g_vals_buf[3]) ||
                !parse_opt(inputs[4], 0.0, &g_vals_buf[4]) ||
                !parse_opt(inputs[5], 1.0, &g_vals_buf[5]) ||
                !parse_opt(inputs[6], 0.0, &g_vals_buf[6])) {
                set_str(out->err_ar, sizeof(out->err_ar), "صيغة رقم غير صالحة");
                return;
            }
            if (!mth_solve_pow_poly(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2], g_vals_buf[3],
                                    g_vals_buf[4], g_vals_buf[5], g_vals_buf[6],
                                    0, 0.0, 0, 0.0,
                                    &g_poly_res, &g_yint_def, out->err_ar, sizeof(out->err_ar))) return;
            sym_type = g_poly_res.sym_type;
            y_int = g_poly_res.y_int;
        } else {
            for (int i = 0; i < 6; i++) {
                if (!parse_opt(inputs[i], 0.0, &g_vals_buf[i])) {
                    set_str(out->err_ar, sizeof(out->err_ar), "صيغة رقم غير صالحة");
                    return;
                }
            }
            if (!mth_solve_evenodd(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2],
                                   g_vals_buf[3], g_vals_buf[4], g_vals_buf[5],
                                   &g_eo_res, out->err_ar, sizeof(out->err_ar))) return;
            sym_type = g_eo_res.sym_type;
            y_int = g_eo_res.y_int;
        }
        out->ok = 1;
        out->two_col = 2;
        out->line_count = 2;
        if (sym_type == 1) {
            set_str(out->lines_left[0], 56, is_ar ? "" : "Even (y-axis sym)");
            set_str(out->lines_right[0], 56, is_ar ? "دالة زوجية متماثلة حول محور الصادات" : "Symmetry");
        } else if (sym_type == 2) {
            set_str(out->lines_left[0], 56, is_ar ? "" : "Odd (origin sym)");
            set_str(out->lines_right[0], 56, is_ar ? "دالة فردية متماثلة حول نقطة الأصل" : "Symmetry");
        } else if (sym_type == 3) {
            set_str(out->lines_left[0], 56, is_ar ? "" : "Zero (Even & Odd)");
            set_str(out->lines_right[0], 56, is_ar ? "دالة صفرية زوجية وفردية معا" : "Symmetry");
        } else {
            set_str(out->lines_left[0], 56, is_ar ? "" : "Neither");
            set_str(out->lines_right[0], 56, is_ar ? "ليست زوجية ولا فردية" : "Symmetry");
        }
        if (g_yint_def) fmt_kv(out->lines_left[1], 56, "f(0) = ", y_int, "");
        else            set_str(out->lines_left[1], 56, "f(0) = UNDEF");
        set_str(out->lines_right[1], 56, is_ar ? "المقطع الصادي" : "y-int");
        return;
    }

    if (tool_id == TOOL_INV_ZERO) {
        if (mode_sel == 3) {
            if (!parse_opt(inputs[0], 1.0, &g_vals_buf[0]) ||
                !parse_opt(inputs[1], 3.0, &g_vals_buf[1]) ||
                !parse_opt(inputs[2], 0.0, &g_vals_buf[2])) {
                set_str(out->err_ar, sizeof(out->err_ar), "صيغة رقم غير صالحة");
                return;
            }
            if (!mth_solve_inv_pow(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2],
                                   &g_inv_pow_res, out->err_ar, sizeof(out->err_ar))) return;
            out->ok = 1;
            out->two_col = 2;
            out->line_count = 4;
            set_str(out->lines_left[0],  56, g_inv_pow_res.inv_eq);
            set_str(out->lines_right[0], 56, is_ar ? "المعكوس" : "Inverse");
            set_str(out->lines_left[1],  56, g_inv_pow_res.zero_str);
            set_str(out->lines_right[1], 56, is_ar ? "الأصفار" : "Zero");
            set_str(out->lines_left[2],  56, g_inv_pow_res.dom_str);
            set_str(out->lines_right[2], 56, is_ar ? "المجال" : "Domain");
            set_str(out->lines_left[3],  56, g_inv_pow_res.cond_str);
            set_str(out->lines_right[3], 56, is_ar ? "الشرط" : "Note");
            return;
        }
        if (mode_sel == 1) {
            if (!parse_req(inputs[0], &g_vals_buf[0]) ||
                !parse_opt(inputs[1], 0.0, &g_vals_buf[1]) ||
                !parse_opt(inputs[2], 0.0, &g_vals_buf[2]) ||
                !parse_opt(inputs[3], 0.0, &g_vals_buf[3])) {
                set_str(out->err_ar, sizeof(out->err_ar), "أدخل معاملات البسط والمقام");
                return;
            }
            if (!mth_solve_inv_rat(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2], g_vals_buf[3],
                                   &g_inv_rat_res, out->err_ar, sizeof(out->err_ar))) return;
            out->ok = 1;
            out->two_col = 2;
            out->line_count = 4;
            set_str(out->lines_left[0],  56, g_inv_rat_res.inv_eq);
            set_str(out->lines_right[0], 56, is_ar ? "المعكوس" : "Inverse");
            set_str(out->lines_left[1],  56, g_inv_rat_res.zero_str);
            set_str(out->lines_right[1], 56, is_ar ? "الأصفار" : "Zero");
            set_str(out->lines_left[2],  56, g_inv_rat_res.dom_str);
            set_str(out->lines_right[2], 56, is_ar ? "المجال" : "Domain");
            set_str(out->lines_left[3],  56, g_inv_rat_res.rng_str);
            set_str(out->lines_right[3], 56, is_ar ? "المدى" : "Range");
            return;
        }
        if (mode_sel == 2) {
            if (!parse_req(inputs[0], &g_vals_buf[0]) ||
                !parse_opt(inputs[1], 0.0, &g_vals_buf[1]) ||
                !parse_opt(inputs[2], 0.0, &g_vals_buf[2])) {
                set_str(out->err_ar, sizeof(out->err_ar), "أدخل معامل المتغير تحت الجذر");
                return;
            }
            if (!mth_solve_inv_root(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2],
                                    &g_inv_root_res, out->err_ar, sizeof(out->err_ar))) return;
            out->ok = 1;
            out->two_col = 2;
            out->line_count = 4;
            set_str(out->lines_left[0],  56, g_inv_root_res.inv_eq);
            set_str(out->lines_right[0], 56, is_ar ? "المعكوس" : "Inverse");
            set_str(out->lines_left[1],  56, g_inv_root_res.cond_str);
            set_str(out->lines_right[1], 56, is_ar ? "الشرط" : "Cond.");
            set_str(out->lines_left[2],  56, g_inv_root_res.dom_str);
            set_str(out->lines_right[2], 56, is_ar ? "المجال" : "Domain");
            set_str(out->lines_left[3],  56, g_inv_root_res.zero_str);
            set_str(out->lines_right[3], 56, is_ar ? "الأصفار" : "Zero");
            return;
        }
        if (!parse_req(inputs[0], &g_vals_buf[0]) ||
            !parse_opt(inputs[1], 0.0, &g_vals_buf[1])) {
            set_str(out->err_ar, sizeof(out->err_ar), "أدخل المعامل والثابت للدالة الخطية");
            return;
        }
        if (!mth_solve_inv_zero(g_vals_buf[0], g_vals_buf[1],
                                &g_inv_res, out->err_ar, sizeof(out->err_ar))) return;
        out->ok = 1;
        out->two_col = 2;
        out->line_count = 5;
        set_str(out->lines_left[0],  56, g_inv_res.inv_eq);
        set_str(out->lines_right[0], 56, is_ar ? "المعكوس" : "Inverse");
        set_str(out->lines_left[1],  56, g_inv_res.zero_str);
        set_str(out->lines_right[1], 56, is_ar ? "الأصفار" : "Zero");
        set_str(out->lines_left[2],  56, g_inv_res.rat_dom);
        set_str(out->lines_right[2], 56, is_ar ? "مجال الكسر" : "Rat dom");
        set_str(out->lines_left[3],  56, g_inv_res.root_dom);
        set_str(out->lines_right[3], 56, is_ar ? "مجال الجذر" : "Root dom");
        set_str(out->lines_left[4],  56, g_inv_res.den_root_dom);
        set_str(out->lines_right[4], 56, is_ar ? "جذر بالمقام" : "Den root");
        return;
    }

    if (tool_id == TOOL_COMP) {
        if (mode_sel == 2) {
            if (!parse_opt(inputs[0], 1.0, &g_vals_buf[0]) ||
                !parse_opt(inputs[1], 3.0, &g_vals_buf[1]) ||
                !parse_opt(inputs[2], 0.0, &g_vals_buf[2]) ||
                !parse_opt(inputs[3], 1.0, &g_vals_buf[3]) ||
                !parse_opt(inputs[4], 0.0, &g_vals_buf[4]) ||
                !parse_opt(inputs[5], 0.0, &g_vals_buf[5])) {
                set_str(out->err_ar, sizeof(out->err_ar), "صيغة رقم غير صالحة");
                return;
            }
            if (!mth_solve_comp_pl(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2],
                                   g_vals_buf[3], g_vals_buf[4], g_vals_buf[5],
                                   &g_comp_res, out->err_ar, sizeof(out->err_ar))) return;
            out->ok = 1;
            out->two_col = 0;
            out->line_count = 3;
        } else {
            for (int i = 0; i < 6; i++) {
                if (!parse_opt(inputs[i], 0.0, &g_vals_buf[i])) {
                    set_str(out->err_ar, sizeof(out->err_ar), "صيغة رقم غير صالحة");
                    return;
                }
            }
            int ok = (mode_sel == 1)
                ? mth_solve_comp_lq(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2],
                                    g_vals_buf[3], g_vals_buf[4], g_vals_buf[5],
                                    &g_comp_res, out->err_ar, sizeof(out->err_ar))
                : mth_solve_comp(g_vals_buf[0], g_vals_buf[1], g_vals_buf[2],
                                 g_vals_buf[3], g_vals_buf[4], g_vals_buf[5],
                                 &g_comp_res, out->err_ar, sizeof(out->err_ar));
            if (!ok) return;
            out->ok = 1;
            out->two_col = 0;
            out->line_count = 4;
        }

        format_double(g_comp_res.fx0, g_num1, sizeof(g_num1));
        format_double(g_comp_res.gx0, g_num2, sizeof(g_num2));
        format_double(g_comp_res.prod_x0, g_num3, sizeof(g_num3));
        set_str(out->lines_left[0], 56, "f(c)=");
        append_str(out->lines_left[0], 56, g_num1);
        append_str(out->lines_left[0], 56, " g(c)=");
        append_str(out->lines_left[0], 56, g_num2);
        append_str(out->lines_left[0], 56, " fg(c)=");
        append_str(out->lines_left[0], 56, g_num3);

        format_double(g_comp_res.fgx0, g_num1, sizeof(g_num1));
        format_double(g_comp_res.gfx0, g_num2, sizeof(g_num2));
        set_str(out->lines_left[1], 56, "[fog](c)=");
        append_str(out->lines_left[1], 56, g_num1);
        append_str(out->lines_left[1], 56, "  [gof](c)=");
        append_str(out->lines_left[1], 56, g_num2);

        if (mode_sel == 2) {
            set_str(out->lines_left[2], 56, "f(x)=ax^p+c  |  g(x)=mx+n");
        } else {
            set_str(out->lines_left[2], 56, "(f*g)=");
            append_str(out->lines_left[2], 56, g_comp_res.fg_str);
            set_str(out->lines_left[3], 56, (mode_sel == 1) ? "f(g(x))=" : "g(f(x))=");
            append_str(out->lines_left[3], 56, g_comp_res.gf_str);
        }
        return;
    }
}

void mth_solve_ui(int tool_id, const char inputs[MTH_MAX_VARS][18],
                  int mode_sel, int quad_sel, MathSolveOut *out)
{
    mth_solve_ui_lang(tool_id, inputs, mode_sel, quad_sel, 0, 1, out);
}
