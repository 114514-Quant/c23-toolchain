/* Error-handling helpers for the transcendental math directory.
 * Derived from musl libc src/math/__math_*.c (Copyright (c) 2017,
 * Szabolcs Nagy, MIT license).  They return the correct result value and
 * raise the corresponding FP exception through the fp_barrier trick.
 *
 * C23 §7.12.1p4-5: with math_errhandling & MATH_ERRNO (promised by our
 * math.h), domain errors set errno to EDOM and range errors set errno to
 * ERANGE, so the helpers track errno as well.
 */
#include "mconf.h"
#include <errno.h>

hidden double __math_xflow(uint32_t sign, double y)
{
	errno = ERANGE;                 /* range error: overflow or underflow */
	return eval_as_double(fp_barrier(sign ? -y : y) * y);
}

hidden double __math_uflow(uint32_t sign)
{
	return __math_xflow(sign, 0x1p-767);
}

hidden double __math_oflow(uint32_t sign)
{
	return __math_xflow(sign, 0x1p769);
}

hidden double __math_invalid(double x)
{
	errno = EDOM;                   /* domain error: NaN result */
	return (x - x) / (x - x);
}

hidden double __math_divzero(uint32_t sign)
{
	errno = ERANGE;                 /* pole: divide-by-zero range error */
	return fp_barrier(sign ? -1.0 : 1.0) / 0.0;
}
