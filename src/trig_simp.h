#ifndef MTHSOLV_TRIG_SIMP_H
#define MTHSOLV_TRIG_SIMP_H

#define TS_MAX_EXPR 96

typedef struct {
    int    ok;          /* 1 = valid eval, 0 = syntax/domain error */
    int    matched;     /* 1 = canonical symbolic match, 0 = numeric fallback */
    char   sym_out[40]; /* pure-LTR symbolic form using theta (\xCE\xB8) and sup2 (\xC2\xB2) */
    double val_37;      /* numeric value at 37 deg (for fallback) */
    char   err_ar[64];  /* pure Arabic error message */
} TrigSimpRes;

/* Evaluate trig expression at angle `deg` (degrees).
   Returns 1 on success, 0 on syntax error or singularity. */
int trig_simp_eval(const char *expr, double deg, double *out_val);

/* Simplify trig expression symbolically via 3-angle matching. */
void trig_simp_solve(const char *expr, TrigSimpRes *res);

#endif /* MTHSOLV_TRIG_SIMP_H */
