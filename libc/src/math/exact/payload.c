/* payload.c — C23 NaN payload functions (7.12.11.21-23):
 * getpayload, setpayload, setpayloadsig.
 *
 * A quiet NaN carries its payload in the significand bits below the quiet
 * bit; a signaling NaN has a nonzero significand with the quiet bit clear.
 * The payload is validated numerically: a non-negative integer below
 * 2^(P-1), so it never collides with the quiet bit. */
#include "fpbits.h"
#include <math.h>

/* ---- double: 52-bit significand, quiet bit 51, payload < 2^51 ---- */

double getpayload(const double *x)
{
    union c23_f64bits z;
    z.f = *x;
    if ((z.u & 0x7FF0000000000000ULL) != 0x7FF0000000000000ULL ||
        (z.u & 0x000FFFFFFFFFFFFFULL) == 0)
        return -1.0;                            /* not a NaN */
    return (double)(z.u & 0x0007FFFFFFFFFFFFULL);
}

static int setp_d(double *res, double payload, int sig)
{
    unsigned long long m;
    union c23_f64bits q;

    if (!(payload >= 0.0) || payload >= 2251799813685248.0 /* 2^51 */)
        goto invalid;                           /* negative, NaN, inf or too large */
    if ((double)(unsigned long long)payload != payload)
        goto invalid;                           /* not integral */
    m = (unsigned long long)payload;
    if (sig) {
        if (m == 0)
            goto invalid;                       /* sNaN needs a nonzero payload */
        q.u = 0x7FF0000000000000ULL | m;        /* quiet bit clear */
    } else {
        q.u = 0x7FF8000000000000ULL | m;        /* quiet bit set */
    }
    *res = q.f;
    return 0;
invalid:
    *res = 0.0;
    return 1;
}

int setpayload(double *res, double payload)
{
    return setp_d(res, payload, 0);
}

int setpayloadsig(double *res, double payload)
{
    return setp_d(res, payload, 1);
}

/* ---- float: 23-bit significand, quiet bit 22, payload < 2^22 ---- */

float getpayloadf(const float *x)
{
    union c23_f32bits z;
    z.f = *x;
    if ((z.u & 0x7F800000u) != 0x7F800000u || (z.u & 0x007FFFFFu) == 0)
        return -1.0f;                           /* not a NaN */
    return (float)(z.u & 0x003FFFFFu);
}

int setpayloadf(float *res, float payload)
{
    unsigned int m;

    if (!(payload >= 0.0f) || payload >= 4194304.0f /* 2^22 */)
        return 1;
    if ((float)(unsigned int)payload != payload)
        return 1;                               /* not an integer */
    m = (unsigned int)payload;
    *res = __builtin_nanf("");
    {
        union c23_f32bits q;
        q.f = *res;
        q.u = 0x7FC00000u | m;
        *res = q.f;
    }
    return 0;
}

int setpayloadsigf(float *res, float payload)
{
    unsigned int m;
    union c23_f32bits q;

    if (!(payload >= 0.0f) || payload >= 4194304.0f || payload == 0.0f)
        return 1;
    if ((float)(unsigned int)payload != payload)
        return 1;
    m = (unsigned int)payload;
    q.u = 0x7F800000u | m;                      /* quiet bit clear, m != 0 */
    *res = q.f;
    return 0;
}

/* ---- long double (x87 80-bit): 64-bit significand, quiet bit 62,
 * payload < 2^62 ---- */

long double getpayloadl(const long double *x)
{
    union c23_f80bits z;
    unsigned long long m;
    z.f = *x;
    if ((z.w[4] & 0x7FFF) != 0x7FFF)
        return -1.0L;                           /* not a NaN */
    m = (unsigned long long)z.w[0]
      | ((unsigned long long)z.w[1] << 16)
      | ((unsigned long long)z.w[2] << 32)
      | ((unsigned long long)z.w[3] << 48);
    if (m == 0)
        return -1.0L;
    return (long double)(m & 0x3FFFFFFFFFFFFFFFULL);
}

int setpayloadl(long double *res, long double payload)
{
    unsigned long long m;
    union c23_f80bits q;
    int i;

    if (!(payload >= 0.0L) || payload >= 4611686018427387904.0L /* 2^62 */)
        return 1;
    if ((long double)(unsigned long long)payload != payload)
        return 1;                               /* not an integer */
    m = (unsigned long long)payload;
    q.w[0] = (unsigned short)(m & 0xFFFF);
    q.w[1] = (unsigned short)((m >> 16) & 0xFFFF);
    q.w[2] = (unsigned short)((m >> 32) & 0xFFFF);
    q.w[3] = (unsigned short)((m >> 48) & 0xFFFF);
    q.w[4] = 0xFFFF;                            /* exp all ones + quiet bit */
    for (i = 5; i < 8; i++)
        q.w[i] = 0;
    *res = q.f;
    return 0;
}

int setpayloadsigl(long double *res, long double payload)
{
    unsigned long long m;
    union c23_f80bits q;
    int i;

    if (!(payload >= 0.0L) || payload >= 4611686018427387904.0L || payload == 0.0L)
        return 1;
    if ((long double)(unsigned long long)payload != payload)
        return 1;
    m = (unsigned long long)payload;
    q.w[0] = (unsigned short)(m & 0xFFFF);
    q.w[1] = (unsigned short)((m >> 16) & 0xFFFF);
    q.w[2] = (unsigned short)((m >> 32) & 0xFFFF);
    q.w[3] = (unsigned short)((m >> 48) & 0xFFFF);
    q.w[4] = 0xFFFF;                            /* exp all ones, quiet bit in mantissa */
    for (i = 5; i < 8; i++)
        q.w[i] = 0;
    *res = q.f;
    return 0;
}
