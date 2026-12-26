/* fmod.c — C23 fmod (7.12.10.1), remainder (7.12.10.2) and remquo
 * (7.12.10.3).  The remainder is computed by exact integer reduction of the
 * mantissas, so the result is always exact. */
#include "fpbits.h"
#include "fenv_internal.h"
#include <math.h>

/* ---------------- double ---------------- */

static double compose_d(unsigned long long m, int e, int sign)
{
    unsigned long long M, F, rem, half;
    union c23_f64bits z;
    int k, E, sh;

    if (m == 0)
        return sign ? -0.0 : 0.0;
    k = 63;
    while ((m & (1ULL << k)) == 0)
        k--;                                    /* k <= 52: m < 2^53 */
    E = e + k + 1023;
    M = m << (52 - k);                          /* 53-bit mantissa */
    if (E >= 2047)
        return sign ? -__builtin_huge_val() : __builtin_huge_val();
    if (E > 0) {
        z.u = ((unsigned long long)sign << 63) | ((unsigned long long)E << 52)
            | (M & 0x000FFFFFFFFFFFFFull);
        return z.f;
    }
    sh = 1 - E;                                 /* subnormal, sh >= 1 */
    if (sh >= 54)
        return sign ? -0.0 : 0.0;
    F = M >> sh;
    rem = M & ((1ULL << sh) - 1);
    half = 1ULL << (sh - 1);
    if (rem > half || (rem == half && (F & 1)))
        F++;
    if (F == 0)
        return sign ? -0.0 : 0.0;
    if (F >= (1ULL << 52))                      /* rounded up to min normal */
        return sign ? -0x1p-1022 : 0x1p-1022;
    z.u = ((unsigned long long)sign << 63) | F;
    return z.f;
}

static double fmod_core_d(double x, double y, int want_quo, int *quo)
{
    union { double f; unsigned long long u; } bx, by;
    unsigned long long Mx, My, r;
    int ex, ey, d, i, sx, sy, qm, bit, adj;

    if (fpclassify(x) == FP_NAN || fpclassify(y) == FP_NAN) {
        if (quo) *quo = 0;
        return x + y;
    }
    if (fpclassify(x) == FP_INFINITE || y == 0.0) {
        if (quo) *quo = 0;
        return __builtin_nan("");
    }
    if (fpclassify(y) == FP_INFINITE || x == 0.0) {
        if (quo) *quo = 0;
        return x;
    }
    bx.f = x;
    by.f = y;
    sx = (int)(bx.u >> 63);
    sy = (int)(by.u >> 63);
    Mx = bx.u & 0x000FFFFFFFFFFFFFull;
    ex = (int)((bx.u >> 52) & 0x7FF);
    My = by.u & 0x000FFFFFFFFFFFFFull;
    ey = (int)((by.u >> 52) & 0x7FF);
    if (ex == 0) {
        ex = -1074;
    } else {
        Mx |= 1ULL << 52;
        ex -= 1075;
    }
    if (ey == 0) {
        ey = -1074;
    } else {
        My |= 1ULL << 52;
        ey -= 1;
        ey -= 1074;
    }
    while (Mx < (1ULL << 52)) { Mx <<= 1; ex--; }
    while (My < (1ULL << 52)) { My <<= 1; ey--; }
    d = ex - ey;
    if (d < 0) {
        if (quo) *quo = 0;
        return x;                               /* |x| < |y| */
    }
    /* exact reduction: (Mx * 2^d) mod My, tracking quotient bits mod 128 */
    qm = 0;
    r = Mx;
    for (i = 0; i < d; i++) {
        bit = 0;
        if (r >= My) { r -= My; bit = 1; }
        qm = ((qm << 1) | bit) & 0x7F;
        r <<= 1;
    }
    bit = 0;
    if (r >= My) { r -= My; bit = 1; }
    qm = ((qm << 1) | bit) & 0x7F;
    if (!want_quo)
        return compose_d(r, ey, sx);
    adj = 0;
    if (2 * r > My || (2 * r == My && (qm & 1))) {
        r = My - r;
        adj = 1;
    }
    if (quo != 0) {
        int q = (qm + adj) & 0x7F;
        *quo = (sx ^ sy) ? -q : q;
    }
    return compose_d(r, ey, sx ^ adj);
}

double fmod(double x, double y) { return fmod_core_d(x, y, 0, 0); }
double remainder(double x, double y) { return fmod_core_d(x, y, 1, 0); }
double remquo(double x, double y, int *quo) { return fmod_core_d(x, y, 1, quo); }

/* ---------------- 32-bit ---------------- */

