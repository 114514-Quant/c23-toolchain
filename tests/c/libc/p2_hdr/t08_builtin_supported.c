// FEATURES: lang.gnu.builtins
// ORACLE: none
/* t08 — every name __has_builtin reports as true must be callable: for each
 * name in the compiler's builtin table there is a live call below whose
 * result is checked.  ORACLE: none — the name set is this compiler's own
 * __has_builtin behavior (gcc 13 implements a superset, e.g. the `ll`
 * forms, so a gcc run would take different #if branches); the call results
 * themselves are GCC-compatible semantics, but the test as a whole asserts
 * our own contract.  (__has_builtin is a preprocessor construct, so the
 * name checks are #if checks; the calls below prove each name compiles.) */
#include <stdarg.h>

#if !__has_builtin(__builtin_va_start)
#error "__builtin_va_start must be reported as a builtin"
#endif
#if !__has_builtin(__builtin_va_end)
#error "__builtin_va_end must be reported as a builtin"
#endif
#if !__has_builtin(__builtin_va_copy)
#error "__builtin_va_copy must be reported as a builtin"
#endif
#if !__has_builtin(__builtin_alloca)
#error "__builtin_alloca must be reported as a builtin"
#endif
#if !__has_builtin(__builtin_expect)
#error "__builtin_expect must be reported as a builtin"
#endif
#if !__has_builtin(__builtin_unreachable)
#error "__builtin_unreachable must be reported as a builtin"
#endif
#if !__has_builtin(__builtin_trap)
#error "__builtin_trap must be reported as a builtin"
#endif
#if !__has_builtin(__builtin_constant_p)
#error "__builtin_constant_p must be reported as a builtin"
#endif
#if !__has_builtin(__builtin_add_overflow)
#error "__builtin_add_overflow must be reported as a builtin"
#endif
#if !__has_builtin(__builtin_sub_overflow)
#error "__builtin_sub_overflow must be reported as a builtin"
#endif
#if !__has_builtin(__builtin_mul_overflow)
#error "__builtin_mul_overflow must be reported as a builtin"
#endif
#if !__has_builtin(__builtin_bswap16)
#error "__builtin_bswap16 must be reported as a builtin"
#endif
#if !__has_builtin(__builtin_bswap32)
#error "__builtin_bswap32 must be reported as a builtin"
#endif
#if !__has_builtin(__builtin_bswap64)
#error "__builtin_bswap64 must be reported as a builtin"
#endif
#if !__has_builtin(__builtin_clz)
#error "__builtin_clz must be reported as a builtin"
#endif
#if !__has_builtin(__builtin_ctz)
#error "__builtin_ctz must be reported as a builtin"
#endif
#if !__has_builtin(__builtin_popcount)
#error "__builtin_popcount must be reported as a builtin"
#endif
#if !__has_builtin(__builtin_inf)
#error "__builtin_inf must be reported as a builtin"
#endif
#if !__has_builtin(__builtin_inff)
#error "__builtin_inff must be reported as a builtin"
#endif
#if !__has_builtin(__builtin_infl)
#error "__builtin_infl must be reported as a builtin"
#endif
#if !__has_builtin(__builtin_huge_val)
#error "__builtin_huge_val must be reported as a builtin"
#endif
#if !__has_builtin(__builtin_huge_valf)
#error "__builtin_huge_valf must be reported as a builtin"
#endif
#if !__has_builtin(__builtin_huge_vall)
#error "__builtin_huge_vall must be reported as a builtin"
#endif
#if !__has_builtin(__builtin_nan)
#error "__builtin_nan must be reported as a builtin"
#endif
#if !__has_builtin(__builtin_nanf)
#error "__builtin_nanf must be reported as a builtin"
#endif
#if !__has_builtin(__builtin_nanl)
#error "__builtin_nanl must be reported as a builtin"
#endif
#if !__has_builtin(__builtin_nans)
#error "__builtin_nans must be reported as a builtin"
#endif
#if !__has_builtin(__builtin_nansf)
#error "__builtin_nansf must be reported as a builtin"
#endif
#if !__has_builtin(__builtin_nansl)
#error "__builtin_nansl must be reported as a builtin"
#endif

static int vsum(int n, ...) {
    va_list ap, bp;
    va_start(ap, n);            /* __builtin_va_start */
    int s = va_arg(ap, int);    /* first argument */
    va_copy(bp, ap);            /* __builtin_va_copy: copy after one read */
    s += va_arg(bp, int);       /* second argument */
    va_end(bp);                 /* __builtin_va_end */
    va_end(ap);
    return s;
}

int main(void) {
    if (vsum(2, 3, 4) != 7)
        return 100;

    char *p = __builtin_alloca(4);
    p[0] = 7;
    if (p[0] != 7)
        return 101;

    if (__builtin_expect(1, 1) != 1)
        return 102;

    if (__builtin_constant_p(1) != 1)
        return 103;

    if (0) {                    /* never executed; must still compile */
        __builtin_unreachable();
        __builtin_trap();
    }

    int r;
    if (__builtin_add_overflow(1, 2, &r) || r != 3)
        return 104;
    if (__builtin_sub_overflow(1, 2, &r) || r != -1)
        return 105;
    if (__builtin_mul_overflow(3, 4, &r) || r != 12)
        return 106;

    if (__builtin_bswap16(0x1234) != 0x3412)
        return 107;
    if (__builtin_bswap32(0x12345678u) != 0x78563412u)
        return 108;
    if (__builtin_bswap64(0x123456789abcdef0ull) != 0xf0debc9a78563412ull)
        return 109;

    if (__builtin_clz(1u) != 31 || __builtin_ctz(8u) != 3 ||
        __builtin_popcount(7u) != 3)
        return 110;

    if (!(__builtin_inf() > 1e308))
        return 111;
    if (!(__builtin_inff() > 1e38f))
        return 112;
    if (!(__builtin_infl() > 0.0L))
        return 113;
    if (!(__builtin_huge_val() > 1e308))
        return 114;
    if (!(__builtin_huge_valf() > 1e38f))
        return 115;
    if (!(__builtin_huge_vall() > 0.0L))
        return 116;

    volatile double a = __builtin_nan(""), b = __builtin_nan("");
    if (!(a != b))
        return 117;
    volatile float af = __builtin_nanf(""), bf = __builtin_nanf("");
    if (!(af != bf))
        return 118;
    volatile long double al = __builtin_nanl(""), bl = __builtin_nanl("");
    if (!(al != bl))
        return 119;
    volatile double ca = __builtin_nans(""), cb = __builtin_nans("");
    if (!(ca != cb))
        return 120;
    volatile float cf = __builtin_nansf(""), cff = __builtin_nansf("");
    if (!(cf != cff))
        return 121;
    volatile long double cl = __builtin_nansl(""), cll = __builtin_nansl("");
    if (!(cl != cll))
        return 122;

    return 0;
}
