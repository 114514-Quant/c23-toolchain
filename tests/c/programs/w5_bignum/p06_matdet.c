// p06_matdet.c -- matrix operations: multiply, transpose, powers and
// fraction-free (Bareiss) determinants on small integer matrices.
// Includes the Fibonacci recurrence as a 2x2 matrix power and the
// det(A*B) = det(A)*det(B) check.
//
// FEATURES: lang.prog.numeric lang.decl.struct lang.decl.array-declarator
// FEATURES: lang.init.array lang.init.struct lang.expr.arith
// FEATURES: lang.expr.member lang.stmt.for lang.stmt.if lang.stmt.return
// FEATURES: lang.func.definition lang.expr.subscript lang.expr.cast
// MODE: run
// EXIT: 0
// ORACLE: any

#include <stdio.h>

#define N 5

typedef struct {
    int n;
    long long a[N][N];
} Mat;

static Mat mat_mul(Mat x, Mat y) {
    Mat r;
    r.n = x.n;
    for (int i = 0; i < r.n; i++)
        for (int j = 0; j < r.n; j++) {
            long long s = 0;
            for (int k = 0; k < r.n; k++)
                s += x.a[i][k] * y.a[k][j];
            r.a[i][j] = s;
        }
    return r;
}

static Mat mat_pow(Mat m, int e) {
    Mat r = m;
    for (int i = 1; i < e; i++)
        r = mat_mul(r, m);
    return r;
}

static Mat mat_transpose(Mat m) {
    Mat r;
    r.n = m.n;
    for (int i = 0; i < m.n; i++)
        for (int j = 0; j < m.n; j++)
            r.a[i][j] = m.a[j][i];
    return r;
}

/* fraction-free Gaussian elimination; m is destroyed */
static long long det_bareiss(Mat m) {
    int n = m.n;
    long long sign = 1, prev = 1;
    for (int k = 0; k < n - 1; k++) {
        if (m.a[k][k] == 0) {
            int piv = -1;
            for (int i = k + 1; i < n; i++)
                if (m.a[i][k] != 0) {
                    piv = i;
                    break;
                }
            if (piv < 0)
                return 0;
            for (int j = 0; j < n; j++) {
                long long t = m.a[k][j];
                m.a[k][j] = m.a[piv][j];
                m.a[piv][j] = t;
            }
            sign = -sign;
        }
        for (int i = k + 1; i < n; i++)
            for (int j = k + 1; j < n; j++)
                m.a[i][j] =
                    (m.a[i][j] * m.a[k][k] - m.a[i][k] * m.a[k][j]) / prev;
        prev = m.a[k][k];
    }
    return sign * m.a[n - 1][n - 1];
}

static long long trace(Mat m) {
    long long s = 0;
    for (int i = 0; i < m.n; i++)
        s += m.a[i][i];
    return s;
}

int main(void) {
    /* Fibonacci via [[1,1],[1,0]]^n */
    Mat f = {2, {{1, 1}, {1, 0}}};
    Mat f40 = mat_pow(f, 40);
    printf("F(40)=%lld F(41)=%lld\n", f40.a[0][1], f40.a[0][0]);

    /* a 3x3 and a 4x4 test matrix */
    Mat a = {3, {{2, -1, 3}, {1, 0, 2}, {4, 1, -1}}};
    Mat b = {4, {{3, 1, 0, 2}, {1, 4, 2, 0}, {0, 1, 5, 1}, {2, 0, 1, 3}}};
    printf("det(a)=%lld det(b)=%lld\n", det_bareiss(a), det_bareiss(b));

    /* det(A*B) = det(A)*det(B) */
    Mat a2 = {3, {{2, -1, 3}, {1, 0, 2}, {4, 1, -1}}};
    Mat c = {3, {{1, 2, 0}, {3, 0, 1}, {0, 1, 2}}};
    Mat ab = mat_mul(a2, c);
    long long lhs = det_bareiss(ab);
    long long rhs = det_bareiss(a2) * det_bareiss(c);
    printf("det(ab)=%lld det(a)*det(b)=%lld %s\n", lhs, rhs,
           lhs == rhs ? "ok" : "MISMATCH");

    /* transpose: trace is invariant, det is invariant */
    Mat b4 = {4, {{3, 1, 0, 2}, {1, 4, 2, 0}, {0, 1, 5, 1}, {2, 0, 1, 3}}};
    Mat bt = mat_transpose(b4);
    printf("trace %s det %s\n",
           trace(b4) == trace(bt) ? "ok" : "MISMATCH",
           det_bareiss(b4) == det_bareiss(bt) ? "ok" : "MISMATCH");

    /* (A*B)^2 = A*B*A*B */
    Mat ab2 = mat_pow(ab, 2);
    Mat abab = mat_mul(mat_mul(a2, c), mat_mul(a2, c));
    int pow_ok = 1;
    for (int i = 0; i < 3 && pow_ok; i++)
        for (int j = 0; j < 3 && pow_ok; j++)
            if (ab2.a[i][j] != abab.a[i][j])
                pow_ok = 0;
    printf("matrix power %s\n", pow_ok ? "ok" : "MISMATCH");
    return 0;
}
