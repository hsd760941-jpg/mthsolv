#include "math_solver.h"
#include "numfmt.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_pass = 0;
static int g_fail = 0;

static char g_buf[64];
static char g_err[96];
static char g_inputs[MTH_MAX_VARS][18];
static MathSolveOut g_out;
static PolyRes g_poly;
static TrigRes g_trig;
static DoubleAngRes g_da;
static ParabolaRes g_par;

static void check_near(const char *name, double got, double exp_v, double tol)
{
    if (isfinite(got) && fabs(got - exp_v) <= tol) {
        g_pass++;
    } else {
        g_fail++;
        printf("FAIL [%s]: got %.10g, expected %.10g (tol %.3g)\n", name, got, exp_v, tol);
    }
}

static void check_str(const char *name, const char *got, const char *exp_s)
{
    if (got && strcmp(got, exp_s) == 0) {
        g_pass++;
    } else {
        g_fail++;
        printf("FAIL [%s]: got '%s', expected '%s'\n", name, got ? got : "(null)", exp_s);
    }
}

static void check_true(const char *name, int cond)
{
    if (cond) {
        g_pass++;
    } else {
        g_fail++;
        printf("FAIL [%s]: condition was false\n", name);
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

int main(void)
{
    /* 1. Polynomial evaluation & secant slope */
    check_true("poly1 ok", mth_solve_poly(1.0, 0.0, 3.0, 0.0, 0.0, 1.0, &g_poly, g_err, sizeof(g_err)));
    check_near("poly1 f(0)", g_poly.fx1, 0.0, 1e-9);
    check_near("poly1 f(1)", g_poly.fx2, 4.0, 1e-9);
    check_near("poly1 m_sec", g_poly.m_sec, 4.0, 1e-9);
    format_double(g_poly.m_sec, g_buf, sizeof(g_buf));
    check_str("poly1 fmt", g_buf, "4");

    check_true("poly2 ok", mth_solve_poly(0.0, 3.0, -2.0, 2.0, 2.0, 3.0, &g_poly, g_err, sizeof(g_err)));
    check_near("poly2 f(2)", g_poly.fx1, 10.0, 1e-9);
    check_near("poly2 f(3)", g_poly.fx2, 23.0, 1e-9);
    check_near("poly2 m_sec", g_poly.m_sec, 13.0, 1e-9);
    format_double(g_poly.m_sec, g_buf, sizeof(g_buf));
    check_str("poly2 fmt", g_buf, "13");

    /* UI blank leading coeff 'a' test */
    clear_in();
    set_in(1, "3"); set_in(2, "-2"); set_in(3, "2"); set_in(4, "2"); set_in(5, "3");
    mth_solve_ui(TOOL_POLY, g_inputs, 0, 1, &g_out);
    check_true("poly ui ok", g_out.ok);
    check_str("poly ui m_sec", g_out.lines_left[2], "m_sec = 13");

    /* x2 == x1 guard */
    check_true("poly div0 guard", !mth_solve_poly(1, 0, 0, 0, 2.0, 2.0, &g_poly, g_err, sizeof(g_err)));

    /* 2. Compound interest: P=100000, r=12%, n=24, t=5 -> 181939.67 */
    static const double ci_a[5] = { 0, 100000, 12, 24, 5 };
    double ans = 0;
    check_true("ci solve A ok", mth_solve_compound(0, ci_a, &ans, g_err, sizeof(g_err)));
    check_near("ci A num", ans, 181939.673403, 1e-3);
    format_double(ans, g_buf, sizeof(g_buf));
    check_str("ci A fmt", g_buf, "181939.67");

    /* Reverse solves for P, r, n, t */
    static const double ci_p[5] = { 181939.673403, 0, 12, 24, 5 };
    check_true("ci solve P ok", mth_solve_compound(1, ci_p, &ans, g_err, sizeof(g_err)));
    check_near("ci P num", ans, 100000.0, 1e-2);

    static const double ci_r[5] = { 181939.673403, 100000, 0, 24, 5 };
    check_true("ci solve r ok", mth_solve_compound(2, ci_r, &ans, g_err, sizeof(g_err)));
    check_near("ci r num", ans, 12.0, 1e-4);

    static const double ci_n[5] = { 181939.673403, 100000, 12, 0, 5 };
    check_true("ci solve n ok", mth_solve_compound(3, ci_n, &ans, g_err, sizeof(g_err)));
    check_near("ci n num", ans, 24.0, 0.05);

    static const double ci_t[5] = { 181939.673403, 100000, 12, 24, 0 };
    check_true("ci solve t ok", mth_solve_compound(4, ci_t, &ans, g_err, sizeof(g_err)));
    check_near("ci t num", ans, 5.0, 1e-4);

    /* Compound UI check */
    clear_in();
    set_in(1, "100000"); set_in(2, "12"); set_in(3, "24"); set_in(4, "5");
    mth_solve_ui(TOOL_COMPOUND, g_inputs, 0, 1, &g_out);
    check_true("ci ui ok", g_out.ok);
    check_str("ci ui line", g_out.lines_left[0], "A = 181939.67");

    /* 3. Exponential: 5^x = 55 -> x = 2.4899 */
    static const double ex_x[3] = { 5, 0, 55 };
    check_true("exp solve x ok", mth_solve_exp(1, ex_x, &ans, g_err, sizeof(g_err)));
    check_near("exp x num", ans, 2.489896, 1e-5);
    format_double(ans, g_buf, sizeof(g_buf));
    check_str("exp x fmt", g_buf, "2.4899");

    static const double ex_a[3] = { 0, 2, 25 };
    check_true("exp solve a ok", mth_solve_exp(0, ex_a, &ans, g_err, sizeof(g_err)));
    check_near("exp a num", ans, 5.0, 1e-9);

    static const double ex_c[3] = { 5, 3, 0 };
    check_true("exp solve c ok", mth_solve_exp(2, ex_c, &ans, g_err, sizeof(g_err)));
    check_near("exp c num", ans, 125.0, 1e-9);

    static const double ex_bad[3] = { 5, 0, -5 };
    check_true("exp neg c guard", !mth_solve_exp(1, ex_bad, &ans, g_err, sizeof(g_err)));

    /* 4. Log change of base: log_6(8) -> 1.1606 */
    static const double lg_y[3] = { 6, 8, 0 };
    check_true("log solve y ok", mth_solve_log(2, lg_y, &ans, g_err, sizeof(g_err)));
    check_near("log y num", ans, 1.160558, 1e-5);
    format_double(ans, g_buf, sizeof(g_buf));
    check_str("log y fmt", g_buf, "1.16056");

    static const double lg_n[3] = { 6, 0, 2 };
    check_true("log solve n ok", mth_solve_log(1, lg_n, &ans, g_err, sizeof(g_err)));
    check_near("log n num", ans, 36.0, 1e-9);

    static const double lg_a[3] = { 0, 64, 3 };
    check_true("log solve a ok", mth_solve_log(0, lg_a, &ans, g_err, sizeof(g_err)));
    check_near("log a num", ans, 4.0, 1e-9);

    static const double lg_bad0[3] = { 1, 8, 0 };
    static const double lg_bad1[3] = { 6, 0, 0 };
    check_true("log a=1 guard", !mth_solve_log(2, lg_bad0, &ans, g_err, sizeof(g_err)));
    check_true("log n<=0 guard", !mth_solve_log(2, lg_bad1, &ans, g_err, sizeof(g_err)));

    /* 5. Trig in any quadrant */
    check_true("trig Q2 sin=0.6", mth_solve_trig(TRIG_SIN, 2, 0.6, &g_trig, g_err, sizeof(g_err)));
    check_near("trig Q2 cos", g_trig.vals[1], -0.8, 1e-9);
    check_near("trig Q2 tan", g_trig.vals[2], -0.75, 1e-9);
    check_near("trig Q2 sec", g_trig.vals[4], -1.25, 1e-9);

    check_true("trig Q3 tan=0.75", mth_solve_trig(TRIG_TAN, 3, 0.75, &g_trig, g_err, sizeof(g_err)));
    check_near("trig Q3 sin", g_trig.vals[0], -0.6, 1e-9);
    check_near("trig Q3 cos", g_trig.vals[1], -0.8, 1e-9);

    check_true("trig Q4 sec=2", mth_solve_trig(TRIG_SEC, 4, 2.0, &g_trig, g_err, sizeof(g_err)));
    check_near("trig Q4 cos", g_trig.vals[1], 0.5, 1e-9);
    check_near("trig Q4 sin", g_trig.vals[0], -sqrt(0.75), 1e-9);

    check_true("trig Q1 cos=0 undef tan", mth_solve_trig(TRIG_COS, 1, 0.0, &g_trig, g_err, sizeof(g_err)));
    check_true("trig tan undef flag", g_trig.defined[2] == 0 && g_trig.defined[4] == 0);
    check_true("trig |sin|>1 guard", !mth_solve_trig(TRIG_SIN, 1, 1.5, &g_trig, g_err, sizeof(g_err)));
    check_true("trig sign mismatch", !mth_solve_trig(TRIG_SIN, 1, -0.5, &g_trig, g_err, sizeof(g_err)));

    /* Double angle: sin=0.8 (4/5), Q1 -> cos(2t) = -0.28 (-7/25) */
    check_true("da ok", mth_solve_double_angle(1, 0.8, &g_da, g_err, sizeof(g_err)));
    check_near("da cos_t", g_da.cos_t, 0.6, 1e-9);
    check_near("da sin2t", g_da.sin_2t, 0.96, 1e-9);
    check_near("da cos2t", g_da.cos_2t, -0.28, 1e-9);
    check_near("da tan2t", g_da.tan_2t, -24.0 / 7.0, 1e-9);
    format_double(g_da.cos_t, g_buf, sizeof(g_buf));   check_str("da fmt cos_t", g_buf, "0.6");
    format_double(g_da.sin_2t, g_buf, sizeof(g_buf));  check_str("da fmt sin2t", g_buf, "0.96");
    format_double(g_da.cos_2t, g_buf, sizeof(g_buf));  check_str("da fmt cos2t", g_buf, "-0.28");
    format_double(g_da.tan_2t, g_buf, sizeof(g_buf));  check_str("da fmt tan2t", g_buf, "-3.42857");

    /* 6. Vertical parabola: h=4, k=-3, 4c=8 -> c=2, vertex(4,-3), focus(4,-1), dir y=-5 */
    check_true("parV ok", mth_solve_parabola_v(4, -3, 8, &g_par, g_err, sizeof(g_err)));
    check_near("parV c", g_par.c, 2.0, 1e-9);
    check_near("parV latus", g_par.latus, 8.0, 1e-9);
    check_near("parV vx", g_par.vx, 4.0, 1e-9);
    check_near("parV vy", g_par.vy, -3.0, 1e-9);
    check_near("parV fx", g_par.fx, 4.0, 1e-9);
    check_near("parV fy", g_par.fy, -1.0, 1e-9);
    check_near("parV dir", g_par.directrix, -5.0, 1e-9);
    check_near("parV axis", g_par.axis, 4.0, 1e-9);
    check_true("parV dir up", g_par.dir_pos == 1);

    clear_in(); set_in(0, "4"); set_in(1, "-3"); set_in(2, "8");
    mth_solve_ui(TOOL_PARAB_V, g_inputs, 0, 1, &g_out);
    check_true("parV ui ok", g_out.ok);
    check_str("parV ui line0", g_out.lines_left[0], "الاتجاه: أعلى");
    check_str("parV ui line1", g_out.lines_left[1], "c = 2");
    check_str("parV ui line2", g_out.lines_left[2], "الرأس: (4, -3)");
    check_str("parV ui line3", g_out.lines_left[3], "البؤرة: (4, -1)");
    check_str("parV ui line4", g_out.lines_left[4], "الدليل: y = -5");
    check_str("parV ui line5", g_out.lines_left[5], "المحور: x = 4 | W=8");

    /* 7. Horizontal parabola: h=1, k=-5, 4c=24 -> c=6, vertex(1,-5), focus(7,-5), dir x=-5 */
    check_true("parH ok", mth_solve_parabola_h(1, -5, 24, &g_par, g_err, sizeof(g_err)));
    check_near("parH c", g_par.c, 6.0, 1e-9);
    check_near("parH latus", g_par.latus, 24.0, 1e-9);
    check_near("parH fx", g_par.fx, 7.0, 1e-9);
    check_near("parH fy", g_par.fy, -5.0, 1e-9);
    check_near("parH dir", g_par.directrix, -5.0, 1e-9);
    check_near("parH axis", g_par.axis, -5.0, 1e-9);
    check_true("parH dir right", g_par.dir_pos == 1);

    clear_in(); set_in(0, "1"); set_in(1, "-5"); set_in(2, "24");
    mth_solve_ui(TOOL_PARAB_H, g_inputs, 0, 1, &g_out);
    check_true("parH ui ok", g_out.ok);
    check_str("parH ui line0", g_out.lines_left[0], "الاتجاه: يمين");
    check_str("parH ui line1", g_out.lines_left[1], "c = 6");
    check_str("parH ui line2", g_out.lines_left[2], "الرأس: (1, -5)");
    check_str("parH ui line3", g_out.lines_left[3], "البؤرة: (7, -5)");
    check_str("parH ui line4", g_out.lines_left[4], "الدليل: x = -5");
    check_str("parH ui line5", g_out.lines_left[5], "المحور: y = -5 | W=24");

    check_true("par 4c=0 guard", !mth_solve_parabola_v(1, 2, 0, &g_par, g_err, sizeof(g_err)));

    printf("test_mthsolv summary: %d passed, %d failed\n", g_pass, g_fail);
    return (g_fail == 0) ? 0 : 1;
}
