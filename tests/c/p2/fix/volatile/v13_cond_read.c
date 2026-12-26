// v13: the loop condition reads the volatile each iteration; the decrement is
// one read plus one write per iteration (PH2-FIX-VOLATILE).
// FEATURES: lang.type.qualifiers lang.expr.assign lang.expr.relational libc.stdio.printf
// MODE: run
#include <stdio.h>
volatile int g = 4;
int main(void) {
  int steps = 0;
  while (g > 0) { g = g - 2; steps = steps + 1; }
  printf("%d %d\n", g, steps);
  return 0;
}
