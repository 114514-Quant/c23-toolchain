/* <bits/posix_math.h> — POSIX/GNU extensions of <math.h> (phase 2, ELEC-500).
 * Included by <math.h> only when __C23_POSIX_VISIBLE (see <bits/features.h>); never include it
 * directly.  XSI (X/Open System Interface) math constants, mandated by the XSI
 * extension of <math.h> (SUSv4 / glibc values, binary64 literals). */
#ifndef _C23_BITS_POSIX_MATH_H
#define _C23_BITS_POSIX_MATH_H

#define M_E        2.7182818284590452354   /* e */
#define M_LOG2E    1.4426950408889634074   /* log_2 e */
#define M_LOG10E   0.43429448190325182765  /* log_10 e */
#define M_LN2      0.69314718055994530942  /* log_e 2 */
#define M_LN10     2.30258509299404568402  /* log_e 10 */
#define M_PI       3.14159265358979323846  /* pi */
#define M_PI_2     1.57079632679489661923  /* pi/2 */
#define M_PI_4     0.78539816339744830962  /* pi/4 */
#define M_1_PI     0.31830988618379067154  /* 1/pi */
#define M_2_PI     0.63661977236758134308  /* 2/pi */
#define M_2_SQRTPI 1.12837916709551257390  /* 2/sqrt(pi) */
#define M_SQRT2    1.41421356237309504880  /* sqrt(2) */
#define M_SQRT1_2  0.70710678118654752440  /* 1/sqrt(2) */

#endif
