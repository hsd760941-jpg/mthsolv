#ifndef MTHSOLV_MATH_SOLVER_H
#define MTHSOLV_MATH_SOLVER_H

#define MTH_TOOL_COUNT   13
#define MTH_MAX_VARS      6
#define MTH_MAX_RES_ROWS  6
#define MTH_PI            3.14159265358979323846

enum {
    TOOL_SECANT    = 0,  /* [ف1] متوسط معدل التغير (نقطتان) */
    TOOL_POLY      = 1,  /* [ف1] كثيرة الحدود (تعويض/تماثل/تغير) */
    TOOL_QUAD      = 2,  /* [ف1] المعادلة التربيعية + العظمى/الصغرى */
    TOOL_INTERVAL  = 3,  /* [ف1] محوّل الفترات ومجال الجذر */
    TOOL_COMPOUND  = 4,  /* [ف2] الربح المركب */
    TOOL_LOG       = 5,  /* [ف2] لوغاريتم بأي أساس */
    TOOL_EXP_GEN   = 6,  /* [ف2] معادلة أسية شاملة */
    TOOL_LOG_EQ    = 7,  /* [ف2] معادلة لوغاريتمية */
    TOOL_TRIG6     = 8,  /* [ف3] الدوال المثلثية الـ6 + ضعف الزاوية */
    TOOL_TRIG_EQ   = 9,  /* [ف3] حل المعادلة المثلثية */
    TOOL_PARAB_V   = 10, /* [ف4] القطع المكافئ الرأسي (إدخال مباشر) */
    TOOL_PARAB_H   = 11, /* [ف4] القطع المكافئ الأفقي (إدخال مباشر) */
    TOOL_PARAB_REV = 12  /* [ف4] إيجاد معادلة القطع (الرأس والبؤرة) */
};

enum {
    TRIG_SIN = 0,
    TRIG_COS = 1,
    TRIG_TAN = 2,
    TRIG_CSC = 3,
    TRIG_SEC = 4,
    TRIG_COT = 5
};

enum {
    TEQ_SIN = 0,
    TEQ_COS = 1,
    TEQ_TAN = 2
};

typedef struct {
    const char *sym;
    const char *label_ar;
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
    char lines_left[MTH_MAX_RES_ROWS][56];
    char lines_right[MTH_MAX_RES_ROWS][56];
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
    double vals[6];     /* sin, cos, tan, csc, sec, cot */
    int defined[6];
    double sin_2t;
    double cos_2t;
    double tan_2t;
    int tan2t_defined;
} Trig6Res;

typedef struct {
    double rhs_val;
    int count;          /* 0, 1, or 2 solutions in [0, 360) */
    double sol[2];
} TrigEqRes;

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

const MathToolDef *mth_get_tool(int tool_id);
const char *mth_trig_name(int func_id);
const char *mth_teq_name(int func_id);
const char *mth_interval_mode_desc(int mode);

/* Numeric core API (1 = ok, 0 = error). */
int mth_solve_secant(double x1, double y1, double x2, double y2,
                     double *m_out, char *err_out, int err_sz);
int mth_solve_poly(double a, double b, double c, double d,
                   double x1, int has_x2, double x2,
                   PolyRes *res, char *err_out, int err_sz);
int mth_solve_quad(double a, double b, double c,
                   QuadRes *res, char *err_out, int err_sz);
int mth_solve_interval(int mode, double a, double b,
                       char *out_str, int out_sz, char *err_out, int err_sz);
int mth_solve_compound(double P, double r, double n, double t,
                       double *A_out, double *I_out, char *err_out, int err_sz);
int mth_solve_log_base(double a, double x,
                       double *y_out, char *err_out, int err_sz);
int mth_solve_exp_gen(double a, double p, double q, double b, double r, double s,
                      double *x_out, char *err_out, int err_sz);
int mth_solve_log_eq(double b, double a, double c, double k,
                     double *x_out, char *err_out, int err_sz);
int mth_solve_trig6(int func_id, int quad, double val,
                    Trig6Res *res, char *err_out, int err_sz);
int mth_solve_trig_eq(int func_id, double a, double b, double c,
                      TrigEqRes *res, char *err_out, int err_sz);
int mth_solve_parabola_direct_v(double A, double M, double B,
                                ParabolaRes *res, char *err_out, int err_sz);
int mth_solve_parabola_direct_h(double A, double M, double B,
                                ParabolaRes *res, char *err_out, int err_sz);
int mth_solve_parabola_rev(double h, double k, double fx, double fy,
                           ParabolaRes *res, char *eq_out, int eq_sz,
                           char *err_out, int err_sz);

/* Unified string-input UI entry point. Writes directly into caller's static *out.
   mode_sel: interval mode (1..10) | trig6 func (0..5) | trig_eq func (0..2)
   quad_sel: quadrant (1..4) for TOOL_TRIG6 */
void mth_solve_ui(int tool_id, const char inputs[MTH_MAX_VARS][18],
                  int mode_sel, int quad_sel, MathSolveOut *out);

#endif /* MTHSOLV_MATH_SOLVER_H */