static float compose_f(unsigned int m, int e, int sign)
{
    union { float f; unsigned int u; } z;
    unsigned int M, F, rem, half;
    int k, E, sh;

    if (m == 0)
        return sign ? -0.0f : 0.0f;
    k = 31;
    while ((m & (1u << k)) == 0)
        k--;                                    /* k <= 23: m < 2^24 */
    E = e + k + 127;
    M = m << (23 - k);
    if (E >= 255)
        return sign ? -__builtin_huge_valf() : __builtin_huge_valf();
    if (E > 0) {
        z.u = ((unsigned int)sign << 31) | ((unsigned int)E << 23)
            | (M & 0x007FFFFFu);
        return z.f;
    }
    sh = 1 - E;                                 /* subnormal, sh >= 1 */
    if (sh >= 25)
        return sign ? -0.0f : 0.0f;
    F = M >> sh;
    rem = M & ((1u << sh) - 1);
    half = 1u << (sh - 1);
    if (rem > half || (rem == half && (F & 1)))
        F++;
    if (F == 0)
        return sign ? -0.0f : 0.0f;
    if (F >= (1u << 23))                        /* rounded up to min normal */
        return sign ? -0x1p-126f : 0x1p-126f;
    z.u = ((unsigned int)sign << 31) | F;
    return z.f;
}

static float fmod_core_f(float x, float y, int want_quo, int *quo)
{
    union { float f; unsigned int u; } bx, by;
    unsigned int Mx, My, r;
    int ex, ey, d, i, sx, sy, qm, bit, adj;

    if (fpclassify(x) == FP_NAN || fpclassify(y) == FP_NAN) {
        if (quo) *quo = 0;
        return x + y;
    }
    if (fpclassify(x) == FP_INFINITE || y == 0.0f) {
        if (quo) *quo = 0;
        return __builtin_nanf("");
    }
    if (fpclassify(y) == FP_INFINITE || x == 0.0f) {
        if (quo) *quo = 0;
        return x;
    }
    bx.f = x;
    by.f = y;
    sx = (int)(bx.u >> 31);
    sy = (int)(by.u >> 31);
    Mx = bx.u & 0x007FFFFFu;
    ex = (bx.u >> 23) & 0xFF;
    My = by.u & 0x007FFFFFu;
    ey = (by.u >> 23) & 0xFF;
    if (ex == 0) {
        ex = -149;
    } else {
        Mx |= 1u << 23;
        ex -= 150;
    }
    if (ey == 0) {
        ey = -149;
    } else {
        My |= 1u << 23;
        ey -= 150;
    }
    while (Mx < (1u << 23)) { Mx <<= 1; ex--; }
    while (My < (1u << 23)) { My <<= 1; ey--; }
    d = ex - ey;
    if (d < 0) {
        if (quo) *quo = 0;
        return x;                               /* |x| < |y| */
    }
    /* exact reduction: (Mx * 2^d) mod My, tracking quotient bits mod 128 */
    qm = 0;
    r = Mx;
    for (i = 0; i < d; i++) {
        bit = 0;
        if (r >= My) { r -= My; bit = 1; }
        qm = ((qm << 1) | bit) & 0x7F;
        r <<= 1;
    }
    bit = 0;
    if (r >= My) { r -= My; bit = 1; }
    qm = ((qm << 1) | bit) & 0x7F;
    if (!want_quo)
        return compose_f(r, ey, sx);
    adj = 0;
    if (2 * r > My || (2 * r == My && (qm & 1))) {
        r = My - r;
        adj = 1;
    }
    if (quo != 0) {
        int q = (qm + adj) & 0x7F;
        *quo = (sx ^ sy) ? -q : q;
    }
    return compose_f(r, ey, sx ^ adj);
}

float fmodf(float x, float y) { return fmod_core_f(x, y, 0, 0); }
float remainderf(float x, float y) { return fmod_core_f(x, y, 1, 0); }
float remquof(float x, float y, int *quo) { return fmod_core_f(x, y, 1, quo); }

/* ---------------- long double (x87 80-bit) ---------------- */

