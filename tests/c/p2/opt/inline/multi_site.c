#include <stdio.h>
// FEATURES: lang.opt.inline lang.func.definition lang.expr.relational lang.expr.conditional
// ORACLE: any
static int clamp(int x, int lo, int hi) {
  if (x < lo) return lo;
  if (x > hi) return hi;
  return x;
}
int main(void) {
  printf("%d %d %d\n", clamp(5, 0, 10), clamp(-3, 0, 10), clamp(42, 0, 10));
  return 0;
}
