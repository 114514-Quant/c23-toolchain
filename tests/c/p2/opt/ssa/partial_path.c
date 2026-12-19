#include <stdio.h>
// FEATURES: lang.opt.ssa lang.opt.o1 lang.stmt.if lang.expr.relational
// ORACLE: any
int main(void) {
  int n = 3;
  int r;
  if (n > 0) r = n * 10; else r = -1;
  printf("%d\n", r);
  return 0;
}
