/* totalorder.c — C23 totalorder / totalordermag (7.12.14.2).
 *
 * The total order over all values, including zeros and NaNs, is obtained by
 * mapping the sign-magnitude encoding onto a monotone unsigned key:
 * negative values map to ~bits, positive values to bits | sign, so that
 * -0 < +0 and the NaN payload order follows the encoding. */
#include "fpbits.h"

int totalorder(const double *x, const double *y)
{
    union c23_f64bits zx, zy;
    unsigned long long kx, ky;

    zx.f = *x;
    zy.f = *y;
    kx = (zx.u >> 63) ? ~zx.u : (zx.u | 0x8000000000000000ULL);
    ky = (zy.u >> 63) ? ~zy.u : (zy.u | 0x8000000000000000ULL);
    return kx <= ky;
}

int totalorderf(const float *x, const float *y)
{
    union c23_f32bits zx, zy;
    unsigned int kx, ky;

    zx.f = *x;
    zy.f = *y;
    kx = (zx.u >> 31) ? ~zx.u : (zx.u | 0x80000000u);
    ky = (zy.u >> 31) ? ~zy.u : (zy.u | 0x80000000u);
    return kx <= ky;
}

/* 80-bit mantissa (w[0..3], little-endian) */
static unsigned long long f80_mant(const union c23_f80bits *z)
{
    return (unsigned long long)z->w[0]
         | ((unsigned long long)z->w[1] << 16)
         | ((unsigned long long)z->w[2] << 32)
         | ((unsigned long long)z->w[3] << 48);
}

int f80_totalorder(const union c23_f80bits *zx, const union c23_f80bits *zy)
{
    unsigned short kx, ky;
    unsigned long long mx, my;

    kx = (zx->w[4] & 0x8000) ? (unsigned short)~zx->w[4]
                             : (unsigned short)(zx->w[4] | 0x8000);
    ky = (zy->w[4] & 0x8000) ? (unsigned short)~zy->w[4]
                             : (unsigned short)(zy->w[4] | 0x8000);
    mx = (zx->w[4] & 0x8000) ? ~f80_mant(zx) : f80_mant(zx);
    my = (zy->w[4] & 0x8000) ? ~f80_mant(zy) : f80_mant(zy);
    if (kx != ky)
        return kx < ky;
    return mx <= my;
}

int totalorderl(const long double *x, const long double *y)
{
    union c23_f80bits zx, zy;
    zx.f = *x;
    zy.f = *y;
    return f80_totalorder(&zx, &zy);
}

int totalordermag(const double *x, const double *y)
{
    union c23_f64bits zx, zy;
    zx.f = *x;
    zy.f = *y;
    return (zx.u & 0x7FFFFFFFFFFFFFFFULL) <= (zy.u & 0x7FFFFFFFFFFFFFFFULL);
}

int totalordermagf(const float *x, const float *y)
{
    union c23_f32bits zx, zy;
    zx.f = *x;
    zy.f = *y;
    return (zx.u & 0x7FFFFFFFu) <= (zy.u & 0x7FFFFFFFu);
}

int totalordermagl(const long double *x, const long double *y)
{
    union c23_f80bits zx, zy;
    unsigned short ex, ey;

    zx.f = *x;
    zy.f = *y;
    ex = (unsigned short)(zx.w[4] & 0x7FFF);
    ey = (unsigned short)(zy.w[4] & 0x7FFF);
    if (ex != ey)
        return ex < ey;
    return f80_mant(&zx) <= f80_mant(&zy);
}
