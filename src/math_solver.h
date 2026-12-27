#ifndef MTHSOLV_MATH_SOLVER_H
#define MTHSOLV_MATH_SOLVER_H

#define MTH_TOOL_COUNT   8
#define MTH_MAX_VARS     6
#define MTH_MAX_RES_ROWS 6

enum {
    TOOL_POLY = 0,       /* [ف1] تعويض كثيرة حدود ومعدل التغير */
    TOOL_COMPOUND = 1,   /* [ف2] الربح المركب */
    TOOL_EXP = 2,        /* [ف2] المعادلة الأسية */
    TOOL_LOG = 3,        /* [ف2] تغيير الأساس واللوغاريتم */
    TOOL_TRIG = 4,       /* [ف3] النسب المثلثية في أي ربع */
    TOOL_DOUBLE_ANG = 5, /* [ف3] ضعف الزاوية */
    TOOL_PARAB_V = 6,    /* [ف4] القطع المكافئ الرأسي */
    TOOL_PARAB_H = 7     /* [ف4] القطع المكافئ الأفقي */
};

enum {
    TRIG_SIN = 0,
    TRIG_COS = 1,
    TRIG_TAN = 2,
    TRIG_SEC = 3
};

typedef struct {
    const char *sym;
    const char *label_ar;
    const char *unit;
} MathVarDef;

typedef struct {
    const char *chapter;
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
    int unknown_idx; /* -1 for multi-output tools */
    char lines_left[MTH_MAX_RES_ROWS][48];
    char lines_right[MTH_MAX_RES_ROWS][48];
} MathSolveOut;

/* Structured numeric result structs for unit tests & direct inspection */
typedef struct {
    double fx1;
    double fx2;
    double m_sec;
} PolyRes;

typedef struct {
    double vals[6];    /* sin, cos, tan, csc, sec, cot */
    int defined[6];    /* 1 if finite, 0 if undefined (div by 0) */
} TrigRes;

typedef struct {
    double cos_t;
    double sin_2t;
    double cos_2t;
    double tan_2t;
    int tan_defined;
} DoubleAngRes;

typedef struct {
    double c;
    double latus;
    double vx, vy;
    double fx, fy;
    double directrix;  /* y=dir for vertical, x=dir for horizontal */
    double axis;       /* x=axis for vertical, y=axis for horizontal */
    int dir_pos;       /* 1: up/right, 0: down/left */
    int is_horiz;      /* 0: vertical, 1: horizontal */
} ParabolaRes;

const MathToolDef *mth_get_tool(int tool_id);
const char *mth_trig_name(int func_id);

/* Numeric core API (0 = error, 1 = ok). err_out may be NULL. */
int mth_solve_poly(double a, double b, double c, double d, double x1, double x2,
                   PolyRes *res, char *err_out, int err_sz);
int mth_solve_compound(int unk, const double *vals, double *ans_out,
                       char *err_out, int err_sz);
int mth_solve_exp(int unk, const double *vals, double *ans_out,
                  char *err_out, int err_sz);
int mth_solve_log(int unk, const double *vals, double *ans_out,
                  char *err_out, int err_sz);
int mth_solve_trig(int func_id, int quad, double val,
                   TrigRes *res, char *err_out, int err_sz);
int mth_solve_double_angle(int quad, double sin_t,
                           DoubleAngRes *res, char *err_out, int err_sz);
int mth_solve_parabola_v(double h, double k, double val_4c,
                         ParabolaRes *res, char *err_out, int err_sz);
int mth_solve_parabola_h(double h, double k, double val_4c,
                         ParabolaRes *res, char *err_out, int err_sz);

/* Unified string-input UI entry point. Writes directly into caller's static *out. */
void mth_solve_ui(int tool_id, const char inputs[MTH_MAX_VARS][18],
                  int trig_func, int quad, MathSolveOut *out);

#endif /* MTHSOLV_MATH_SOLVER_H */
