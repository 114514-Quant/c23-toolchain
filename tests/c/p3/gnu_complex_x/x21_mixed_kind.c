// xtest-cplx-21: usual arithmetic conversions between real and complex kinds.
// FEATURES: lang.type.float-arith lang.type.float-conv lang.decl.complex-declarator
#include <stdio.h>
int main(void) {
  float _Complex a = 1.5fi + 2;
  printf("%d %d\n", _Generic(a, float _Complex: 1, default: 0), (int)(4 * __imag__ a));
  double _Complex b = (1.0 + 2.0i) + 1.0L;
  printf("%d %d\n", _Generic((1.0 + 2.0i) + 1.0L, long double _Complex: 1, default: 0), (int)__real__ b);
  double _Complex c = (1.0 + 1.0i) * 3;
  printf("%d %d\n", (int)__real__ c, (int)__imag__ c);
  double _Complex d = (2.0 + 4.0i) / 2.0;
  printf("%d %d\n", (int)__real__ d, (int)__imag__ d);
  double _Complex e = 1.0 + 1.0i;
  printf("%d\n", (int)(__real__ e == 1.0) + (int)(__imag__ e == 1.0f));
  return 0;
}
