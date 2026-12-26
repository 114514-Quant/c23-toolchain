/* u64 -> double under each fesetround mode: 2^63+1 is not representable and
   the f64 spacing at 2^63 is 2048, so the mode decides the result.  The
   u64ToF64 bit-split must honor MXCSR, not hard-code round-to-nearest. */
// FEATURES: libc.fenv.fesetround libc.fenv.FE_TONEAREST libc.fenv.FE_UPWARD libc.fenv.FE_DOWNWARD libc.fenv.FE_TOWARDZERO lang.type.float-conv
#include <fenv.h>
volatile unsigned long long v = 9223372036854775809ULL;    /* 2^63+1 */
volatile unsigned long long vtie = 9223372036854776832ULL; /* 2^63+1024: tie */
int main(void) {
    volatile double d;
    if (fesetround(FE_TONEAREST)) return 1;
    d = v; if (d != 0x1p63) return 2;
    d = vtie; if (d != 0x1p63) return 3;               /* ties to even */
    if (fesetround(FE_UPWARD)) return 4;
    d = v; if (d != 0x1.0000000000001p63) return 5;    /* 2^63+2048 */
    d = vtie; if (d != 0x1.0000000000001p63) return 6;
    if (fesetround(FE_DOWNWARD)) return 7;
    d = v; if (d != 0x1p63) return 8;
    d = vtie; if (d != 0x1p63) return 9;
    if (fesetround(FE_TOWARDZERO)) return 10;
    d = v; if (d != 0x1p63) return 11;
    if (fesetround(FE_TONEAREST)) return 12;
    return 0;
}
