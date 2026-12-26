// FEATURES: lang.opt.ssa lang.opt.o2 lang.expr.arith lang.expr.bitwise lang.expr.shift
// ORACLE: any
#include <stdio.h>
/* long straight-line chain: GVN/CSE across many redundant subexpressions. */
int main(void) {
  volatile int seed = 6;
  int a = seed, b = seed;
  a = (a * 3 + 7) ^ (a << 2);
  b = (b * 3 + 7) ^ (b << 2);
  int c = (a & 0xff) | (b & 0xff);
  int d = c >> 1, e = d - c, f2 = e + c, g2 = f2 * 2 - c;
  printf("%d %d %d\n", a == b, c, g2);
  return 0;
}
