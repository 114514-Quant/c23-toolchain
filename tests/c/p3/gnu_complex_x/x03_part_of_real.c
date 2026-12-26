// xtest-cplx-03: __real__ / __imag__ of real (non-complex) operands across all
// scalar types: the real part is the operand itself, the imaginary part is a
// zero of the same type.
// FEATURES: lang.expr.member lang.expr.generic lang.expr.sizeof
#include <stdio.h>
int main(void) {
  char c = -3; unsigned char uc = 200; short s = -300; unsigned short us = 600;
  int i = -70000; unsigned u = 80000u; long l = -900000L; unsigned long ul = 1000000UL;
  long long ll = -2000000000LL; unsigned long long ull = 3000000000ULL;
  _Bool b = 1; float f = -1.5f; double d = 2.5; long double ld = -3.5L;
  printf("%d %d\n", (int)__real__ c, (int)__imag__ c);
  printf("%d %d\n", (int)__real__ uc, (int)__imag__ uc);
  printf("%d %d\n", (int)__real__ us, (int)__imag__ us);
  printf("%d %d\n", (int)__real__ s, (int)__imag__ s);
  printf("%d %d\n", (int)(__real__ i / 100), (int)__imag__ i);
  printf("%d %d\n", (int)(__real__ u / 100), (int)__imag__ u);
  printf("%d %d\n", (int)(__real__ l / 1000), (int)__imag__ l);
  printf("%d %d\n", (int)(__real__ ul / 1000), (int)__imag__ ul);
  printf("%d %d\n", (int)(__real__ ll / 1000000), (int)__imag__ ll);
  printf("%d %d\n", (int)(__real__ ull / 1000000), (int)__imag__ ull);
  printf("%d %d\n", (int)__real__ b, (int)__imag__ b);
  printf("%d %d\n", (int)__real__ f, (int)__imag__ f);
  printf("%d %d\n", (int)__real__ d, (int)__imag__ d);
  printf("%d %d\n", (int)__real__ ld, (int)__imag__ ld);
  printf("%d %d %d\n",
         _Generic(__real__ uc, unsigned char: 1, default: 0),
         _Generic(__imag__ d, double: 1, default: 0),
         sizeof(__imag__ f) == sizeof(float));
  return 0;
}
