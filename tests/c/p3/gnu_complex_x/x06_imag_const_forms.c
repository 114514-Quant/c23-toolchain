// xtest-cplx-06: hexadecimal and exponent-form imaginary constants, negative
// imaginary constants, and constant arithmetic on imaginary values.
// FEATURES: lang.lex.float-hex lang.lex.float-suffix lang.type.float-arith
#include <stdio.h>
int main(void) {
  double _Complex a = 0x1.4p3i;      /* 10.0i */
  printf("%d\n", (int)__imag__ a);
  double _Complex b = 2.5e-1i;       /* 0.25i */
  printf("%d\n", (int)(8 * __imag__ b));
  double _Complex c = 0x1.8p3j;      /* 12.0i */
  printf("%d\n", (int)__imag__ c);
  double _Complex p = 2.0i * 3.0i;   /* -6 + 0i */
  printf("%d %d\n", (int)__real__ p, (int)__imag__ p);
  double _Complex s = 1.0i + 2.5i;   /* 3.5i */
  printf("%d %d\n", (int)__real__ s, (int)__imag__ s);
  double _Complex n = -0.5i;         /* -0.5i */
  printf("%d\n", (int)(4 * __imag__ n));
  return 0;
}