static long double compose_l(unsigned long long m, int e, int sign)
{
    union { long double f; unsigned short w[8]; } z;
    unsigned long long M, F, rem, half;
    int k, E, sh, i;

    for (i = 0; i < 8; i++) z.w[i] = 0;
    if (m == 0)
        return sign ? -0.0L : 0.0L;
    k = 63;
    while ((m & (1ULL << k)) == 0)
        k--;                                    /* k <= 63: m < 2^64 */
    E = e + k + 16383;
    M = m << (63 - k);                          /* 64-bit mantissa */
    if (E >= 0x7FFF)
        return sign ? -__builtin_huge_vall() : __builtin_huge_vall();
    if (E > 0) {
        z.w[0] = (unsigned short)M;
        z.w[1] = (unsigned short)(M >> 16);
        z.w[2] = (unsigned short)(M >> 32);
        z.w[3] = (unsigned short)(M >> 48);
        z.w[4] = ((unsigned short)sign << 15) | (unsigned short)E;
        return z.f;
    }
    /* subnormal: value = m * 2^e = F * 2^-16445 */
    sh = 1 - E;
    if (sh >= 66)
        return sign ? -0.0L : 0.0L;
    F = M >> sh;
    rem = M & ((1ULL << sh) - 1);
    half = 1ULL << (sh - 1);
    if (rem > half || (rem == half && (F & 1)))
        F++;
    if (F == 0)
        return sign ? -0.0L : 0.0L;
    if (F >= (1ULL << 63))                      /* rounded up to min normal */
        return sign ? -0x1p-16382L : 0x1p-16382L;
    z.w[0] = (unsigned short)F;
    z.w[1] = (unsigned short)(F >> 16);
    z.w[2] = (unsigned short)(F >> 32);
    z.w[3] = (unsigned short)(F >> 48);
    z.w[4] = (unsigned short)sign << 15;
    return z.f;
}

static long double fmod_core_l(long double x, long double y, int want_quo, int *quo)
{
    union { long double f; unsigned short w[8]; } bx, by;
    unsigned long long Mx, My, r;
    int ex, ey, d, i, sx, sy, qm, bit, adj;

    if (fpclassify(x) == FP_NAN || fpclassify(y) == FP_NAN) {
        if (quo) *quo = 0;
        return x + y;
    }
    if (fpclassify(x) == FP_INFINITE || y == 0.0L) {
        if (quo) *quo = 0;
        return __builtin_nanl("");
    }
    if (fpclassify(y) == FP_INFINITE || x == 0.0L) {
        if (quo) *quo = 0;
        return x;
    }
    bx.f = x;
    by.f = y;
    sx = (int)(bx.w[4] >> 15);
    sy = (int)(by.w[4] >> 15);
    Mx = (unsigned long long)bx.w[0]
       | ((unsigned long long)bx.w[1] << 16)
       | ((unsigned long long)bx.w[2] << 32)
       | ((unsigned long long)bx.w[3] << 48);
    My = (unsigned long long)by.w[0]
       | ((unsigned long long)by.w[1] << 16)
       | ((unsigned long long)by.w[2] << 32)
       | ((unsigned long long)by.w[3] << 48);
    ex = (int)(bx.w[4] & 0x7FFF);
    ey = (int)(by.w[4] & 0x7FFF);
    if (ex == 0) {
        ex = -16445;
    } else {
        ex -= 16446;
    }
    if (ey == 0) {
        ey = -16445;
    } else {
        ey -= 16446;
    }
    /* normalize to [2^62, 2^63) so the reduction loop's `r <<= 1`
       cannot overflow a 64-bit mantissa */
    while (Mx < (1ULL << 62)) { Mx <<= 1; ex--; }
    while (Mx >= (1ULL << 63)) { Mx >>= 1; ex++; }
    while (My < (1ULL << 62)) { My <<= 1; ey--; }
    while (My >= (1ULL << 63)) { My >>= 1; ey++; }
    d = ex - ey;
    if (d < 0) {
        if (quo) *quo = 0;
        return x;                               /* |x| < |y| */
    }
    /* exact reduction: (Mx * 2^d) mod My, tracking quotient bits mod 128 */
    qm = 0;
    r = Mx;
    for (i = 0; i < d; i++) {
        bit = 0;
        if (r >= My) { r -= My; bit = 1; }
        qm = ((qm << 1) | bit) & 0x7F;
        r <<= 1;
    }
    if (r >= My) {
        r -= My;
        qm = ((qm << 1) | 1) & 0x7F;
    } else {
        qm = (qm << 1) & 0x7F;
    }
    if (!want_quo)
        return compose_l(r, ey, sx);
    adj = 0;
    if (r > My - r || (r == My - r && (qm & 1))) {
        r = My - r;
        adj = 1;
    }
    if (quo != 0) {
        int q = (qm + adj) & 0x7F;
        *quo = (sx ^ sy) ? -q : q;
    }
    return compose_l(r, ey, sx ^ adj);
}

long double fmodl(long double x, long double y) { return fmod_core_l(x, y, 0, 0); }
long double remainderl(long double x, long double y) { return fmod_core_l(x, y, 1, 0); }
long double remquol(long double x, long double y, int *quo)
{
    return fmod_core_l(x, y, 1, quo);
}
