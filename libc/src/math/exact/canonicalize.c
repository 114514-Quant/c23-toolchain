/* canonicalize.c — C23 canonicalize (7.12.10.4).  The binary exchange
 * formats (binary32/64/80) have a single canonical encoding per value, so
 * canonicalization is the identity copy; the return value is 0. */
#include "fpbits.h"

int canonicalize(double *res, const double *x)
{
    union c23_f64bits z;
    z.f = *x;
    /* fold a pseudo-representation, if any, onto the canonical one */
    if ((z.u & 0x7FFFFFFFFFFFFFFFULL) == 0)
        z.u = (z.u & 0x8000000000000000ULL);    /* keep the zero's sign */
    *res = z.f;
    return 0;
}

int canonicalizef(float *res, const float *x)
{
    union c23_f32bits z;
    z.f = *x;
    if ((z.u & 0x7FFFFFFFu) == 0)
        z.u = (z.u & 0x80000000u);
    *res = z.f;
    return 0;
}

int canonicalizel(long double *res, const long double *x)
{
    union c23_f80bits z;
    int i;
    z.f = *x;
    if ((z.w[4] & 0x7FFF) == 0) {
        for (i = 0; i < 4; i++)
            z.w[i] = 0;                         /* denormal/zero: clear mantissa */
        z.w[4] = (unsigned short)(z.w[4] & 0x8000);
    }
    *res = z.f;
    return 0;
}
