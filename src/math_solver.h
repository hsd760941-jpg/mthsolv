#ifndef MTHSOLV_MATH_SOLVER_H
#define MTHSOLV_MATH_SOLVER_H

#define MTH_TOOL_COUNT   18
#define MTH_MAX_VARS      9
#define MTH_MAX_RES_ROWS  6
#define MTH_PI            3.14159265358979323846

enum {
    /* Chapter 1 (#1-#8) */
    TOOL_SECANT    = 0,  /* [ف1] متوسط معدل التغير */
    TOOL_POLY      = 1,  /* [ف1] كثيرة الحدود والتماثل ومعدل التغير */
    TOOL_QUAD      = 2,  /* [ف1] المعادلة التربيعية والتكعيبية والقيمة القصوى */
    TOOL_INTERVAL  = 3,  /* [ف1] محول الفترات والمجال الجذري والكسري */
    TOOL_DISC      = 4,  /* [ف1] دراسة الاتصال وأنواع عدم الاتصال */
    TOOL_EVENODD   = 5,  /* [ف1] الدالة الزوجية والفردية والمقطع */
    TOOL_INV_ZERO  = 6,  /* [ف1] الدالة العكسية والأصفار والمجال */
    TOOL_COMP      = 7,  /* [ف1] التعويض والضرب وتركيب الدوال */
    /* Chapter 2 (#9-#12) */
    TOOL_COMPOUND  = 8,  /* [ف2] الربح المركب */
    TOOL_LOG       = 9,  /* [ف2] لوغاريتم لأي أساس */
    TOOL_EXP_GEN   = 10, /* [ف2] المعادلة الأسية الشاملة */
    TOOL_LOG_EQ    = 11, /* [ف2] المعادلة وتغيير أساس اللوغاريتم */
    /* Chapter 3 (#13-#15) */
    TOOL_TRIG6     = 12, /* [ف3] النسب المثلثية الست وضعف الزاوية */
    TOOL_TRIG_EQ   = 13, /* [ف3] حل المعادلة المثلثية */
    TOOL_TRIG_SIMP = 14, /* [ف3] مبسط المتطابقات المثلثية */
    /* Chapter 4 (#16-#18) */
    TOOL_PARAB_V   = 15, /* [ف4] القطع المكافئ الرأسي */
    TOOL_PARAB_H   = 16, /* [ف4] القطع المكافئ الأفقي */
    TOOL_PARAB_REV = 17  /* [ف4] معادلة القطع من الرأس والبؤرة */
};

enum {
    TRIG_SIN = 0,
    TRIG_COS = 1,
    TRIG_TAN = 2,
    TRIG_CSC = 3,
    TRIG_SEC = 4,
    TRIG_COT = 5,
    TRIG_ANG = 6
};

enum {
    TEQ_SIN = 0,
    TEQ_COS = 1,
    TEQ_TAN = 2
};

typedef struct {
    const char *sym;
    const char *label_ar;
    const char *label_en;
    const char *def_hint; /* NULL if required, else e.g. "0", "1", "opt" */
} MathVarDef;

typedef struct {
    const char *chapter_ar;  /* e.g. "ف1" (for Arabic text box) */
    const char *chapter_tag; /* e.g. "Ch1" (ASCII-only for header left badge) */
    const char *title_ar;
    const char *eq_ascii;
    int var_count;
    MathVarDef vars[MTH_MAX_VARS];
} MathToolDef;

typedef struct {
    int ok;
    char err_ar[96];
    int line_count;
    int two_col;
    char lines_left[MTH_MAX_RES_ROWS][80];
    char lines_right[MTH_MAX_RES_ROWS][80];
} MathSolveOut;

/* Structured numeric result structs for unit tests */
typedef struct {
    double fx1;
    double fx2;
    int has_x2;
    int has_msec;
    double m_sec;
    double y_int;
    int sym_type; /* 1 = even, 2 = odd, 0 = neither */
} PolyRes;

