// xtest-cplx-01: __real__ / __imag__ as rvalues on double _Complex, including
// parts of arithmetic results, call results, nested part expressions and the
// value of an assignment expression.
// FEATURES: lang.decl.complex-declarator lang.expr.member lang.type.float-arith
#include <stdio.h>
static double _Complex addc(double _Complex a, double _Complex b) { return a + b; }
int main(void) {
  double _Complex z = 2.5 + 7.0i;
  printf("%d %d\n", (int)__real__ z, (int)__imag__ z);
  double _Complex s = z + (1.5 + 1.0i);
  printf("%d %d\n", (int)__real__ s, (int)__imag__ s);
  double _Complex m = 2.0 * z;
  printf("%d %d\n", (int)__real__ m, (int)__imag__ m);
  double _Complex d = z / 2.0;
  printf("%d %d\n", (int)(4 * __real__ d), (int)(4 * __imag__ d));
  double _Complex c = addc(1.0 + 2.0i, 3.0 + 4.0i);
  printf("%d %d\n", (int)__real__ c, (int)__imag__ c);
  /* parts of parts: the imaginary part of a real double is 0, the real part of
     an imaginary double is the value itself */
  printf("%d %d\n", (int)__imag__ __real__ z, (int)__real__ __imag__ z);
  /* parts of a parenthesized assignment expression (an rvalue) */
  double _Complex w;
  printf("%d %d\n", (int)__real__ (w = z), (int)__imag__ (w = z));
  return 0;
}
