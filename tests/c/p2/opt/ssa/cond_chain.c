#include <stdio.h>
// FEATURES: lang.opt.ssa lang.opt.o1 lang.stmt.if lang.expr.relational
// ORACLE: any
static int grade(int s) {
  if (s >= 90) return 4;
  if (s >= 80) return 3;
  if (s >= 70) return 2;
  return 0;
}
int main(void) {
  printf("%d %d %d %d\n", grade(95), grade(85), grade(75), grade(50));
  return 0;
}