typedef struct {
    double disc;
    int real_roots; /* 2 = distinct real, 1 = repeated, 0 = complex */
    double x1, x2;  /* for complex: x1 = real, x2 = imag (>0) */
    double xv, yv;
    int is_min;     /* 1 = min (a>0), 0 = max (a<0) */
} QuadRes;

typedef struct {
    int    has_extrema; /* 1 = local max & min exist, 0 = none */
    double max_x, max_y;
    double min_x, min_y;
} CubicExtRes;

typedef struct {
    double vals[6];     /* sin, cos, tan, csc, sec, cot */
    int defined[6];
    double sin_2t;
    double cos_2t;
    double tan_2t;
    int tan2t_defined;
    double sin_half;
    double cos_half;
    double tan_half;
    int tan_half_defined;
} Trig6Res;

typedef struct {
    double deg_norm;    /* normalized angle in [0, 360) */
    int    ref_deg;     /* reference angle in [0, 90] (for 15-deg multiples) */
    int    quad;        /* 0 = axis, 1..4 = quadrant */
    int    is_exact_15; /* 1 if exact 15-degree multiple */
    double vals[6];     /* sin, cos, tan, csc, sec, cot */
    int    defined[6];
    char   exact_str[6][24];
} TrigAngleRes;

typedef struct {
    double rhs_val;
    int count;          /* 0, 1, or 2 solutions in [0, 360) */
    double sol[2];
} TrigEqRes;

typedef struct {
    int    u_count;     /* 1 or 2 real algebraic roots of a*u^2 + b*u + c = 0 */
    double u_vals[2];
    int    count;       /* 0..4 sorted distinct angles in [0, 360) */
    double sol[4];
} TrigEqQuadRes;

typedef struct {
    double c;
    double latus;
    double h, k;
    double fx, fy;
    double directrix;
    double axis;
    int dir_pos;        /* 1: up/right, 0: down/left */
    int is_horiz;       /* 0: vertical, 1: horizontal */
} ParabolaRes;

typedef struct {
    double L1;
    double L2;
    int is_cont;        /* 1: continuous, 0: jump discontinuity */
} DiscRes;

typedef struct {
    int sym_type;       /* 1 = even, 2 = odd, 3 = even & odd (zero), 0 = neither */
    double y_int;
} EvenOddRes;

typedef struct {
    double zero;
    char inv_eq[48];
    char zero_str[32];
    char rat_dom[40];
    char root_dom[40];
    char den_root_dom[40];
} InvZeroRes;

typedef struct {
    char inv_eq[52];
    char zero_str[32];
    char dom_str[40];
    char rng_str[40];
} InvRatRes;

typedef struct {
    char inv_eq[52];
    char cond_str[32];
    char dom_str[40];
    char zero_str[32];
} InvRootRes;

typedef struct {
    char inv_eq[52];
    char zero_str[36];
    char dom_str[40];
    char cond_str[32];
    int  is_even_pow;
} InvPowRes;

typedef struct {
    double fx0;
    double gx0;
    double fgx0;
    double gfx0;
    double prod_x0;
    double fg_coef[4];  /* c0, c1, c2, c3 for (f*g)(x) */
    double gf_coef[3];  /* d0, d1, d2 for g(f(x)) */
    char fg_str[52];
    char gf_str[52];
} CompRes;

typedef struct {
    double num;
    double den;
    int type;           /* 0 = continuous, 1 = removable (0/0), 2 = infinite (c/0) */
    int has_limit;
    double limit_val;
} DiscRatRes;

typedef struct {
    int    has_x0;      /* 1 = evaluated at x0, 0 = auto-found denominator roots */
    int    root_count;  /* 0, 1, or 2 (when has_x0 == 0); 1 when has_x0 == 1 */
    double roots[2];
    double num[2];
    double den[2];
    int    type[2];     /* 0 = continuous, 1 = removable (0/0), 2 = infinite (c/0) */
    int    has_limit[2];
    double limit_val[2];
} DiscRatQuadRes;

typedef struct {
    int         mode_val;
    const char *formula;
    const char *desc_ar;
    const char *desc_en;
} MathModeItem;

