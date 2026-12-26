// xtest-cplx-11: signed zero in parts: -0.0 keeps its sign when assigned to a
// part, and real x complex scales the components so a negative real factor
// flips the sign of a zero imaginary part.
// FEATURES: lang.decl.complex-declarator lang.expr.member lang.type.float-arith
#include <stdio.h>
#include <stdint.h>
union bits64 { double d; uint64_t u; };
static uint64_t bits(double x) { union bits64 b; b.d = x; return b.u; }
static int negzero(double x) { return x == 0.0 && bits(x) == 0x8000000000000000ULL; }
static int poszero(double x) { return x == 0.0 && bits(x) == 0x0000000000000000ULL; }
int main(void) {
  double _Complex z;
  __real__ z = 0.0;
  __imag__ z = -0.0;
  printf("%d %d\n", poszero(__real__ z), negzero(__imag__ z));
  double _Complex w = -2.0 * (1.0 + 0.0i);
  printf("%d %d\n", (int)__real__ w, negzero(__imag__ w));
  double _Complex s = (1.0 + 2.0i) + (-1.0 + 0.0i);
  printf("%d %d\n", poszero(__real__ s), (int)__imag__ s);
  return 0;
}
