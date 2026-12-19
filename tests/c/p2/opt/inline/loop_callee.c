#include <stdio.h>
// FEATURES: lang.opt.inline lang.stmt.for lang.expr.compound-assign
// ORACLE: any
static int sumto(int n) {
  int s = 0;
  for (int i = 1; i <= n; i++) s += i;
  return s;
}
int main(void) {
  printf("%d %d %d\n", sumto(10), sumto(0), sumto(100));
  return 0;
}