const MathToolDef *mth_get_tool(int tool_id);
int mth_get_mode_count(int tool_id);
const MathModeItem *mth_get_mode_item(int tool_id, int idx);
const char *mth_get_mode_picker_title(int tool_id, int is_ar);
const char *mth_trig_name(int func_id);
const char *mth_teq_name(int func_id);
const char *mth_interval_mode_desc(int mode);
const char *mth_get_mode_tag(int tool_id, int mode_sel);
const char *mth_get_example(int tool_id, int mode_sel);
const char *mth_get_example_hl(int tool_id, int mode_sel, int focus_var);
const char *mth_get_var_desc(int tool_id, int mode_sel, int var_idx, int is_ar);
void mth_build_echo(int tool_id, const char inputs[MTH_MAX_VARS][18],
                    int mode_sel, int quad_sel, char *out, int out_sz);
void mth_build_echo_hl(int tool_id, const char inputs[MTH_MAX_VARS][18],
                       int mode_sel, int quad_sel, int focus_var,
                       char *out, int out_sz);

/* Exact simplified fraction/radical formatter for S<->D toggle. */
void mth_format_exact_trig(double v, char *out, int out_sz);
void mth_trig6_format_out(const Trig6Res *tr, int exact_mode, MathSolveOut *out);
void mth_trig_angle_format_out(const TrigAngleRes *ar, int exact_mode, MathSolveOut *out);

/* Numeric core API (1 = ok, 0 = error). */
int mth_solve_secant(double x1, double y1, double x2, double y2,
                     double *m_out, char *err_out, int err_sz);
int mth_solve_secant_pow(double a, double p, double b, double q, double c,
                         double x1, double x2,
                         double *fx1_out, double *fx2_out, double *m_out,
                         char *err_out, int err_sz);
int mth_solve_secant_root(double a, double b, double c, double d,
                          double x1, double x2,
                          double *fx1_out, double *fx2_out, double *m_out,
                          char *err_out, int err_sz);
int mth_solve_secant_frac(double a, double b, double c,
                          double x1, double x2,
                          double *fx1_out, double *fx2_out, double *m_out,
                          char *err_out, int err_sz);
int mth_solve_poly(double a, double b, double c, double d,
                   double x1, int has_x2, double x2,
                   PolyRes *res, char *err_out, int err_sz);
int mth_solve_pow_poly(double c1, double p1, double c2, double p2,
                       double c3, double p3, double k,
                       int eval_x1, double x1, int has_x2, double x2,
                       PolyRes *res, int *yint_def_out,
                       char *err_out, int err_sz);
int mth_solve_quad(double a, double b, double c,
                   QuadRes *res, char *err_out, int err_sz);
int mth_solve_cubic_extrema(double a, double b, double c, double d,
                            CubicExtRes *res, char *err_out, int err_sz);
int mth_solve_interval(int mode, double a, double b,
                       char *out_str, int out_sz, char *err_out, int err_sz);
int mth_solve_interval_all(int mode, double a, double b,
                           char *int_out, int int_sz,
                           char *ineq_out, int ineq_sz,
                           char *set_out, int set_sz,
                           char *err_out, int err_sz);
int mth_solve_compound(double P, double r, double n, double t,
                       double *A_out, double *I_out, char *err_out, int err_sz);
int mth_solve_log_base(double a, double x,
                       double *y_out, char *err_out, int err_sz);
int mth_solve_exp_gen(double a, double p, double q, double b, double r, double s,
                      double *x_out, char *err_out, int err_sz);
int mth_solve_exp_gen_ex(double a, double p, double q, double b, double r, double s,
                         double *x_out, int *denom_sign_out,
                         char *err_out, int err_sz);
int mth_solve_log_eq(double b, double a, double c, double k,
                     double *x_out, char *err_out, int err_sz);
int mth_solve_log_eq2(double a, double c, double d, double e,
                      double *x_out, double *arg_out, int *is_extraneous_out,
                      char *err_out, int err_sz);
int mth_solve_log_findb(double n, double y,
                        double *x_out, char *err_out, int err_sz);
