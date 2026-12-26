// FEATURES: lang.opt.loop lang.opt.ssa lang.expr.logical
// ORACLE: any
#include <stdio.h>
/* nested loops with data-dependent exits: loop opts must keep the early
   exits and the volatile read ordering. */
int main(void) {
  volatile int gate = 3;
  int s = 0, hits = 0;
  for (int i = 0; i < 6; i++) {
    for (int j = 0; j < 6; j++) {
      if (j > gate) break;
      if (i == j) { hits++; continue; }
      s += i * j;
    }
    if (s > 60) { s = -s; break; }
  }
  printf("%d %d\n", s, hits);
  return 0;
}
