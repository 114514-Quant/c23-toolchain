/* ORACLE: glibc 2.34 (FLT_EVAL_METHOD == 0 on x86-64 with SSE) */
// FEATURES: libc.math.float_t libc.math.double_t libc.math.fabs libc.math.fabsf libc.math.fabsl
#include <math.h>
// EXIT: 0
int main(void) {
    /* with __FLT_EVAL_METHOD__ == 0, float_t is float and double_t is double */
    if (sizeof(float_t) != sizeof(float)) return 1;
    if (sizeof(double_t) != sizeof(double)) return 2;

    /* float_t arithmetic stays float-width */
    {
        float_t a = 1.0f;
        double_t b = 1.0;
        if (sizeof(a + a) != sizeof(float_t)) return 3;
        if (sizeof(b + b) != sizeof(double_t)) return 4;
    }

    /* fabs family */
    if (fabs(-3.0) != 3.0) return 5;
    if (fabs(3.0) != 3.0) return 6;
    if (fabs(-0.0) != 0.0) return 7;
    if (signbit(fabs(-0.0))) return 8;
    if (fabs(-INFINITY) != INFINITY) return 9;
    if (!isnan(fabs(NAN))) return 10;
    if (fabsf(-2.5f) != 2.5f) return 11;
    if (fabsl(-2.5L) != 2.5L) return 12;
    if (fabsl(-0.0L) != 0.0L) return 13;
    return 0;
}
