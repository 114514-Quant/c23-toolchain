// FEATURES: lang.gnu.asm-constraints
// MODE: run
// x87 stack rules per gcc "x86 Floating-Point asm Operands": outputs stack from
// st(0) in declaration order; an input sharing an output's slot uses a matching
// digit constraint.
#include <stdio.h>
int main(void) {
  /* "=t" output with a matching "0" input and a "u" input above it */
  double a = 6.0, b = 7.0, r = 0.0;
  __asm__ ("fmulp" : "=t"(r) : "0"(a), "u"(b));
  int ok1 = (r == 42.0);
  /* two stacked outputs: the body leaves 0 in st(0) and 1 in st(1) */
  double x = 0.0, q = 0.0;
  __asm__ ("fld1\n\tfldz" : "=t"(x), "=u"(q));
  int ok2 = (x == 0.0 && q == 1.0);
  printf("%d %d\n", ok1, ok2);
  return 0;
}
