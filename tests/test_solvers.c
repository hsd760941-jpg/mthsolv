#include "math_solver.h"
#include "numfmt.h"
#include "trig_simp.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static int g_pass = 0;
static int g_fail = 0;

static char g_buf[64];
static char g_err[96];
static char g_eq[64];
static char g_inputs[MTH_MAX_VARS][18];
static MathSolveOut g_out;
static PolyRes      g_poly;
static QuadRes      g_quad;
static CubicExtRes  g_cub;
static Trig6Res     g_trig;
static TrigAngleRes g_tang;
static TrigEqRes    g_teq;
static TrigEqQuadRes g_teqq;
static TrigSimpRes  g_ts;
static ParabolaRes  g_par;

static InvZeroRes   g_iz;
static InvRatRes    g_ir;
static InvRootRes   g_irt;
static InvPowRes    g_ip;
static DiscRes      g_dr;
static DiscRatRes   g_drr;
static DiscRatQuadRes g_drq;
static EvenOddRes   g_eo;
static CompRes      g_cr;
static int          g_yint_def;
static int          g_extr;
static double       g_fx1, g_fx2, g_ms, g_arg;
static char         g_f_int[80];
static char         g_f_ineq[80];
static char         g_f_set[80];

static void check_near(const char *name, double got, double exp_v, double tol)
{
    if (isfinite(got) && fabs(got - exp_v) <= tol) g_pass++;
    else {
        g_fail++;
        printf("FAIL [%s]: got %.10g, expected %.10g (tol %.3g)\n", name, got, exp_v, tol);
    }
}

static void check_str(const char *name, const char *got, const char *exp_s)
{
    if (got && strcmp(got, exp_s) == 0) g_pass++;
    else {
        g_fail++;
        printf("FAIL [%s]: got '%s', expected '%s'\n", name, got ? got : "(null)", exp_s);
    }
}

static void check_true(const char *name, int cond)
{
    if (cond) g_pass++;
    else {
        g_fail++;
        printf("FAIL [%s]\n", name);
    }
}

static void clear_in(void)
{
    for (int i = 0; i < MTH_MAX_VARS; i++) g_inputs[i][0] = '\0';
}

static void set_in(int idx, const char *s)
{
    strncpy(g_inputs[idx], s, 17);
    g_inputs[idx][17] = '\0';
}

static void check_arabic_safe(const char *name, const char *s)
{
    if (!s || s[0] == '\0') return;
    int has_ar = 0;
    for (int i = 0; s[i]; i++) {
        if ((unsigned char)s[i] >= 0x80) { has_ar = 1; break; }
    }
    if (!has_ar) return;
    for (int i = 0; s[i]; i++) {
        char c = s[i];
        if ((c >= '0' && c <= '9') || c == '<' || c == '>' || c == '/' ||
            c == '-' || c == '(' || c == ')' || c == '[' || c == ']') {
            g_fail++;
            printf("FAIL RTL/BiDi [%s]: forbidden char '%c' in '%s'\n", name, c, s);
            return;
        }
    }
    g_pass++;
}