int mth_trig6_sign_ok(int func_id, int quad, double val);
int mth_solve_trig6(int func_id, int quad, double val,
                    Trig6Res *res, char *err_out, int err_sz);
int mth_solve_trig_angle(double deg, TrigAngleRes *res,
                         char *err_out, int err_sz);
int mth_solve_trig_eq(int func_id, double a, double b, double c,
                      TrigEqRes *res, char *err_out, int err_sz);
int mth_solve_trig_eq_quad(int func_id, double a, double b, double c,
                           TrigEqQuadRes *res, char *err_out, int err_sz);
int mth_solve_parabola_direct_v(double A, double M, double B,
                                ParabolaRes *res, char *err_out, int err_sz);
int mth_solve_parabola_direct_h(double A, double M, double B,
                                ParabolaRes *res, char *err_out, int err_sz);
int mth_solve_parabola_std_v(double h, double k, double val_4c,
                             ParabolaRes *res, char *err_out, int err_sz);
int mth_solve_parabola_std_h(double h, double k, double val_4c,
                             ParabolaRes *res, char *err_out, int err_sz);
int mth_solve_parabola_gen_v(double a, double b, double c,
                             ParabolaRes *res, char *eq_out, int eq_sz,
                             char *err_out, int err_sz);
int mth_solve_parabola_gen_h(double a, double b, double c,
                             ParabolaRes *res, char *eq_out, int eq_sz,
                             char *err_out, int err_sz);
int mth_solve_parabola_rev(double h, double k, double fx, double fy,
                           ParabolaRes *res, char *eq_out, int eq_sz,
                           char *err_out, int err_sz);
int mth_solve_parabola_vdir(double h, double k, double d, int is_horiz,
                            ParabolaRes *res, char *eq_out, int eq_sz,
                            char *err_out, int err_sz);
int mth_solve_disc(double x0, double a1, double b1, double a2, double b2,
                   DiscRes *res, char *err_out, int err_sz);
int mth_solve_disc_rat(double x0, double p, double q, double r, double a, double b,
                       DiscRatRes *res, char *err_out, int err_sz);
int mth_solve_disc_rat_quad(int has_x0, double x0,
                            double p, double q, double r,
                            double a, double b, double c,
                            DiscRatQuadRes *res, char *err_out, int err_sz);
int mth_solve_evenodd(double a5, double a4, double a3, double a2, double a1, double a0,
                      EvenOddRes *res, char *err_out, int err_sz);
int mth_solve_inv_zero(double a, double b,
                       InvZeroRes *res, char *err_out, int err_sz);
int mth_solve_inv_rat(double a, double b, double c, double d,
                      InvRatRes *res, char *err_out, int err_sz);
int mth_solve_inv_root(double a, double b, double c,
                       InvRootRes *res, char *err_out, int err_sz);
int mth_solve_inv_pow(double a, double n, double c,
                      InvPowRes *res, char *err_out, int err_sz);
int mth_solve_comp(double a, double b, double c, double m, double n, double x0,
                   CompRes *res, char *err_out, int err_sz);
int mth_solve_comp_lq(double m, double n, double a, double b, double c, double x0,
                      CompRes *res, char *err_out, int err_sz);
int mth_solve_comp_pl(double a, double p, double c, double m, double n, double x0,
                      CompRes *res, char *err_out, int err_sz);

/* Unified string-input UI entry point. Writes directly into caller's static *out.
   two_col: 0 = single line, 1 = equal 2-col trig grid, 2 = left ASCII + right label.
   mode_sel: interval mode (1..10) | trig6 func (0..5) | trig_eq func (0..2)
   quad_sel: quadrant (1..4) for TOOL_TRIG6 */
void mth_solve_ui_lang(int tool_id, const char inputs[MTH_MAX_VARS][18],
                       int mode_sel, int quad_sel, int exact_mode, int is_ar,
                       MathSolveOut *out);
void mth_solve_ui(int tool_id, const char inputs[MTH_MAX_VARS][18],
                  int mode_sel, int quad_sel, MathSolveOut *out);

#endif /* MTHSOLV_MATH_SOLVER_H */
