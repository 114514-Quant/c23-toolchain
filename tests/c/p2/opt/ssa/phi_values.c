#include <stdio.h>
// FEATURES: lang.opt.ssa lang.opt.o1 lang.stmt.if lang.expr.logical
// ORACLE: any
static int pick(int x, int y) {
  int m = 0;
  if (x > y) m = x; else m = y;
  return m;
}
int main(void) {
  int r = 0;
  for (int i = 0; i < 4; i++) r += pick(i, 5 - i) * 2;
  printf("%d\n", r);
  return 0;
}