int main(void)
{
    double v = 0.0, A = 0.0, I = 0.0;

    /* 0. Verify all 18 chapter tags are clean ASCII & all Arabic labels BiDi-safe */
    check_true("tool count 18", MTH_TOOL_COUNT == 18);
    for (int i = 0; i < MTH_TOOL_COUNT; i++) {
        const MathToolDef *t = mth_get_tool(i);
        check_true("ascii chapter tag", t->chapter_tag && t->chapter_tag[0] == 'C');
        check_arabic_safe("tool title_ar", t->title_ar);
        for (int j = 0; j < t->var_count; j++) {
            check_arabic_safe("var label_ar", t->vars[j].label_ar);
            check_arabic_safe("var desc_ar", mth_get_var_desc(i, 0, j, 1));
            const char *en_d = mth_get_var_desc(i, 0, j, 0);
            check_true("var desc_en non-empty", en_d && en_d[0] != '\0');
            check_true("var desc_en != sym", strcmp(en_d, t->vars[j].sym) != 0);
        }
        check_true("gold example", mth_get_example(i, 0)[0] == 'E');
        /* Zero '?' placeholders in echo lines when inputs are empty */
        clear_in();
        mth_build_echo(i, g_inputs, (i == TOOL_INTERVAL) ? 1 : 0, 1, g_buf, sizeof(g_buf));
        check_true("echo no qmark", strchr(g_buf, '?') == NULL);
    }

    /* 0b. Fraction & decimal parsing in parse_double */
    check_true("frac 3/5", parse_double("3/5", &v));
    check_near("frac 3/5 val", v, 0.6, 1e-12);
    check_true("frac -4/5", parse_double("-4/5", &v));
    check_near("frac -4/5 val", v, -0.8, 1e-12);
    check_true("frac 1.5/2", parse_double("1.5/2", &v));
    check_near("frac 1.5/2 val", v, 0.75, 1e-12);
    check_true("frac -1/-4", parse_double("-1/-4", &v));
    check_near("frac -1/-4 val", v, 0.25, 1e-12);
    check_true("frac div0", !parse_double("3/0", &v));
    check_true("frac double slash", !parse_double("1/2/3", &v));
    check_true("dec .5", parse_double(".5", &v));
    check_near("dec .5 val", v, 0.5, 1e-12);
    check_true("dec 0.5", parse_double("0.5", &v));
    check_near("dec 0.5 val", v, 0.5, 1e-12);
    check_true("dec -0.25", parse_double("-0.25", &v));
    check_near("dec -0.25 val", v, -0.25, 1e-12);

    /* 1. Secant (2 points): (0,0) & (1,4) -> m = 4 */
    check_true("secant ok", mth_solve_secant(0, 0, 1, 4, &v, g_err, sizeof(g_err)));
    format_double(v, g_buf, sizeof(g_buf));
    check_str("secant fmt", g_buf, "4");
    check_true("secant div0", !mth_solve_secant(2, 5, 2, 9, &v, g_err, sizeof(g_err)));

    /* 1b. Secant Mode 2: f(x) = 3x^2 - 8x + 2 on [4, 8] -> f(4)=18, f(8)=130, m=28 */
    clear_in(); set_in(0, "0"); set_in(1, "3"); set_in(2, "-8"); set_in(3, "2");
    set_in(4, "4"); set_in(5, "8");
    mth_solve_ui_lang(TOOL_SECANT, g_inputs, 1, 1, 0, 1, &g_out);
    check_true("secant m2 ok", g_out.ok && g_out.line_count == 3);
    check_str("secant m2 fx1", g_out.lines_left[0], "f(x1) = 18");
    check_str("secant m2 fx2", g_out.lines_left[1], "f(x2) = 130");
    check_str("secant m2 m",   g_out.lines_left[2], "m = 28");
    check_arabic_safe("secant m2 ar0", g_out.lines_right[0]);
    check_arabic_safe("secant m2 ar1", g_out.lines_right[1]);
    check_arabic_safe("secant m2 ar2", g_out.lines_right[2]);
    set_in(5, "4");
    mth_solve_ui_lang(TOOL_SECANT, g_inputs, 1, 1, 0, 0, &g_out);
    check_true("secant m2 div0", !g_out.ok);

    /* 2. Polynomial: eval + symmetry + y-intercept + optional x2 */
    check_true("poly odd ok", mth_solve_poly(1, 0, 3, 0, 0, 1, 1, &g_poly, g_err, sizeof(g_err)));
    check_near("poly odd m_sec", g_poly.m_sec, 4.0, 1e-9);
    check_true("poly odd sym", g_poly.sym_type == 2);

    check_true("poly even ok", mth_solve_poly(0, 3, 0, 2, 2, 0, 0, &g_poly, g_err, sizeof(g_err)));
    check_near("poly even f(2)", g_poly.fx1, 14.0, 1e-9);
    check_near("poly even yint", g_poly.y_int, 2.0, 1e-9);
    check_true("poly even sym", g_poly.sym_type == 1 && !g_poly.has_x2);

    check_true("poly neither", mth_solve_poly(0, 3, -2, 2, 2, 1, 3, &g_poly, g_err, sizeof(g_err)));
    check_near("poly neither m_sec", g_poly.m_sec, 13.0, 1e-9);
    check_true("poly neither sym", g_poly.sym_type == 0);

    /* 3. Quadratic + vertex + min/max */
    check_true("quad real ok", mth_solve_quad(1, -5, 6, &g_quad, g_err, sizeof(g_err)));
    check_near("quad D", g_quad.disc, 1.0, 1e-9);
    check_near("quad x1", g_quad.x1, 3.0, 1e-9);
    check_near("quad x2", g_quad.x2, 2.0, 1e-9);
    check_near("quad xv", g_quad.xv, 2.5, 1e-9);
    check_near("quad yv", g_quad.yv, -0.25, 1e-9);
    check_true("quad min", g_quad.real_roots == 2 && g_quad.is_min == 1);

    check_true("quad complex ok", mth_solve_quad(-1, 4, -5, &g_quad, g_err, sizeof(g_err)));
    check_true("quad complex flag", g_quad.real_roots == 0 && g_quad.is_min == 0);
    check_near("quad complex re", g_quad.x1, 2.0, 1e-9);
    check_near("quad complex im", g_quad.x2, 1.0, 1e-9);
    check_true("quad a=0 guard", !mth_solve_quad(0, 2, 1, &g_quad, g_err, sizeof(g_err)));

    /* 4. Interval notation converter & root domain (modes 1..10) */
    check_true("int1", mth_solve_interval(1, 3, 0, g_buf, sizeof(g_buf), g_err, sizeof(g_err)));
    check_str("int1 str", g_buf, "[3, \xE2\x88\x9E)");
    check_true("int2", mth_solve_interval(2, 3, 0, g_buf, sizeof(g_buf), g_err, sizeof(g_err)));
    check_str("int2 str", g_buf, "(3, \xE2\x88\x9E)");
    check_true("int3", mth_solve_interval(3, -1, 0, g_buf, sizeof(g_buf), g_err, sizeof(g_err)));
    check_str("int3 str", g_buf, "(-\xE2\x88\x9E, -1]");
    check_true("int4", mth_solve_interval(4, 0, 0, g_buf, sizeof(g_buf), g_err, sizeof(g_err)));
    check_str("int4 str", g_buf, "(-\xE2\x88\x9E, 0)");
    check_true("int5", mth_solve_interval(5, 1, 4, g_buf, sizeof(g_buf), g_err, sizeof(g_err)));
    check_str("int5 str", g_buf, "[1, 4]");
    check_true("int6", mth_solve_interval(6, 1, 4, g_buf, sizeof(g_buf), g_err, sizeof(g_err)));
    check_str("int6 str", g_buf, "(1, 4)");
    check_true("int7", mth_solve_interval(7, -1, 6, g_buf, sizeof(g_buf), g_err, sizeof(g_err)));
    check_str("int7 str", g_buf, "[-1, 6)");
    check_true("int8", mth_solve_interval(8, -1, 6, g_buf, sizeof(g_buf), g_err, sizeof(g_err)));
    check_str("int8 str", g_buf, "(-1, 6]");
    check_true("int9", mth_solve_interval(9, -2, 5, g_buf, sizeof(g_buf), g_err, sizeof(g_err)));
    check_str("int9 str", g_buf, "(-\xE2\x88\x9E, -2) U (5, \xE2\x88\x9E)");
    check_true("int10 pos", mth_solve_interval(10, 1, 2, g_buf, sizeof(g_buf), g_err, sizeof(g_err)));
    check_str("int10 pos str", g_buf, "[-2, \xE2\x88\x9E)");
    check_true("int10 neg", mth_solve_interval(10, -2, 6, g_buf, sizeof(g_buf), g_err, sizeof(g_err)));
    check_str("int10 neg str", g_buf, "(-\xE2\x88\x9E, 3]");
    check_true("int10 a=0 guard", !mth_solve_interval(10, 0, 5, g_buf, sizeof(g_buf), g_err, sizeof(g_err)));

    /* 4b. Interval all 3 forms (Interval, Inequality, Set-builder) */
    {
        check_true("int7 all", mth_solve_interval_all(7, -1, 6, g_f_int, 80, g_f_ineq, 80, g_f_set, 80, g_err, sizeof(g_err)));
        check_str("int7 all int",  g_f_int,  "[-1, 6)");
        check_str("int7 all ineq", g_f_ineq, "-1 <= x < 6");
        check_str("int7 all set",  g_f_set,  "{x | -1 <= x < 6, x in R}");

        check_true("int9 all", mth_solve_interval_all(9, -2, 5, g_f_int, 80, g_f_ineq, 80, g_f_set, 80, g_err, sizeof(g_err)));
        check_str("int9 all int",  g_f_int,  "(-\xE2\x88\x9E, -2) U (5, \xE2\x88\x9E)");
        check_str("int9 all ineq", g_f_ineq, "x < -2 or x > 5");
        check_str("int9 all set",  g_f_set,  "{x | x < -2 or x > 5, x in R}");

        check_true("int10+ all", mth_solve_interval_all(10, 1, 2, g_f_int, 80, g_f_ineq, 80, g_f_set, 80, g_err, sizeof(g_err)));
        check_str("int10+ all int",  g_f_int,  "[-2, \xE2\x88\x9E)");
        check_str("int10+ all ineq", g_f_ineq, "x >= -2");
        check_str("int10+ all set",  g_f_set,  "{x | x >= -2, x in R}");

        check_true("int10- all", mth_solve_interval_all(10, -2, 6, g_f_int, 80, g_f_ineq, 80, g_f_set, 80, g_err, sizeof(g_err)));
        check_str("int10- all int",  g_f_int,  "(-\xE2\x88\x9E, 3]");
        check_str("int10- all ineq", g_f_ineq, "x <= 3");
        check_str("int10- all set",  g_f_set,  "{x | x <= 3, x in R}");
    }

    /* 5. Compound interest: auto-percent (12 and 0.12 identical) + profit I = A - P */
    check_true("ci pct ok", mth_solve_compound(100000, 12, 24, 5, &A, &I, g_err, sizeof(g_err)));
    format_double(A, g_buf, sizeof(g_buf)); check_str("ci pct A", g_buf, "181939.67");
    format_double(I, g_buf, sizeof(g_buf)); check_str("ci pct I", g_buf, "81939.67");
    double A2 = 0.0, I2 = 0.0;
    check_true("ci dec ok", mth_solve_compound(100000, 0.12, 24, 5, &A2, &I2, g_err, sizeof(g_err)));
    check_near("ci pct==dec", A, A2, 1e-9);
    check_near("ci I==I2", I, I2, 1e-9);

    /* 6. Log any base + undefined guards */
    check_true("log6(8) ok", mth_solve_log_base(6, 8, &v, g_err, sizeof(g_err)));
    format_double(v, g_buf, sizeof(g_buf)); check_str("log6(8) fmt", g_buf, "1.16056");
    check_true("log neg x", !mth_solve_log_base(2, -4, &v, g_err, sizeof(g_err)));
    check_str("log neg err", g_err, "غير معرف");
    check_true("log a=1", !mth_solve_log_base(1, 5, &v, g_err, sizeof(g_err)));
    check_str("log a=1 err", g_err, "غير معرف");

    /* 7. General exponential equation: a^(px+q) = b^(rx+s) */
    check_true("exp 5^x=55", mth_solve_exp_gen(5, 1, 0, 55, 0, 1, &v, g_err, sizeof(g_err)));
    format_double(v, g_buf, sizeof(g_buf)); check_str("exp 5^x=55 fmt", g_buf, "2.4899");
    check_true("exp 2^(3x+1)=4^(x-2)", mth_solve_exp_gen(2, 3, 1, 4, 1, -2, &v, g_err, sizeof(g_err)));
    format_double(v, g_buf, sizeof(g_buf)); check_str("exp gen fmt", g_buf, "-5");

    /* UI defaults test: only a=5 and b=55 typed + inequality sign hint (EN/AR) */
    clear_in(); set_in(0, "5"); set_in(3, "55");
    mth_solve_ui_lang(TOOL_EXP_GEN, g_inputs, 0, 1, 0, 0, &g_out);
    check_true("exp ui def ok", g_out.ok && g_out.line_count == 2);
    check_str("exp ui def str", g_out.lines_left[0], "x = 2.4899");
    check_str("exp ui keep en", g_out.lines_left[1], "Ineq: Keep sign");
    mth_solve_ui_lang(TOOL_EXP_GEN, g_inputs, 0, 1, 0, 1, &g_out);
    check_str("exp ui keep ar", g_out.lines_right[1], "المتباينة نفس الإشارة");
    check_arabic_safe("exp keep ar safe", g_out.lines_right[1]);

    /* Negative denom case: 2^(x+0) = 8^(x-1) => denom = ln(2) - ln(8) < 0 */
    clear_in(); set_in(0, "2"); set_in(1, "1"); set_in(2, "0"); set_in(3, "8"); set_in(4, "1"); set_in(5, "-1");
    mth_solve_ui_lang(TOOL_EXP_GEN, g_inputs, 0, 1, 0, 0, &g_out);
    check_true("exp ui flip ok", g_out.ok);
    check_str("exp ui flip x", g_out.lines_left[0], "x = 1.5");
    check_str("exp ui flip en", g_out.lines_left[1], "Ineq: Flip sign!");
    mth_solve_ui_lang(TOOL_EXP_GEN, g_inputs, 0, 1, 0, 1, &g_out);
    check_str("exp ui flip ar", g_out.lines_right[1], "المتباينة اعكس الإشارة");
    check_arabic_safe("exp flip ar safe", g_out.lines_right[1]);

    /* 8. Logarithmic equation: log_b(a*x + c) = k */
    check_true("logeq ok", mth_solve_log_eq(2, 3, -1, 3, &v, g_err, sizeof(g_err)));
    format_double(v, g_buf, sizeof(g_buf)); check_str("logeq fmt", g_buf, "3");
    clear_in(); set_in(0, "10"); set_in(3, "2");
    mth_solve_ui(TOOL_LOG_EQ, g_inputs, 0, 1, &g_out);
    check_true("logeq ui def ok", g_out.ok);
    check_str("logeq ui def str", g_out.lines_left[0], "x = 100");

    /* 9. All 6 trig functions + double angle (including csc/sec/cot) */
    check_true("trig sin Q1", mth_solve_trig6(TRIG_SIN, 1, 0.8, &g_trig, g_err, sizeof(g_err)));
    check_near("trig cos", g_trig.vals[1], 0.6, 1e-9);
    check_near("trig cos2t", g_trig.cos_2t, -0.28, 1e-9);
    check_near("trig sin2t", g_trig.sin_2t, 0.96, 1e-9);

    check_true("trig csc Q3", mth_solve_trig6(TRIG_CSC, 3, -2.0, &g_trig, g_err, sizeof(g_err)));
    check_near("trig csc->sin", g_trig.vals[0], -0.5, 1e-9);
    check_near("trig csc->cos", g_trig.vals[1], -sqrt(0.75), 1e-9);

    check_true("trig sec Q4", mth_solve_trig6(TRIG_SEC, 4, 2.0, &g_trig, g_err, sizeof(g_err)));
    check_near("trig sec->cos", g_trig.vals[1], 0.5, 1e-9);
    check_near("trig sec->sin", g_trig.vals[0], -sqrt(0.75), 1e-9);

    check_true("trig cot Q3", mth_solve_trig6(TRIG_COT, 3, 1.0, &g_trig, g_err, sizeof(g_err)));
    check_near("trig cot->sin", g_trig.vals[0], -sqrt(0.5), 1e-9);
    check_near("trig cot->cos", g_trig.vals[1], -sqrt(0.5), 1e-9);

    /* 9b. Exact simplified fraction/radical formatter & S<->D toggle UI */
    mth_format_exact_trig(0.5, g_buf, sizeof(g_buf));              check_str("ex 1/2", g_buf, "1/2");
    mth_format_exact_trig(0.8, g_buf, sizeof(g_buf));              check_str("ex 4/5", g_buf, "4/5");
    mth_format_exact_trig(-0.28, g_buf, sizeof(g_buf));            check_str("ex -7/25", g_buf, "-7/25");
    mth_format_exact_trig(sqrt(3.0)/2.0, g_buf, sizeof(g_buf));    check_str("ex sqrt3/2", g_buf, "\xE2\x88\x9A" "3/2");
    mth_format_exact_trig(sqrt(3.0)/3.0, g_buf, sizeof(g_buf));    check_str("ex sqrt3/3", g_buf, "\xE2\x88\x9A" "3/3");
    mth_format_exact_trig(2.0*sqrt(3.0)/3.0, g_buf, sizeof(g_buf));check_str("ex 2sqrt3/3", g_buf, "2*\xE2\x88\x9A" "3/3");
    mth_format_exact_trig(sqrt(2.0)/2.0, g_buf, sizeof(g_buf));    check_str("ex sqrt2/2", g_buf, "\xE2\x88\x9A" "2/2");
    mth_format_exact_trig(-24.0/7.0, g_buf, sizeof(g_buf));        check_str("ex -24/7", g_buf, "-24/7");
    mth_format_exact_trig(2.0*sqrt(2.0)/3.0, g_buf, sizeof(g_buf));check_str("ex 2sqrt2/3", g_buf, "2*\xE2\x88\x9A" "2/3");

    clear_in(); set_in(0, "4/5");
    mth_solve_ui_lang(TOOL_TRIG6, g_inputs, TRIG_SIN, 1, 1, 0, &g_out);
    check_true("trig ui exact ok", g_out.ok && g_out.line_count == 6);
    check_str("trig ui exact sin",    g_out.lines_left[0],  "sin=4/5");
    check_str("trig ui exact cos2t",  g_out.lines_right[3], "cos2\xCE\xB8=-7/25");
    check_str("trig ui exact tan2t",  g_out.lines_left[4],  "tan2\xCE\xB8=-24/7");
    check_str("trig ui exact tanhf",  g_out.lines_right[4], "tan(\xCE\xB8/2)=1/2");
    check_str("trig ui exact sinhf",  g_out.lines_left[5],  "sin(\xCE\xB8/2)=\xE2\x88\x9A" "5/5");
    check_str("trig ui exact coshf",  g_out.lines_right[5], "cos(\xCE\xB8/2)=2*\xE2\x88\x9A" "5/5");
    mth_solve_ui_lang(TOOL_TRIG6, g_inputs, TRIG_SIN, 1, 0, 0, &g_out);
    check_str("trig ui dec tanhf",    g_out.lines_right[4], "tan(\xCE\xB8/2)=0.5");

    /* 10. Trigonometric equation solver: a * f(t) + b = c in [0, 360) */
    check_true("teq sin ok", mth_solve_trig_eq(TEQ_SIN, 2, -1, 0, &g_teq, g_err, sizeof(g_err)));
    check_true("teq sin cnt", g_teq.count == 2);
    check_near("teq sin t1", g_teq.sol[0], 30.0, 1e-6);
    check_near("teq sin t2", g_teq.sol[1], 150.0, 1e-6);

    check_true("teq cos ok", mth_solve_trig_eq(TEQ_COS, 2, 1, 0, &g_teq, g_err, sizeof(g_err)));
    check_true("teq cos cnt", g_teq.count == 2);
    check_near("teq cos t1", g_teq.sol[0], 120.0, 1e-6);
    check_near("teq cos t2", g_teq.sol[1], 240.0, 1e-6);

    check_true("teq tan ok", mth_solve_trig_eq(TEQ_TAN, 1, -1, 0, &g_teq, g_err, sizeof(g_err)));
    check_true("teq tan cnt", g_teq.count == 2);
    check_near("teq tan t1", g_teq.sol[0], 45.0, 1e-6);
    check_near("teq tan t2", g_teq.sol[1], 225.0, 1e-6);

    check_true("teq nosol", !mth_solve_trig_eq(TEQ_SIN, 1, 0, 2, &g_teq, g_err, sizeof(g_err)));
    check_str("teq nosol err", g_err, "لا يوجد حل");

    /* 11. Direct-input vertical parabola: (x - 4)^2 = 8(y + 3) -> A=-4, M=8, B=3 */
    check_true("parV dir ok", mth_solve_parabola_direct_v(-4, 8, 3, &g_par, g_err, sizeof(g_err)));
    check_near("parV h", g_par.h, 4.0, 1e-9);
    check_near("parV k", g_par.k, -3.0, 1e-9);
    check_near("parV c", g_par.c, 2.0, 1e-9);
    check_near("parV fy", g_par.fy, -1.0, 1e-9);
    check_near("parV dir", g_par.directrix, -5.0, 1e-9);
    check_true("parV up", g_par.dir_pos == 1);

    /* 12. Direct-input horizontal parabola: (y + 5)^2 = 24(x - 1) -> A=5, M=24, B=-1 */
    check_true("parH dir ok", mth_solve_parabola_direct_h(5, 24, -1, &g_par, g_err, sizeof(g_err)));
    check_near("parH h", g_par.h, 1.0, 1e-9);
    check_near("parH k", g_par.k, -5.0, 1e-9);
    check_near("parH c", g_par.c, 6.0, 1e-9);
    check_near("parH fx", g_par.fx, 7.0, 1e-9);
    check_near("parH dir", g_par.directrix, -5.0, 1e-9);
    check_true("parH right", g_par.dir_pos == 1);

    /* 13. Reverse parabola: Vertex & Focus -> exact clean equation */
    check_true("parRev V ok", mth_solve_parabola_rev(4, -3, 4, -1, &g_par, g_eq, sizeof(g_eq), g_err, sizeof(g_err)));
    check_str("parRev V eq", g_eq, "(x - 4)^2 = 8(y + 3)");
    check_near("parRev V dir", g_par.directrix, -5.0, 1e-9);
    check_true("parRev V up", !g_par.is_horiz && g_par.dir_pos == 1);

    check_true("parRev H ok", mth_solve_parabola_rev(1, -5, 7, -5, &g_par, g_eq, sizeof(g_eq), g_err, sizeof(g_err)));
    check_str("parRev H eq", g_eq, "(y + 5)^2 = 24(x - 1)");
    check_near("parRev H dir", g_par.directrix, -5.0, 1e-9);
    check_true("parRev H right", g_par.is_horiz && g_par.dir_pos == 1);

    check_true("parRev same pt", !mth_solve_parabola_rev(2, 2, 2, 2, &g_par, g_eq, sizeof(g_eq), g_err, sizeof(g_err)));
    check_true("parRev diag", !mth_solve_parabola_rev(0, 0, 1, 2, &g_par, g_eq, sizeof(g_eq), g_err, sizeof(g_err)));

    /* 14. Discontinuity check */
    {
        check_true("disc cont", mth_solve_disc(2, 3, -1, 1, 3, &g_dr, g_err, sizeof(g_err)));
        check_near("disc cont L1", g_dr.L1, 5.0, 1e-9);
        check_near("disc cont L2", g_dr.L2, 5.0, 1e-9);
        check_true("disc cont flag", g_dr.is_cont == 1);

        check_true("disc jump", mth_solve_disc(1, 2, 1, -1, 5, &g_dr, g_err, sizeof(g_err)));
        check_near("disc jump L1", g_dr.L1, 3.0, 1e-9);
        check_near("disc jump L2", g_dr.L2, 4.0, 1e-9);
        check_true("disc jump flag", g_dr.is_cont == 0);
    }

    /* 15. Even/Odd & y-intercept */
    {
        check_true("eo even", mth_solve_evenodd(0, 2, 0, -3, 0, 5, &g_eo, g_err, sizeof(g_err)));
        check_true("eo even flag", g_eo.sym_type == 1);
        check_near("eo even yint", g_eo.y_int, 5.0, 1e-9);

        check_true("eo odd", mth_solve_evenodd(1, 0, -2, 0, 4, 0, &g_eo, g_err, sizeof(g_err)));
        check_true("eo odd flag", g_eo.sym_type == 2);
        check_near("eo odd yint", g_eo.y_int, 0.0, 1e-9);

        check_true("eo neither", mth_solve_evenodd(0, 0, 1, 2, 0, -7, &g_eo, g_err, sizeof(g_err)));
        check_true("eo neither flag", g_eo.sym_type == 0);
        check_near("eo neither yint", g_eo.y_int, -7.0, 1e-9);

        check_true("eo zero", mth_solve_evenodd(0, 0, 0, 0, 0, 0, &g_eo, g_err, sizeof(g_err)));
        check_true("eo zero flag", g_eo.sym_type == 3);
    }

    /* 16. Inverse & Zero (a>0 and a<0) */
    {
        check_true("iz pos ok", mth_solve_inv_zero(2, -3, &g_iz, g_err, sizeof(g_err)));
        check_str("iz pos eq", g_iz.inv_eq, "f^-1(x) = (x + 3) / 2");
        check_str("iz pos zero", g_iz.zero_str, "x = 3/2 (1.5)");
        check_str("iz pos rat", g_iz.rat_dom, "R - {3/2}");
        check_str("iz pos root", g_iz.root_dom, "[3/2, \xE2\x88\x9E)");
        check_str("iz pos droot", g_iz.den_root_dom, "(3/2, \xE2\x88\x9E)");

        check_true("iz neg ok", mth_solve_inv_zero(-2, 6, &g_iz, g_err, sizeof(g_err)));
        check_str("iz neg eq", g_iz.inv_eq, "f^-1(x) = (x - 6) / (-2)");
        check_str("iz neg zero", g_iz.zero_str, "x = 3");
        check_str("iz neg rat", g_iz.rat_dom, "R - {3}");
        check_str("iz neg root", g_iz.root_dom, "(-\xE2\x88\x9E, 3]");
        check_str("iz neg droot", g_iz.den_root_dom, "(-\xE2\x88\x9E, 3)");

        check_true("iz a=0 guard", !mth_solve_inv_zero(0, 5, &g_iz, g_err, sizeof(g_err)));
    }

    /* 17. Eval, Mult & Comp: f(x)=x^2+2x+1, g(x)=3x-2, x0=2 */
    {
        check_true("comp ok", mth_solve_comp(1, 2, 1, 3, -2, 2, &g_cr, g_err, sizeof(g_err)));
        check_near("comp fx0",     g_cr.fx0,     9.0,  1e-9);
        check_near("comp gx0",     g_cr.gx0,     4.0,  1e-9);
        check_near("comp prod_x0", g_cr.prod_x0, 36.0, 1e-9);
        check_near("comp fgx0",    g_cr.fgx0,    25.0, 1e-9);
        check_near("comp gfx0",    g_cr.gfx0,    25.0, 1e-9);
        check_str("comp fg", g_cr.fg_str, "3x^3 + 4x^2 - x - 2");
        check_str("comp gf", g_cr.gf_str, "3x^2 + 6x + 1");
    }

    /* 18. New F4 modes verification */
    {
        /* #4 modes 11, 12, 14 */
        check_true("int11+", mth_solve_interval_all(11, 1, -3, g_f_int, 80, g_f_ineq, 80, g_f_set, 80, g_err, sizeof(g_err)));
        check_str("int11+ str", g_f_int, "(3, \xE2\x88\x9E)");
        check_str("int11+ ineq", g_f_ineq, "x > 3");
        check_true("int12", mth_solve_interval_all(12, 2, -6, g_f_int, 80, g_f_ineq, 80, g_f_set, 80, g_err, sizeof(g_err)));
        check_str("int12 str", g_f_int, "R - {3}");
        check_true("int14", mth_solve_interval_all(14, 0, 0, g_f_int, 80, g_f_ineq, 80, g_f_set, 80, g_err, sizeof(g_err)));
        check_str("int14 str", g_f_int, "(-\xE2\x88\x9E, \xE2\x88\x9E)");

        /* #4 mode 13: rational quadratic 1/(x^2 - 4) */
        clear_in(); set_in(0, "1"); set_in(1, "0"); set_in(2, "-4");
        mth_solve_ui_lang(TOOL_INTERVAL, g_inputs, 13, 1, 0, 1, &g_out);
        check_true("int13 ok", g_out.ok);
        check_str("int13 dom", g_out.lines_left[0], "R - {-2, 2}");
        check_arabic_safe("int13 ar", g_out.lines_right[0]);

        /* #8 modes 1 & 2 (eval & change of base) */
        clear_in(); set_in(0, "2"); set_in(1, "8");
        mth_solve_ui_lang(TOOL_LOG_EQ, g_inputs, 1, 1, 0, 1, &g_out);
        check_true("log8 m1 ok", g_out.ok);
        check_str("log8 m1 val", g_out.lines_left[0], "y = 3");
        check_arabic_safe("log8 m1 ar", g_out.lines_right[0]);
        clear_in(); set_in(0, "6"); set_in(1, "8");
        mth_solve_ui_lang(TOOL_LOG_EQ, g_inputs, 2, 1, 0, 1, &g_out);
        check_true("log8 m2 ok", g_out.ok && g_out.line_count == 3);
        check_str("log8 m2 val", g_out.lines_left[2], "y = 1.16056");

        /* #11/#12 standard parabola (h, k, 4c) */
        check_true("parV std", mth_solve_parabola_std_v(4, -3, 8, &g_par, g_err, sizeof(g_err)));
        check_near("parV std fy", g_par.fy, -1.0, 1e-9);
        check_true("parH std", mth_solve_parabola_std_h(1, -5, 24, &g_par, g_err, sizeof(g_err)));
        check_near("parH std fx", g_par.fx, 7.0, 1e-9);

        /* #14 rational discontinuity (removable 0/0, infinite c/0, continuous) */
        check_true("disc rat hole", mth_solve_disc_rat(2, 1, 0, -4, 1, -2, &g_drr, g_err, sizeof(g_err)));
        check_true("disc rat hole type", g_drr.type == 1 && g_drr.has_limit);
        check_near("disc rat hole lim", g_drr.limit_val, 4.0, 1e-9);
        check_true("disc rat inf", mth_solve_disc_rat(2, 0, 1, 1, 1, -2, &g_drr, g_err, sizeof(g_err)));
        check_true("disc rat inf type", g_drr.type == 2 && !g_drr.has_limit);
        check_true("disc rat cont", mth_solve_disc_rat(1, 1, 0, -4, 1, -2, &g_drr, g_err, sizeof(g_err)));
        check_true("disc rat cont type", g_drr.type == 0);

        /* #16 rational & root inverses */
        check_true("inv rat ok", mth_solve_inv_rat(2, 1, 1, -3, &g_ir, g_err, sizeof(g_err)));
        check_str("inv rat eq", g_ir.inv_eq, "(3x + 1)/(x - 2)");
        check_str("inv rat dom", g_ir.dom_str, "R - {3}");
        check_str("inv rat rng", g_ir.rng_str, "R - {2}");
        check_str("inv rat zero", g_ir.zero_str, "x = -1/2");

        check_true("inv root ok", mth_solve_inv_root(1, -2, 3, &g_irt, g_err, sizeof(g_err)));
        check_str("inv root eq", g_irt.inv_eq, "(x - 3)^2 + 2");
        check_str("inv root cond", g_irt.cond_str, "x >= 3");
        check_str("inv root dom", g_irt.dom_str, "[2, \xE2\x88\x9E)");
        check_str("inv root zero", g_irt.zero_str, "None");
    }

    /* 19. Pure-LTR direction checks: negative fraction, interval, inequality, coords */
    {
        mth_format_exact_trig(-0.75, g_buf, sizeof(g_buf));
        check_str("ltr neg frac", g_buf, "-3/4");
        check_true("ltr intv", mth_solve_interval_all(7, -3, 5, g_f_int, 80, g_f_ineq, 80, g_f_set, 80, g_err, sizeof(g_err)));
        check_str("ltr intv str", g_f_int, "[-3, 5)");
        check_true("ltr ineq", mth_solve_interval_all(2, -2, 0, g_f_int, 80, g_f_ineq, 80, g_f_set, 80, g_err, sizeof(g_err)));
        check_str("ltr ineq str", g_f_ineq, "x > -2");
        clear_in(); set_in(0, "-2"); set_in(1, "5"); set_in(2, "8");
        mth_solve_ui_lang(TOOL_PARAB_V, g_inputs, 0, 1, 0, 1, &g_out);
        check_str("ltr coord str", g_out.lines_left[1], "V=(-2, 5)");
        for (int i = 0; i < g_out.line_count; i++) {
            check_arabic_safe("parab ar safe", g_out.lines_right[i]);
        }
    }

    /* 20. #9 Sign-vs-quadrant mismatch detection (cos = -5/13, sin, tan, sec, csc) */
    {
        check_true("sign cos- Q1 bad",  !mth_trig6_sign_ok(TRIG_COS, 1, -5.0 / 13.0));
        check_true("sign cos- Q2 ok",    mth_trig6_sign_ok(TRIG_COS, 2, -5.0 / 13.0));
        check_true("sign cos- Q3 ok",    mth_trig6_sign_ok(TRIG_COS, 3, -5.0 / 13.0));
        check_true("sign cos- Q4 bad",  !mth_trig6_sign_ok(TRIG_COS, 4, -5.0 / 13.0));

        check_true("sign sin- Q1 bad",  !mth_trig6_sign_ok(TRIG_SIN, 1, -0.6));
        check_true("sign sin- Q2 bad",  !mth_trig6_sign_ok(TRIG_SIN, 2, -0.6));
        check_true("sign sin- Q3 ok",    mth_trig6_sign_ok(TRIG_SIN, 3, -0.6));
        check_true("sign sin- Q4 ok",    mth_trig6_sign_ok(TRIG_SIN, 4, -0.6));

        check_true("sign tan- Q1 bad",  !mth_trig6_sign_ok(TRIG_TAN, 1, -1.0));
        check_true("sign tan- Q2 ok",    mth_trig6_sign_ok(TRIG_TAN, 2, -1.0));
        check_true("sign tan- Q3 bad",  !mth_trig6_sign_ok(TRIG_TAN, 3, -1.0));
        check_true("sign tan- Q4 ok",    mth_trig6_sign_ok(TRIG_TAN, 4, -1.0));

        check_true("sign sec- Q1 bad",  !mth_trig6_sign_ok(TRIG_SEC, 1, -2.0));
        check_true("sign sec- Q2 ok",    mth_trig6_sign_ok(TRIG_SEC, 2, -2.0));
        check_true("sign csc- Q2 bad",  !mth_trig6_sign_ok(TRIG_CSC, 2, -2.0));
        check_true("sign csc- Q4 ok",    mth_trig6_sign_ok(TRIG_CSC, 4, -2.0));

        clear_in(); set_in(0, "-5/13");
        mth_solve_ui_lang(TOOL_TRIG6, g_inputs, TRIG_COS, 1, 1, 0, &g_out);
        check_true("ui cos- Q1 err", !g_out.ok);
        check_str("ui cos- Q1 en", g_out.err_ar, "Sign mismatch with quadrant!");
        mth_solve_ui_lang(TOOL_TRIG6, g_inputs, TRIG_COS, 4, 1, 1, &g_out);
        check_true("ui cos- Q4 err", !g_out.ok);
        check_str("ui cos- Q4 ar", g_out.err_ar, "إشارة القيمة لا تطابق الربع المختار");
        check_arabic_safe("ui cos- Q4 ar safe", g_out.err_ar);

        mth_solve_ui_lang(TOOL_TRIG6, g_inputs, TRIG_COS, 2, 1, 0, &g_out);
        check_true("ui cos- Q2 ok", g_out.ok);
        check_str("ui cos- Q2 sin", g_out.lines_left[0], "sin=12/13");
        check_str("ui cos- Q2 cos", g_out.lines_left[1], "cos=-5/13");
        check_str("ui cos- Q2 tan", g_out.lines_left[2], "tan=-12/5");

        mth_solve_ui_lang(TOOL_TRIG6, g_inputs, TRIG_COS, 3, 1, 0, &g_out);
        check_true("ui cos- Q3 ok", g_out.ok);
        check_str("ui cos- Q3 sin", g_out.lines_left[0], "sin=-12/13");
        check_str("ui cos- Q3 tan", g_out.lines_left[2], "tan=12/5");
    }

    /* 21. Active-field Gold highlight echo lines (#12, #11, #1 M2, #14) */
    {
        clear_in(); set_in(0, "-2"); set_in(1, "3"); set_in(2, "-12");
        mth_build_echo(TOOL_PARAB_H, g_inputs, 0, 1, g_buf, sizeof(g_buf));
        check_str("echo #12 plain", g_buf, "(y-3)^2 = -12(x+2)");
        check_true("echo #12 no hl", strchr(g_buf, '\x01') == NULL && strchr(g_buf, '\x02') == NULL);
        mth_build_echo_hl(TOOL_PARAB_H, g_inputs, 0, 1, 0, g_buf, sizeof(g_buf));
        check_str("echo #12 hl h",  g_buf, "(y-3)^2 = -12\x01(x+2)\x02");
        mth_build_echo_hl(TOOL_PARAB_H, g_inputs, 0, 1, 1, g_buf, sizeof(g_buf));
        check_str("echo #12 hl k",  g_buf, "\x01(y-3)\x02^2 = -12(x+2)");
        mth_build_echo_hl(TOOL_PARAB_H, g_inputs, 0, 1, 2, g_buf, sizeof(g_buf));
        check_str("echo #12 hl 4c", g_buf, "(y-3)^2 = \x01-12\x02(x+2)");

        clear_in(); set_in(0, "4"); set_in(1, "-3"); set_in(2, "8");
        mth_build_echo_hl(TOOL_PARAB_V, g_inputs, 0, 1, 0, g_buf, sizeof(g_buf));
        check_str("echo #11 hl h",  g_buf, "\x01(x-4)\x02^2 = 8(y+3)");
        mth_build_echo_hl(TOOL_PARAB_V, g_inputs, 0, 1, 1, g_buf, sizeof(g_buf));
        check_str("echo #11 hl k",  g_buf, "(x-4)^2 = 8\x01(y+3)\x02");
        mth_build_echo_hl(TOOL_PARAB_V, g_inputs, 0, 1, 2, g_buf, sizeof(g_buf));
        check_str("echo #11 hl 4c", g_buf, "(x-4)^2 = \x01" "8\x02(y+3)");

        clear_in(); set_in(0, "0"); set_in(1, "3"); set_in(2, "-8"); set_in(3, "2");
        set_in(4, "4"); set_in(5, "8");
        mth_build_echo_hl(TOOL_SECANT, g_inputs, 1, 1, 2, g_buf, sizeof(g_buf));
        check_str("echo #1 m2 hl c",  g_buf, "0x^3+3x^2\x01" "-8x\x02+2 on [4,8]");
        mth_build_echo_hl(TOOL_SECANT, g_inputs, 1, 1, 4, g_buf, sizeof(g_buf));
        check_str("echo #1 m2 hl x1", g_buf, "0x^3+3x^2-8x+2 on [\x01" "4\x02,8]");

        clear_in(); set_in(0, "2"); set_in(1, "3"); set_in(2, "-1"); set_in(3, "1"); set_in(4, "3");
        mth_build_echo_hl(TOOL_DISC, g_inputs, 0, 1, 0, g_buf, sizeof(g_buf));
        check_str("echo #14 hl x0", g_buf, "\x01x0=2\x02  P1=3x-1  P2=1x+3");
        mth_build_echo_hl(TOOL_DISC, g_inputs, 0, 1, 2, g_buf, sizeof(g_buf));
        check_str("echo #14 hl b1", g_buf, "x0=2  P1=3x\x01-1\x02  P2=1x+3");
    }

    /* 22. Top Ex: banner active-field segment highlights (#5, #11, #12, #1..#17) */
    {
        /* #5 Compound Interest */
        check_str("ex #5 P", mth_get_example_hl(TOOL_COMPOUND, 0, 0),
                  "Ex: " "\x01" "P=100000" "\x02" ", r=12%, n=24, t=5");
        check_str("ex #5 r", mth_get_example_hl(TOOL_COMPOUND, 0, 1),
                  "Ex: P=100000, " "\x01" "r=12%" "\x02" ", n=24, t=5");
        check_str("ex #5 n", mth_get_example_hl(TOOL_COMPOUND, 0, 2),
                  "Ex: P=100000, r=12%, " "\x01" "n=24" "\x02" ", t=5");
        check_str("ex #5 t", mth_get_example_hl(TOOL_COMPOUND, 0, 3),
                  "Ex: P=100000, r=12%, n=24, " "\x01" "t=5" "\x02");

        /* #11 Vertical Parabola (Standard h, k, 4c) */
        check_str("ex #11 h", mth_get_example_hl(TOOL_PARAB_V, 0, 0),
                  "Ex: " "\x01" "(x-4)" "\x02" "^2=8(y+3) -> " "\x01" "h=4" "\x02" ", k=-3, 4c=8");
        check_str("ex #11 k", mth_get_example_hl(TOOL_PARAB_V, 0, 1),
                  "Ex: (x-4)^2=8" "\x01" "(y+3)" "\x02" " -> h=4, " "\x01" "k=-3" "\x02" ", 4c=8");
        check_str("ex #11 4c", mth_get_example_hl(TOOL_PARAB_V, 0, 2),
                  "Ex: (x-4)^2=" "\x01" "8" "\x02" "(y+3) -> h=4, k=-3, " "\x01" "4c=8" "\x02");

        /* #12 Horizontal Parabola (Standard h, k, 4c) */
        check_str("ex #12 h", mth_get_example_hl(TOOL_PARAB_H, 0, 0),
                  "Ex: (y+5)^2=24" "\x01" "(x-1)" "\x02" " -> " "\x01" "h=1" "\x02" ", k=-5, 4c=24");
        check_str("ex #12 k", mth_get_example_hl(TOOL_PARAB_H, 0, 1),
                  "Ex: " "\x01" "(y+5)" "\x02" "^2=24(x-1) -> h=1, " "\x01" "k=-5" "\x02" ", 4c=24");
        check_str("ex #12 4c", mth_get_example_hl(TOOL_PARAB_H, 0, 2),
                  "Ex: (y+5)^2=" "\x01" "24" "\x02" "(x-1) -> h=1, k=-5, " "\x01" "4c=24" "\x02");

        /* Verify stripping \x01/\x02 from mth_get_example_hl matches mth_get_example across all 17 tools */
        for (int tid = 0; tid < MTH_TOOL_COUNT; tid++) {
            const MathToolDef *td = mth_get_tool(tid);
            const char *plain = mth_get_example(tid, (tid == TOOL_INTERVAL) ? 1 : 0);
            check_true("ex plain no markers", strchr(plain, '\x01') == NULL && strchr(plain, '\x02') == NULL);
            for (int v_i = 0; v_i < td->var_count; v_i++) {
                const char *hl_s = mth_get_example_hl(tid, (tid == TOOL_INTERVAL) ? 1 : 0, v_i);
                int k = 0;
                for (int p = 0; hl_s[p] && k < (int)sizeof(g_buf) - 1; p++) {
                    if (hl_s[p] != '\x01' && hl_s[p] != '\x02') g_buf[k++] = hl_s[p];
                }
                g_buf[k] = '\0';
                check_str("ex hl stripped == plain", g_buf, plain);
            }
        }
    }

    /* 23. Universal-Exponent & New F4 Modes (#1 M2/M3/M4, #2 M1, #5, #13 M1/M2, #15 M1, #16 M3, #17 M1/M2) */
    {
        /* #1 Mode 2 (POW): x^4 - 2x^2 on [1, 3] -> f(1)=-1, f(3)=63, m=32 */
        check_true("sec pow ok", mth_solve_secant_pow(1, 4, -2, 2, 0, 1, 3, &g_fx1, &g_fx2, &g_ms, g_err, sizeof(g_err)));
        check_near("sec pow fx1", g_fx1, -1.0, 1e-9);
        check_near("sec pow fx2", g_fx2, 63.0, 1e-9);
        check_near("sec pow m",   g_ms,  32.0, 1e-9);

        clear_in(); set_in(0, "1"); set_in(1, "4"); set_in(2, "-2"); set_in(3, "2"); set_in(4, "0"); set_in(5, "1"); set_in(6, "3");
        mth_solve_ui_lang(TOOL_SECANT, g_inputs, 2, 1, 0, 1, &g_out);
        check_true("sec pow ui ok", g_out.ok && g_out.line_count == 3);
        check_str("sec pow ui fx1", g_out.lines_left[0], "f(x1) = -1");
        check_str("sec pow ui fx2", g_out.lines_left[1], "f(x2) = 63");
        check_str("sec pow ui m",   g_out.lines_left[2], "m = 32");

        /* #1 Mode 3 (ROOT): sqrt(x+1) on [3, 8] -> f(3)=2, f(8)=3, m=0.2 */
        check_true("sec root ok", mth_solve_secant_root(1, 1, 1, 0, 3, 8, &g_fx1, &g_fx2, &g_ms, g_err, sizeof(g_err)));
        check_near("sec root fx1", g_fx1, 2.0, 1e-9);
        check_near("sec root fx2", g_fx2, 3.0, 1e-9);
        check_near("sec root m",   g_ms,  0.2, 1e-9);
        check_true("sec root neg", !mth_solve_secant_root(1, 1, 1, 0, -5, 3, &g_fx1, &g_fx2, &g_ms, g_err, sizeof(g_err)));
        check_arabic_safe("sec root neg err", g_err);

        /* #1 Mode 4 (FRAC): 6/(x+1) on [1, 2] -> f(1)=3, f(2)=2, m=-1 */
        check_true("sec frac ok", mth_solve_secant_frac(6, 1, 1, 1, 2, &g_fx1, &g_fx2, &g_ms, g_err, sizeof(g_err)));
        check_near("sec frac fx1", g_fx1,  3.0, 1e-9);
        check_near("sec frac fx2", g_fx2,  2.0, 1e-9);
        check_near("sec frac m",   g_ms,  -1.0, 1e-9);
        check_true("sec frac div0", !mth_solve_secant_frac(6, 1, 1, -1, 2, &g_fx1, &g_fx2, &g_ms, g_err, sizeof(g_err)));
        check_arabic_safe("sec frac div0 err", g_err);

        /* #2 Mode 1 (POW): x^4 - 2x^2 on [1, 3] */
        check_true("poly pow ok", mth_solve_pow_poly(1, 4, -2, 2, 0, 1, 0, 1, 1, 1, 3, &g_poly, &g_yint_def, g_err, sizeof(g_err)));
        check_near("poly pow fx1", g_poly.fx1, -1.0, 1e-9);
        check_near("poly pow fx2", g_poly.fx2, 63.0, 1e-9);
        check_near("poly pow m",   g_poly.m_sec, 32.0, 1e-9);
        check_true("poly pow even", g_poly.sym_type == 1 && g_yint_def == 1);

        /* #15 Mode 1 (POW): x^4 - 3x^2 + 5 -> Even; x^5 - 2x^3 -> Odd; x^6 + x^3 -> Neither */
        check_true("eo pow even ok", mth_solve_pow_poly(1, 4, -3, 2, 0, 1, 5, 0, 0, 0, 0, &g_poly, &g_yint_def, g_err, sizeof(g_err)));
        check_true("eo pow even", g_poly.sym_type == 1 && g_yint_def == 1);
        check_near("eo pow even yint", g_poly.y_int, 5.0, 1e-9);

        check_true("eo pow odd ok", mth_solve_pow_poly(1, 5, -2, 3, 0, 1, 0, 0, 0, 0, 0, &g_poly, &g_yint_def, g_err, sizeof(g_err)));
        check_true("eo pow odd", g_poly.sym_type == 2 && g_yint_def == 1);
        check_near("eo pow odd yint", g_poly.y_int, 0.0, 1e-9);

        check_true("eo pow neither ok", mth_solve_pow_poly(1, 6, 1, 3, 0, 1, 0, 0, 0, 0, 0, &g_poly, &g_yint_def, g_err, sizeof(g_err)));
        check_true("eo pow neither", g_poly.sym_type == 0);

        /* #5 Compound Interest: P=5000, r=12, n=12, t=2 -> A=6348.67, I=1348.67 + % echo + AR labels */
        clear_in(); set_in(0, "5000"); set_in(1, "12"); set_in(2, "12"); set_in(3, "2");
        mth_solve_ui_lang(TOOL_COMPOUND, g_inputs, 0, 1, 0, 1, &g_out);
        check_true("ci5 ok", g_out.ok && g_out.line_count == 2);
        check_str("ci5 A", g_out.lines_left[0], "A = 6348.67");
        check_str("ci5 I", g_out.lines_left[1], "I = 1348.67");
        check_str("ci5 ar0", g_out.lines_right[0], "المبلغ الكلي");
        check_str("ci5 ar1", g_out.lines_right[1], "صافي الربح");
        check_arabic_safe("ci5 ar0 safe", g_out.lines_right[0]);
        check_arabic_safe("ci5 ar1 safe", g_out.lines_right[1]);
        mth_build_echo(TOOL_COMPOUND, g_inputs, 0, 1, g_buf, sizeof(g_buf));
        check_true("ci5 echo pct", strstr(g_buf, "r=12%") != NULL);
        set_in(1, "0.12");
        mth_build_echo(TOOL_COMPOUND, g_inputs, 0, 1, g_buf, sizeof(g_buf));
        check_true("ci5 echo dec no pct", strstr(g_buf, "r=0.12") != NULL && strchr(g_buf, '%') == NULL);

        /* #13 Mode 2 (V + Directrix x=-5): V=(1,-5), x=-5 -> c=6, 4c=24, F=(7,-5) */
        check_true("par vdx ok", mth_solve_parabola_vdir(1, -5, -5, 1, &g_par, g_eq, sizeof(g_eq), g_err, sizeof(g_err)));
        check_near("par vdx c", g_par.c, 6.0, 1e-9);
        check_near("par vdx 4c", 4.0 * g_par.c, 24.0, 1e-9);
        check_near("par vdx fx", g_par.fx, 7.0, 1e-9);
        check_near("par vdx fy", g_par.fy, -5.0, 1e-9);
        check_str("par vdx eq", g_eq, "(y + 5)^2 = 24(x - 1)");
        check_true("par vdx right", g_par.is_horiz && g_par.dir_pos == 1);

        /* #13 Mode 1 (V + Directrix y=-5): V=(4,-3), y=-5 -> c=2, 4c=8, F=(4,-1) */
        check_true("par vdy ok", mth_solve_parabola_vdir(4, -3, -5, 0, &g_par, g_eq, sizeof(g_eq), g_err, sizeof(g_err)));
        check_near("par vdy c", g_par.c, 2.0, 1e-9);
        check_near("par vdy fy", g_par.fy, -1.0, 1e-9);
        check_str("par vdy eq", g_eq, "(x - 4)^2 = 8(y + 3)");
        check_true("par vdy on dir", !mth_solve_parabola_vdir(1, -5, -5, 0, &g_par, g_eq, sizeof(g_eq), g_err, sizeof(g_err)));

        /* #16 Mode 3 (POW): x^3 - 2, 2x^3 - 16, x^2 - 9 */
        check_true("inv pow cbrt ok", mth_solve_inv_pow(1, 3, -2, &g_ip, g_err, sizeof(g_err)));
        check_str("inv pow cbrt eq", g_ip.inv_eq, "f^-1(x) = \xC2\xB3\xE2\x88\x9A(x + 2)");
        check_str("inv pow cbrt z",  g_ip.zero_str, "x = 1.25992");
        check_true("inv pow 2x3-16 ok", mth_solve_inv_pow(2, 3, -16, &g_ip, g_err, sizeof(g_err)));
        check_str("inv pow 2x3-16 z", g_ip.zero_str, "x = 2");
        check_true("inv pow x2-9 ok", mth_solve_inv_pow(1, 2, -9, &g_ip, g_err, sizeof(g_err)));
        check_str("inv pow x2-9 z", g_ip.zero_str, "x = +/- 3");
        check_true("inv pow x2-9 even", g_ip.is_even_pow == 1);

        /* #17 Mode 1 (L,Q): f(x)=2x-3, g(x)=x^2+1, c=2 -> [gof](2)=2, [fog](2)=7 */
        check_true("comp lq ok", mth_solve_comp_lq(2, -3, 1, 0, 1, 2, &g_cr, g_err, sizeof(g_err)));
        check_near("comp lq fx0",  g_cr.fx0,     1.0, 1e-9);
        check_near("comp lq gx0",  g_cr.gx0,     5.0, 1e-9);
        check_near("comp lq prod", g_cr.prod_x0, 5.0, 1e-9);
        check_near("comp lq fgx0", g_cr.fgx0,    7.0, 1e-9);
        check_near("comp lq gfx0", g_cr.gfx0,    2.0, 1e-9);

        /* #17 Mode 2 (P,L): f(x)=x^3+1, g(x)=2x-1, c=2 -> [fog](2)=28, [gof](2)=17 */
        check_true("comp pl ok", mth_solve_comp_pl(1, 3, 1, 2, -1, 2, &g_cr, g_err, sizeof(g_err)));
        check_near("comp pl fx0",  g_cr.fx0,     9.0, 1e-9);
        check_near("comp pl gx0",  g_cr.gx0,     3.0, 1e-9);
        check_near("comp pl prod", g_cr.prod_x0, 27.0, 1e-9);
        check_near("comp pl fgx0", g_cr.fgx0,    28.0, 1e-9);
        check_near("comp pl gfx0", g_cr.gfx0,    17.0, 1e-9);

        /* BiDi safety on all new mode descriptions (EN non-empty, AR pure Arabic) */
        for (int m = 0; m < 5; m++) {
            int vc = (m == 0) ? 4 : ((m == 1) ? 6 : ((m == 2) ? 7 : ((m == 3) ? 6 : 5)));
            for (int v_i = 0; v_i < vc; v_i++) {
                check_arabic_safe("sec mode ar desc", mth_get_var_desc(TOOL_SECANT, m, v_i, 1));
                check_true("sec mode en desc", mth_get_var_desc(TOOL_SECANT, m, v_i, 0)[0] != '\0');
            }
        }
        for (int v_i = 0; v_i < 9; v_i++) check_arabic_safe("poly pow ar desc", mth_get_var_desc(TOOL_POLY, 1, v_i, 1));
        for (int v_i = 0; v_i < 7; v_i++) check_arabic_safe("eo pow ar desc", mth_get_var_desc(TOOL_EVENODD, 1, v_i, 1));
        for (int m = 1; m <= 2; m++) {
            for (int v_i = 0; v_i < 3; v_i++) check_arabic_safe("parab vdir ar desc", mth_get_var_desc(TOOL_PARAB_REV, m, v_i, 1));
        }
        for (int v_i = 0; v_i < 3; v_i++) check_arabic_safe("inv pow ar desc", mth_get_var_desc(TOOL_INV_ZERO, 3, v_i, 1));
        for (int m = 1; m <= 2; m++) {
            for (int v_i = 0; v_i < 6; v_i++) check_arabic_safe("comp mode ar desc", mth_get_var_desc(TOOL_COMP, m, v_i, 1));
        }

        /* Stripped-text parity for all new mode Ex: highlight strings */
        static const int new_modes[][3] = {
            { TOOL_SECANT, 2, 7 }, { TOOL_SECANT, 3, 6 }, { TOOL_SECANT, 4, 5 },
            { TOOL_POLY, 1, 9 }, { TOOL_EVENODD, 1, 7 },
            { TOOL_PARAB_REV, 1, 3 }, { TOOL_PARAB_REV, 2, 3 },
            { TOOL_INV_ZERO, 3, 3 }, { TOOL_COMP, 1, 6 }, { TOOL_COMP, 2, 6 },
            { TOOL_LOG_EQ, 3, 4 }, { TOOL_TRIG6, TRIG_ANG, 1 }, { TOOL_TRIG_EQ, 3, 3 },
            { TOOL_PARAB_V, 2, 3 }, { TOOL_PARAB_H, 2, 3 }, { TOOL_DISC, 2, 7 }
        };
        for (int r = 0; r < 16; r++) {
            int tid = new_modes[r][0], ms = new_modes[r][1], vc = new_modes[r][2];
            const char *plain = mth_get_example(tid, ms);
            for (int v_i = 0; v_i < vc; v_i++) {
                const char *hl_s = mth_get_example_hl(tid, ms, v_i);
                int k = 0;
                for (int p = 0; hl_s[p] && k < (int)sizeof(g_buf) - 1; p++) {
                    if (hl_s[p] != '\x01' && hl_s[p] != '\x02') g_buf[k++] = hl_s[p];
                }
                g_buf[k] = '\0';
                check_str("new mode ex hl == plain", g_buf, plain);
            }
        }
    }

    /* 24. Final Build Tests: Half-Angle, Exact 15-deg ANG, Quad Trig Eq, Gen Parabola, 2LOG, RAT2, EN errors */
    {
        /* 24a. #9 Half-Angle Q3 (cos = -3/5 in 180<theta<270 => theta/2 in Q2: sin>0, cos<0, tan<0) */
        check_true("half Q3 ok", mth_solve_trig6(TRIG_COS, 3, -0.6, &g_trig, g_err, sizeof(g_err)));
        check_near("half Q3 sin", g_trig.sin_half, 2.0 * sqrt(5.0) / 5.0, 1e-9);
        check_near("half Q3 cos", g_trig.cos_half, -sqrt(5.0) / 5.0, 1e-9);
        check_near("half Q3 tan", g_trig.tan_half, -2.0, 1e-9);
        clear_in(); set_in(0, "-3/5");
        mth_solve_ui_lang(TOOL_TRIG6, g_inputs, TRIG_COS, 3, 1, 0, &g_out);
        check_true("half Q3 ui ok", g_out.ok && g_out.line_count == 6);
        check_str("half Q3 ui sin", g_out.lines_left[5],  "sin(\xCE\xB8/2)=2*\xE2\x88\x9A" "5/5");
        check_str("half Q3 ui cos", g_out.lines_right[5], "cos(\xCE\xB8/2)=-\xE2\x88\x9A" "5/5");
        check_str("half Q3 ui tan", g_out.lines_right[4], "tan(\xCE\xB8/2)=-2");

        /* 24b. #9 Exact 15-degree multiple angle mode (ANG) */
        check_true("ang 105 ok", mth_solve_trig_angle(105.0, &g_tang, g_err, sizeof(g_err)));
        check_true("ang 105 meta", g_tang.is_exact_15 == 1 && g_tang.quad == 2 && g_tang.ref_deg == 75);
        check_str("ang 105 sin", g_tang.exact_str[0], "(\xE2\x88\x9A" "6+\xE2\x88\x9A" "2)/4");
        check_str("ang 105 cos", g_tang.exact_str[1], "(\xE2\x88\x9A" "2-\xE2\x88\x9A" "6)/4");
        check_str("ang 105 tan", g_tang.exact_str[2], "-2-\xE2\x88\x9A" "3");
        check_str("ang 105 cot", g_tang.exact_str[5], "\xE2\x88\x9A" "3-2");
        check_near("ang 105 sin val", g_tang.vals[0], (sqrt(6.0) + sqrt(2.0)) / 4.0, 1e-9);
        check_near("ang 105 cos val", g_tang.vals[1], (sqrt(2.0) - sqrt(6.0)) / 4.0, 1e-9);

        check_true("ang 15 ok", mth_solve_trig_angle(15.0, &g_tang, g_err, sizeof(g_err)));
        check_str("ang 15 sin", g_tang.exact_str[0], "(\xE2\x88\x9A" "6-\xE2\x88\x9A" "2)/4");
        check_str("ang 15 tan", g_tang.exact_str[2], "2-\xE2\x88\x9A" "3");

        check_true("ang -15 ok", mth_solve_trig_angle(-15.0, &g_tang, g_err, sizeof(g_err)));
        check_near("ang -15 norm", g_tang.deg_norm, 345.0, 1e-9);
        check_str("ang -15 sin", g_tang.exact_str[0], "(\xE2\x88\x9A" "2-\xE2\x88\x9A" "6)/4");
        check_str("ang -15 cos", g_tang.exact_str[1], "(\xE2\x88\x9A" "6+\xE2\x88\x9A" "2)/4");
        check_str("ang -15 tan", g_tang.exact_str[2], "\xE2\x88\x9A" "3-2");

        check_true("ang 180 ok", mth_solve_trig_angle(180.0, &g_tang, g_err, sizeof(g_err)));
        check_true("ang 180 axis", g_tang.is_exact_15 == 1 && g_tang.quad == 0);
        check_str("ang 180 sin", g_tang.exact_str[0], "0");
        check_str("ang 180 cos", g_tang.exact_str[1], "-1");
        check_true("ang 180 csc undef", !g_tang.defined[3]);

        check_true("ang 37 ok", mth_solve_trig_angle(37.0, &g_tang, g_err, sizeof(g_err)));
        check_true("ang 37 non15", g_tang.is_exact_15 == 0 && g_tang.quad == 1);
        check_near("ang 37 sin", g_tang.vals[0], sin(37.0 * MTH_PI / 180.0), 1e-9);

        clear_in(); set_in(0, "105");
        mth_solve_ui_lang(TOOL_TRIG6, g_inputs, TRIG_ANG, 1, 1, 0, &g_out);
        check_true("ang ui exact ok", g_out.ok && g_out.line_count == 4);
        check_str("ang ui exact sin", g_out.lines_left[0], "sin=(\xE2\x88\x9A" "6+\xE2\x88\x9A" "2)/4");
        check_str("ang ui exact tag", g_out.lines_right[3], "S<->D: Exact");

        /* 24c. #10 Quadratic trig equations + theta/degree symbols */
        check_true("teqq sin 3 ok", mth_solve_trig_eq_quad(TEQ_SIN, 2, -1, -1, &g_teqq, g_err, sizeof(g_err)));
        check_true("teqq sin 3 cnt", g_teqq.count == 3);
        check_near("teqq sin r0", g_teqq.sol[0], 90.0, 1e-6);
        check_near("teqq sin r1", g_teqq.sol[1], 210.0, 1e-6);
        check_near("teqq sin r2", g_teqq.sol[2], 330.0, 1e-6);

        check_true("teqq cos 4 ok", mth_solve_trig_eq_quad(TEQ_COS, 2, 0, -1, &g_teqq, g_err, sizeof(g_err)));
        check_true("teqq cos 4 cnt", g_teqq.count == 4);
        check_near("teqq cos r0", g_teqq.sol[0], 45.0, 1e-6);
        check_near("teqq cos r3", g_teqq.sol[3], 315.0, 1e-6);

        check_true("teqq sin 1 ok", mth_solve_trig_eq_quad(TEQ_SIN, 1, -3, 2, &g_teqq, g_err, sizeof(g_err)));
        check_true("teqq sin 1 cnt", g_teqq.count == 1);
        check_near("teqq sin 1 r0", g_teqq.sol[0], 90.0, 1e-6);

        check_true("teqq nosol", !mth_solve_trig_eq_quad(TEQ_SIN, 1, 0, 1, &g_teqq, g_err, sizeof(g_err)));

        clear_in(); set_in(0, "2"); set_in(1, "-1"); set_in(2, "0");
        mth_solve_ui_lang(TOOL_TRIG_EQ, g_inputs, TEQ_SIN, 1, 0, 0, &g_out);
        check_true("teq lin theta deg", g_out.ok && strstr(g_out.lines_left[1], "\xCE\xB8") != NULL &&
                   strstr(g_out.lines_left[1], "\xC2\xB0") != NULL && strstr(g_out.lines_left[1], "deg") == NULL);

        clear_in(); set_in(0, "2"); set_in(1, "-1"); set_in(2, "-1");
        mth_solve_ui_lang(TOOL_TRIG_EQ, g_inputs, 3 + TEQ_SIN, 1, 0, 1, &g_out);
        check_true("teqq ui ok", g_out.ok && g_out.line_count == 3);
        check_arabic_safe("teqq ui ar0", g_out.lines_right[0]);
        check_arabic_safe("teqq ui ar1", g_out.lines_right[1]);
        check_arabic_safe("teqq ui ar2", g_out.lines_right[2]);

        /* 24d. #11/#12 General-form parabola completing the square */
        check_true("parV gen ok", mth_solve_parabola_gen_v(2, -12, 19, &g_par, g_eq, sizeof(g_eq), g_err, sizeof(g_err)));
        check_str("parV gen eq", g_eq, "(x - 3)^2 = 0.5(y - 1)");
        check_near("parV gen h", g_par.h, 3.0, 1e-9);
        check_near("parV gen k", g_par.k, 1.0, 1e-9);
        check_near("parV gen fy", g_par.fy, 1.125, 1e-9);
        check_near("parV gen dir", g_par.directrix, 0.875, 1e-9);
        check_true("parV gen up", !g_par.is_horiz && g_par.dir_pos == 1);

        check_true("parH gen ok", mth_solve_parabola_gen_h(-0.25, 1, 3, &g_par, g_eq, sizeof(g_eq), g_err, sizeof(g_err)));
        check_str("parH gen eq", g_eq, "(y - 2)^2 = -4(x - 4)");
        check_near("parH gen h", g_par.h, 4.0, 1e-9);
        check_near("parH gen k", g_par.k, 2.0, 1e-9);
        check_near("parH gen fx", g_par.fx, 3.0, 1e-9);
        check_near("parH gen dir", g_par.directrix, 5.0, 1e-9);
        check_true("parH gen left", g_par.is_horiz && g_par.dir_pos == 0);
        check_true("parV gen a=0", !mth_solve_parabola_gen_v(0, 2, 1, &g_par, g_eq, sizeof(g_eq), g_err, sizeof(g_err)));

        clear_in(); set_in(0, "2"); set_in(1, "-12"); set_in(2, "19");
        mth_solve_ui_lang(TOOL_PARAB_V, g_inputs, 2, 1, 0, 1, &g_out);
        check_true("parV gen ui 6rows", g_out.ok && g_out.line_count == 6);
        check_str("parV gen ui row0", g_out.lines_left[0], "(x - 3)^2 = 0.5(y - 1)");
        for (int i = 0; i < 6; i++) check_arabic_safe("parV gen ui ar", g_out.lines_right[i]);

        /* 24e. #8 Two-log equality (valid + extraneous root check) */
        check_true("2log valid", mth_solve_log_eq2(2, 1, 1, 5, &v, &g_arg, &g_extr, g_err, sizeof(g_err)));
        check_near("2log valid x", v, 4.0, 1e-9);
        check_near("2log valid arg", g_arg, 9.0, 1e-9);
        check_true("2log not extr", g_extr == 0);

        check_true("2log extr rej", !mth_solve_log_eq2(2, 1, 3, 4, &v, &g_arg, &g_extr, g_err, sizeof(g_err)));
        check_true("2log extr flag", g_extr == 1);
        check_near("2log extr x", v, -3.0, 1e-9);
        check_arabic_safe("2log extr ar err", g_err);

        clear_in(); set_in(0, "2"); set_in(1, "1"); set_in(2, "3"); set_in(3, "4");
        mth_solve_ui_lang(TOOL_LOG_EQ, g_inputs, 3, 1, 0, 0, &g_out);
        check_true("2log ui extr en", !g_out.ok && strcmp(g_out.err_ar, "Extraneous root (arg<=0): No sol") == 0);

        /* 24f. #14 Quadratic-denominator rational discontinuity (RAT2) */
        check_true("rat2 auto ok", mth_solve_disc_rat_quad(0, 0, 1, 0, -4, 1, -1, -2, &g_drq, g_err, sizeof(g_err)));
        check_true("rat2 auto 2roots", g_drq.root_count == 2);
        check_near("rat2 r0", g_drq.roots[0], -1.0, 1e-9);
        check_true("rat2 r0 inf", g_drq.type[0] == 2 && !g_drq.has_limit[0]);
        check_near("rat2 r1", g_drq.roots[1], 2.0, 1e-9);
        check_true("rat2 r1 hole", g_drq.type[1] == 1 && g_drq.has_limit[1]);
        check_near("rat2 r1 lim", g_drq.limit_val[1], 4.0 / 3.0, 1e-9);

        /* Double denom root (x-1)/(x-1)^2 -> Infinite, NOT removable */
        check_true("rat2 dbl inf ok", mth_solve_disc_rat_quad(0, 0, 0, 1, -1, 1, -2, 1, &g_drq, g_err, sizeof(g_err)));
        check_true("rat2 dbl inf type", g_drq.root_count == 1 && g_drq.type[0] == 2);

        /* Double denom root (2x^2-4x+2)/(x^2-2x+1) -> Removable, lim = 2 */
        check_true("rat2 dbl hole ok", mth_solve_disc_rat_quad(0, 0, 2, -4, 2, 1, -2, 1, &g_drq, g_err, sizeof(g_err)));
        check_true("rat2 dbl hole type", g_drq.root_count == 1 && g_drq.type[0] == 1);
        check_near("rat2 dbl hole lim", g_drq.limit_val[0], 2.0, 1e-9);

        /* No real denom roots (x+1)/(x^2+1) -> Continuous everywhere */
        check_true("rat2 cont all ok", mth_solve_disc_rat_quad(0, 0, 0, 1, 1, 1, 0, 1, &g_drq, g_err, sizeof(g_err)));
        check_true("rat2 cont all 0", g_drq.root_count == 0);

        /* 24g. #2 zero-polynomial polish, #4 Mode 9 compact label, & specific EN errors */
        check_true("poly zero ok", mth_solve_poly(0, 0, 0, 0, 2, 0, 0, &g_poly, g_err, sizeof(g_err)));
        check_true("poly zero sym3", g_poly.sym_type == 3);

        clear_in(); set_in(0, "-2"); set_in(1, "5");
        mth_solve_ui_lang(TOOL_INTERVAL, g_inputs, 9, 1, 0, 1, &g_out);
        check_str("int9 compact ar", g_out.lines_right[2], "الصفة");
        mth_solve_ui_lang(TOOL_INTERVAL, g_inputs, 9, 1, 0, 0, &g_out);
        check_str("int9 compact en", g_out.lines_right[2], "Set");

        clear_in(); set_in(0, "2"); set_in(1, "-5");
        mth_solve_ui_lang(TOOL_LOG, g_inputs, 0, 1, 0, 0, &g_out);
        check_str("en err log", g_out.err_ar, "Undefined (log domain error)");
        clear_in(); set_in(0, "0"); set_in(1, "2"); set_in(2, "1");
        mth_solve_ui_lang(TOOL_QUAD, g_inputs, 0, 1, 0, 0, &g_out);
        check_str("en err quad", g_out.err_ar, "Error: leading coeff a != 0");
        clear_in(); set_in(0, "1"); set_in(1, "0"); set_in(2, "2");
        mth_solve_ui_lang(TOOL_TRIG_EQ, g_inputs, TEQ_SIN, 1, 0, 0, &g_out);
        check_str("en err teq", g_out.err_ar, "No solution");
    }

    /* 25. UI Polish: F4 Mode Picker metadata & explicit Arabic result labels (#3, #17, all modes) */
    {
        int multi_cnt = 0;
        for (int tid = 0; tid < MTH_TOOL_COUNT; tid++) {
            int mc = mth_get_mode_count(tid);
            if (mc >= 2) {
                multi_cnt++;
                const char *pt_ar = mth_get_mode_picker_title(tid, 1);
                const char *pt_en = mth_get_mode_picker_title(tid, 0);
                check_true("picker title ar non-empty", pt_ar && pt_ar[0] != '\0');
                check_true("picker title en non-empty", pt_en && pt_en[0] != '\0');
                check_arabic_safe("picker title ar bidi", pt_ar);
                for (int mi = 0; mi < mc; mi++) {
                    const MathModeItem *it = mth_get_mode_item(tid, mi);
                    check_true("mode item non-null", it != NULL);
                    if (it) {
                        check_true("mode formula non-empty", it->formula && it->formula[0] != '\0');
                        check_true("mode formula no qmark", strchr(it->formula, '?') == NULL);
                        check_true("mode desc_en non-empty", it->desc_en && it->desc_en[0] != '\0');
                        check_true("mode desc_ar non-empty", it->desc_ar && it->desc_ar[0] != '\0');
                        check_arabic_safe("mode desc_ar bidi", it->desc_ar);
                    }
                }
            } else {
                check_true("single-mode tool returns 0", mc == 0);
            }
        }
        check_true("14 multi-mode tools", multi_cnt == 14);
        check_true("#4 has 14 modes", mth_get_mode_count(TOOL_INTERVAL) == 14);

        /* #3 Quadratic explicit Arabic labels (a > 0 min & a < 0 max) */
        clear_in(); set_in(0, "1"); set_in(1, "-5"); set_in(2, "6");
        mth_solve_ui_lang(TOOL_QUAD, g_inputs, 0, 1, 0, 1, &g_out);
        check_true("quad ui min ok", g_out.ok && g_out.two_col == 2 && g_out.line_count == 3);
        check_str("quad ui min r0", g_out.lines_right[0], "المميز");
        check_str("quad ui min r1", g_out.lines_right[1], "الجذور والأصفار");
        check_str("quad ui min r2", g_out.lines_right[2], "قيمة صغرى والرأس");
        for (int i = 0; i < 3; i++) check_arabic_safe("quad min ar", g_out.lines_right[i]);

        clear_in(); set_in(0, "-1"); set_in(1, "4"); set_in(2, "-5");
        mth_solve_ui_lang(TOOL_QUAD, g_inputs, 0, 1, 0, 1, &g_out);
        check_true("quad ui max ok", g_out.ok && g_out.two_col == 2 && g_out.line_count == 3);
        check_str("quad ui max r2", g_out.lines_right[2], "قيمة عظمى والرأس");
        check_arabic_safe("quad max ar", g_out.lines_right[2]);

        /* #17 Comp explicit Arabic labels (two_col == 2) */
        clear_in(); set_in(0, "1"); set_in(1, "2"); set_in(2, "1");
        set_in(3, "3"); set_in(4, "-2"); set_in(5, "2");
        mth_solve_ui_lang(TOOL_COMP, g_inputs, 0, 1, 0, 1, &g_out);
        check_true("comp ui ar ok", g_out.ok && g_out.two_col == 2 && g_out.line_count == 4);
        check_str("comp ui ar r0", g_out.lines_right[0], "التعويض والضرب");
        check_str("comp ui ar r1", g_out.lines_right[1], "تركيب الدوال");
        check_str("comp ui ar r2", g_out.lines_right[2], "ناتج الضرب");
        check_str("comp ui ar r3", g_out.lines_right[3], "صيغة التركيب");
        for (int i = 0; i < 4; i++) check_arabic_safe("comp ar", g_out.lines_right[i]);
    }

    /* 26. 18-Tool Release: Chapter Order, Poly Hints/Echo, Cubic Extrema, Even/Odd Full AR,
           Log FINDB, Trig Identity Simplifier (all 10 exam identities + edge cases), Glyph Checks */
    {
        /* 26a. Exact exam-chapter ordering (1..18) */
        check_true("ord Ch1 #1",  TOOL_SECANT == 0);
        check_true("ord Ch1 #2",  TOOL_POLY == 1);
        check_true("ord Ch1 #3",  TOOL_QUAD == 2);
        check_true("ord Ch1 #4",  TOOL_INTERVAL == 3);
        check_true("ord Ch1 #5",  TOOL_DISC == 4);
        check_true("ord Ch1 #6",  TOOL_EVENODD == 5);
        check_true("ord Ch1 #7",  TOOL_INV_ZERO == 6);
        check_true("ord Ch1 #8",  TOOL_COMP == 7);
        check_true("ord Ch2 #9",  TOOL_COMPOUND == 8);
        check_true("ord Ch2 #10", TOOL_LOG == 9);
        check_true("ord Ch2 #11", TOOL_EXP_GEN == 10);
        check_true("ord Ch2 #12", TOOL_LOG_EQ == 11);
        check_true("ord Ch3 #13", TOOL_TRIG6 == 12);
        check_true("ord Ch3 #14", TOOL_TRIG_EQ == 13);
        check_true("ord Ch3 #15", TOOL_TRIG_SIMP == 14);
        check_true("ord Ch4 #16", TOOL_PARAB_V == 15);
        check_true("ord Ch4 #17", TOOL_PARAB_H == 16);
        check_true("ord Ch4 #18", TOOL_PARAB_REV == 17);

        /* 26b. Tool #2 Arabic hints & POW echo omitting zero-coeff terms */
        check_str("poly x1 hint", mth_get_tool(TOOL_POLY)->vars[4].label_ar, "بداية الفترة");
        check_str("poly x2 hint", mth_get_tool(TOOL_POLY)->vars[5].label_ar, "نهاية الفترة اختياري");
        clear_in();
        set_in(0, "2"); set_in(1, "4");
        set_in(2, "0"); set_in(3, "0");
        set_in(4, "-3"); set_in(5, "2");
        set_in(6, "5");
        mth_build_echo(TOOL_POLY, g_inputs, 1, 1, g_buf, sizeof(g_buf));
        check_true("poly pow echo no 0x", strstr(g_buf, "0x^") == NULL && strstr(g_buf, "+0x") == NULL);
        clear_in();
        mth_build_echo(TOOL_POLY, g_inputs, 1, 1, g_buf, sizeof(g_buf));
        check_true("poly pow echo all-zero", strstr(g_buf, "f(x)=0") != NULL || strcmp(g_buf, "0") == 0);
        mth_build_echo(TOOL_EVENODD, g_inputs, 1, 1, g_buf, sizeof(g_buf));
        check_true("eo pow echo no 0x", strstr(g_buf, "0x^") == NULL);

        /* 26c. Tool #3 Cubic local extrema */
        check_true("cub ext ok", mth_solve_cubic_extrema(1, -3, 0, 2, &g_cub, g_err, sizeof(g_err)));
        check_true("cub ext has", g_cub.has_extrema == 1);
        check_near("cub max x", g_cub.max_x, 0.0, 1e-9);
        check_near("cub max y", g_cub.max_y, 2.0, 1e-9);
        check_near("cub min x", g_cub.min_x, 2.0, 1e-9);
        check_near("cub min y", g_cub.min_y, -2.0, 1e-9);

        clear_in(); set_in(0, "1"); set_in(1, "-3"); set_in(2, "0"); set_in(3, "2");
        mth_solve_ui_lang(TOOL_QUAD, g_inputs, 1, 1, 0, 1, &g_out);
        check_true("cub ui ok", g_out.ok && g_out.line_count == 2);
        check_str("cub ui r0", g_out.lines_right[0], "قيمة عظمى محلية");
        check_str("cub ui r1", g_out.lines_right[1], "قيمة صغرى محلية");
        check_arabic_safe("cub ui r0 ar", g_out.lines_right[0]);
        check_arabic_safe("cub ui r1 ar", g_out.lines_right[1]);

        check_true("cub none ok", mth_solve_cubic_extrema(1, 0, 1, 0, &g_cub, g_err, sizeof(g_err)));
        check_true("cub none flag", g_cub.has_extrema == 0);
        clear_in(); set_in(0, "1"); set_in(1, "0"); set_in(2, "1"); set_in(3, "0");
        mth_solve_ui_lang(TOOL_QUAD, g_inputs, 1, 1, 0, 1, &g_out);
        check_true("cub none ui ok", g_out.ok && g_out.line_count == 1);
        check_str("cub none ui r0", g_out.lines_right[0], "لا توجد قيم قصوى محلية");
        check_arabic_safe("cub none ui ar", g_out.lines_right[0]);

        /* 26d. Tool #6 complete Arabic even-symmetry label (no truncation) */
        clear_in(); set_in(1, "2"); set_in(3, "-3"); set_in(5, "5");
        mth_solve_ui_lang(TOOL_EVENODD, g_inputs, 0, 1, 0, 1, &g_out);
        check_true("eo6 even ui ok", g_out.ok);
        check_str("eo6 even full ar", g_out.lines_right[0], "دالة زوجية متماثلة حول المحور الصادي");
        check_arabic_safe("eo6 even ar safe", g_out.lines_right[0]);

        /* 26e. Tool #12 FINDB: log_x(n) = y -> x = n^(1/y) */
        check_true("findb 64,3", mth_solve_log_findb(64, 3, &v, g_err, sizeof(g_err)));
        check_near("findb 64,3 val", v, 4.0, 1e-9);
        check_true("findb 81,4", mth_solve_log_findb(81, 4, &v, g_err, sizeof(g_err)));
        check_near("findb 81,4 val", v, 3.0, 1e-9);
        check_true("findb n<=0", !mth_solve_log_findb(-8, 3, &v, g_err, sizeof(g_err)));
        check_true("findb y==0", !mth_solve_log_findb(9, 0, &v, g_err, sizeof(g_err)));
        check_true("findb n==1", !mth_solve_log_findb(1, 2, &v, g_err, sizeof(g_err)));
        check_arabic_safe("findb err ar", g_err);

        clear_in(); set_in(0, "64"); set_in(1, "3");
        mth_solve_ui_lang(TOOL_LOG_EQ, g_inputs, 4, 1, 0, 1, &g_out);
        check_true("findb ui ok", g_out.ok);
        check_str("findb ui val", g_out.lines_left[0], "x = 4");
        check_arabic_safe("findb ui ar", g_out.lines_right[0]);

        /* 26f. Tool #15 Trig Identity Simplifier: all 10 exam review identities + extras */
        static const char *ts_cases[][2] = {
            { "cos(\xCE\xB8+90)",                          "-sin(\xCE\xB8)" },
            { "tan(-\xCE\xB8)",                            "-tan(\xCE\xB8)" },
            { "sin(\xCE\xB8)(1+cot\xC2\xB2(\xCE\xB8))",    "csc(\xCE\xB8)" },
            { "sin(\xCE\xB8)/cos(\xCE\xB8)",               "tan(\xCE\xB8)" },
            { "tan\xC2\xB2(\xCE\xB8)(cot\xC2\xB2(\xCE\xB8)-cos\xC2\xB2(\xCE\xB8))", "cos\xC2\xB2(\xCE\xB8)" },
            { "cot(\xCE\xB8)(cot(\xCE\xB8)+tan(\xCE\xB8))","csc\xC2\xB2(\xCE\xB8)" },
            { "tan(\xCE\xB8)*csc(\xCE\xB8)",               "sec(\xCE\xB8)" },
            { "1/sin(\xCE\xB8)",                           "csc(\xCE\xB8)" },
            { "sec(\xCE\xB8)*cot(\xCE\xB8)*cos(\xCE\xB8)", "cot(\xCE\xB8)" },
            { "(cot(\xCE\xB8)*sin(\xCE\xB8))/cos\xC2\xB2(\xCE\xB8)", "sec(\xCE\xB8)" },
            { "sin\xC2\xB2(\xCE\xB8)+cos\xC2\xB2(\xCE\xB8)", "1" },
            { "2sin(\xCE\xB8)cos(\xCE\xB8)",               "sin(2\xCE\xB8)" }
        };
        for (int ti = 0; ti < 12; ti++) {
            trig_simp_solve(ts_cases[ti][0], &g_ts);
            check_true("ts ok", g_ts.ok && g_ts.matched);
            check_str("ts sym", g_ts.sym_out, ts_cases[ti][1]);
        }
        trig_simp_solve("sin(+", &g_ts);
        check_true("ts syntax err", !g_ts.ok);
        check_arabic_safe("ts err ar", g_ts.err_ar);

        trig_simp_solve("sin(\xCE\xB8)+3", &g_ts);
        check_true("ts numeric fallback", g_ts.ok && !g_ts.matched);
        check_near("ts fallback val37", g_ts.val_37, sin(37.0 * MTH_PI / 180.0) + 3.0, 1e-9);

        /* 26g. Native math glyphs check (no raw sqrt(/cbrt(/inf in display outputs) */
        check_true("no raw sqrt in #13", strstr(g_tang.exact_str[0], "sqrt(") == NULL);
        check_true("no raw cbrt in #7",  strstr(g_ip.inv_eq, "cbrt(") == NULL);
        check_true("no raw inf in #4",   strstr(g_f_int, "inf") == NULL);
    }

    printf("test_solvers summary: %d passed, %d failed\n", g_pass, g_fail);
    return (g_fail == 0) ? 0 : 1;
}
