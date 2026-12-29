#include "math_solver.h"
#include "numfmt.h"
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
static Trig6Res     g_trig;
static TrigEqRes    g_teq;
static ParabolaRes  g_par;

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

int main(void)
{
    double v = 0.0, A = 0.0, I = 0.0;

    /* 0. Verify all 13 chapter tags are clean ASCII (zero ?? header bug) */
    for (int i = 0; i < MTH_TOOL_COUNT; i++) {
        const MathToolDef *t = mth_get_tool(i);
        check_true("ascii chapter tag", t->chapter_tag && t->chapter_tag[0] == 'C');
    }

    /* 1. Secant (2 points): (0,0) & (1,4) -> m = 4 */
    check_true("secant ok", mth_solve_secant(0, 0, 1, 4, &v, g_err, sizeof(g_err)));
    format_double(v, g_buf, sizeof(g_buf));
    check_str("secant fmt", g_buf, "4");
    check_true("secant div0", !mth_solve_secant(2, 5, 2, 9, &v, g_err, sizeof(g_err)));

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
    check_str("int1 str", g_buf, "[3, inf)");
    check_true("int2", mth_solve_interval(2, 3, 0, g_buf, sizeof(g_buf), g_err, sizeof(g_err)));
    check_str("int2 str", g_buf, "(3, inf)");
    check_true("int3", mth_solve_interval(3, -1, 0, g_buf, sizeof(g_buf), g_err, sizeof(g_err)));
    check_str("int3 str", g_buf, "(-inf, -1]");
    check_true("int4", mth_solve_interval(4, 0, 0, g_buf, sizeof(g_buf), g_err, sizeof(g_err)));
    check_str("int4 str", g_buf, "(-inf, 0)");
    check_true("int5", mth_solve_interval(5, 1, 4, g_buf, sizeof(g_buf), g_err, sizeof(g_err)));
    check_str("int5 str", g_buf, "[1, 4]");
    check_true("int6", mth_solve_interval(6, 1, 4, g_buf, sizeof(g_buf), g_err, sizeof(g_err)));
    check_str("int6 str", g_buf, "(1, 4)");
    check_true("int7", mth_solve_interval(7, -1, 6, g_buf, sizeof(g_buf), g_err, sizeof(g_err)));
    check_str("int7 str", g_buf, "[-1, 6)");
    check_true("int8", mth_solve_interval(8, -1, 6, g_buf, sizeof(g_buf), g_err, sizeof(g_err)));
    check_str("int8 str", g_buf, "(-1, 6]");
    check_true("int9", mth_solve_interval(9, -2, 5, g_buf, sizeof(g_buf), g_err, sizeof(g_err)));
    check_str("int9 str", g_buf, "(-inf, -2) U (5, inf)");
    check_true("int10 pos", mth_solve_interval(10, 1, 2, g_buf, sizeof(g_buf), g_err, sizeof(g_err)));
    check_str("int10 pos str", g_buf, "[-2, inf)");
    check_true("int10 neg", mth_solve_interval(10, -2, 6, g_buf, sizeof(g_buf), g_err, sizeof(g_err)));
    check_str("int10 neg str", g_buf, "(-inf, 3]");
    check_true("int10 a=0 guard", !mth_solve_interval(10, 0, 5, g_buf, sizeof(g_buf), g_err, sizeof(g_err)));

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

    /* UI defaults test: only a=5 and b=55 typed */
    clear_in(); set_in(0, "5"); set_in(3, "55");
    mth_solve_ui(TOOL_EXP_GEN, g_inputs, 0, 1, &g_out);
    check_true("exp ui def ok", g_out.ok);
    check_str("exp ui def str", g_out.lines_left[0], "x = 2.4899");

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

    printf("test_solvers summary: %d passed, %d failed\n", g_pass, g_fail);
    return (g_fail == 0) ? 0 : 1;
}
