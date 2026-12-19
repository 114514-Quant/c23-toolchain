/* <complex.h> — C23 §7.3 complex arithmetic (lean-c23 libc; task PH2-P3-COMPLEX).
 *
 * The compiler supports the `_Complex` type specifier with the System V
 * AMD64 psABI complex conventions (float _Complex in one SSE eightbyte,
 * double _Complex in xmm0/xmm1, long double _Complex in %st0/%st1), so
 * this header provides the full C23 complex facility: the `complex` and
 * `I` macros, CMPLX/CMPLXF/CMPLXL (via __builtin_complex, C23 7.28) and
 * the declarations of every §7.3 function, implemented in libc/src/complex.
 *
 * `I` expands to _Complex_I, a constant expression of type float _Complex
 * with the value of the imaginary unit; it is usable in static
 * initializers because __builtin_complex of two constants folds to a
 * complex constant.
 */
#ifndef _COMPLEX_H
#define _COMPLEX_H

#define complex _Complex
#define _Complex_I __builtin_complex(0.0f, 1.0f)
#define I _Complex_I

#define CMPLX(x, y)  __builtin_complex((double)(x), (double)(y))
#define CMPLXF(x, y) __builtin_complex((float)(x), (float)(y))
#define CMPLXL(x, y) __builtin_complex((long double)(x), (long double)(y))

/* §7.3.5.1 the cacos functions */
double _Complex cacos(double _Complex);
float _Complex cacosf(float _Complex);
long double _Complex cacosl(long double _Complex);
/* §7.3.5.2 the casin functions */
double _Complex casin(double _Complex);
float _Complex casinf(float _Complex);
long double _Complex casinl(long double _Complex);
/* §7.3.5.3 the catan functions */
double _Complex catan(double _Complex);
float _Complex catanf(float _Complex);
long double _Complex catanl(long double _Complex);
/* §7.3.6.1 the ccos functions */
double _Complex ccos(double _Complex);
float _Complex ccosf(float _Complex);
long double _Complex ccosl(long double _Complex);
/* §7.3.6.2 the csin functions */
double _Complex csin(double _Complex);
float _Complex csinf(float _Complex);
long double _Complex csinl(long double _Complex);
/* §7.3.6.3 the ctan functions */
double _Complex ctan(double _Complex);
float _Complex ctanf(float _Complex);
long double _Complex ctanl(long double _Complex);
/* §7.3.7.1 the cacosh functions */
double _Complex cacosh(double _Complex);
float _Complex cacoshf(float _Complex);
long double _Complex cacoshl(long double _Complex);
/* §7.3.7.2 the casinh functions */
double _Complex casinh(double _Complex);
float _Complex casinhf(float _Complex);
long double _Complex casinhl(long double _Complex);
/* §7.3.7.3 the catanh functions */
double _Complex catanh(double _Complex);
float _Complex catanhf(float _Complex);
long double _Complex catanhl(long double _Complex);
/* §7.3.8.1 the ccosh functions */
double _Complex ccosh(double _Complex);
float _Complex ccoshf(float _Complex);
long double _Complex ccoshl(long double _Complex);
/* §7.3.8.2 the csinh functions */
double _Complex csinh(double _Complex);
float _Complex csinhf(float _Complex);
long double _Complex csinhl(long double _Complex);
/* §7.3.8.3 the ctanh functions */
double _Complex ctanh(double _Complex);
float _Complex ctanhf(float _Complex);
long double _Complex ctanhl(long double _Complex);
/* §7.3.9.1 the cexp functions */
double _Complex cexp(double _Complex);
float _Complex cexpf(float _Complex);
long double _Complex cexpl(long double _Complex);
/* §7.3.9.2 the clog functions */
double _Complex clog(double _Complex);
float _Complex clogf(float _Complex);
long double _Complex clogl(long double _Complex);
/* §7.3.9.3 the cabs functions */
double cabs(double _Complex);
float cabsf(float _Complex);
long double cabsl(long double _Complex);
/* §7.3.9.4 the cpow functions */
double _Complex cpow(double _Complex, double _Complex);
float _Complex cpowf(float _Complex, float _Complex);
long double _Complex cpowl(long double _Complex, long double _Complex);
/* §7.3.9.5 the csqrt functions */
double _Complex csqrt(double _Complex);
float _Complex csqrtf(float _Complex);
long double _Complex csqrtl(long double _Complex);
/* §7.3.9.6 the carg, cimag, creal, conj and cproj functions */
double carg(double _Complex);
float cargf(float _Complex);
long double cargl(long double _Complex);
double cimag(double _Complex);
float cimagf(float _Complex);
long double cimagl(long double _Complex);
double creal(double _Complex);
float crealf(float _Complex);
long double creall(long double _Complex);
double _Complex conj(double _Complex);
float _Complex conjf(float _Complex);
long double _Complex conjl(long double _Complex);
double _Complex cproj(double _Complex);
float _Complex cprojf(float _Complex);
long double _Complex cprojl(long double _Complex);

#endif /* _COMPLEX_H */
