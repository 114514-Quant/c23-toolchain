// xtest-cplx-08: __builtin_complex, the mechanism <complex.h> builds CMPLX and
// the imaginary-unit macros on: it takes two real arguments of one floating
// type and yields the matching _Complex type.
// FEATURES: lang.type.float-arith lang.decl.complex-declarator lang.expr.generic
#include <stdio.h>
static double _Complex I_d = __builtin_complex(0.0, 1.0);
static float _Complex I_f = __builtin_complex(0.0f, 1.0f);
int main(void) {
  double _Complex z = __builtin_complex(3.0, 4.0);
  printf("%d %d\n", (int)__real__ z, (int)__imag__ z);
  double _Complex w = 3.0 + 4.0i;   /* imaginary-constant construction */
  printf("%d\n", (int)(__real__ z == __real__ w) + (int)(__imag__ z == __imag__ w));
  printf("%d %d\n", (int)__real__ I_d == 0, (int)__imag__ I_d == 1.0);
  printf("%d\n", (int)(__imag__ I_f == 1.0f));
  printf("%d\n", _Generic(__builtin_complex(1.0, 2.0),
                          float _Complex: 1, double _Complex: 2, long double _Complex: 3));
  double _Complex t = __builtin_complex(1.0, 0.0) + 2.0i;
  printf("%d %d\n", (int)__real__ t, (int)__imag__ t);
  return 0;
}
