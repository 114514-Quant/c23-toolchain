// gnu-complex-12: parts of float _Complex objects and mixed-kind arithmetic.
// FEATURES: lang.decl.complex-declarator lang.type.float-arith lang.expr.member
#include <stdio.h>
int main(void) {
  float _Complex f = 1.0f + 2.0fi;
  __real__ f += 0.5f;                 /* 1.5 + 2i */
  printf("%d %d\n", (int)(__real__ f * 2), (int)__imag__ f);   /* 3 2 */
  /* float _Complex part assigned into a double */
  double d = __imag__ f;
  printf("%d\n", (int)(d * 10));      /* 20 */
  /* mixed: float _Complex + double _Complex */
  double _Complex z = f + (1.0 + 1.0i);
  printf("%d %d\n", (int)__real__ z, (int)__imag__ z);   /* 2 3 */
  return 0;
}
