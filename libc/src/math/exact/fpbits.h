/* fpbits.h — internal bit-level helpers for the exact math routines.
 *
 * Target decisions (docs/DESIGN.md §2): IEEE binary32 float, binary64 double,
 * x87 80-bit extended long double (16-byte storage, 10 significant bytes).
 */
#ifndef C23_LIBC_FPBITS_H
#define C23_LIBC_FPBITS_H

union c23_f32bits { float f; unsigned int u; };
union c23_f64bits { double f; unsigned long long u; };
union c23_f80bits { long double f; unsigned short w[8]; };

/* x87 80-bit long double: w[0..3] = 64-bit integer mantissa (little-endian),
 * w[4] = exponent (bits 0..14) and sign (bit 15). */
#define C23_F80_EXP(se)   ((se) & 0x7FFF)
#define C23_F80_SIGN(se)  ((se) & 0x8000)

#define C23_DBL_EXP(u)    ((int)(((u) >> 52) & 0x7FF))
#define C23_DBL_MANT(u)   ((u) & 0x000FFFFFFFFFFFFFull)
#define C23_DBL_SIGN(u)   ((u) >> 63)

#define C23_FLT_EXP(u)    ((int)(((u) >> 23) & 0xFF))
#define C23_FLT_MANT(u)   ((u) & 0x007FFFFFu)
#define C23_FLT_SIGN(u)   ((u) >> 31)

#endif /* C23_LIBC_FPBITS_H */
