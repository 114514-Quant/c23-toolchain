#include <stdio.h>
// FEATURES: lang.opt.inline lang.expr.arith lang.stmt.for lang.expr.compound-assign
// ORACLE: any
static int tri(int n) { return n * (n + 1) / 2; }
int main(void) {
  int acc = 0;
  for (int i = 1; i <= 8; i++) acc += tri(i) % 10;
  printf("%d\n", acc);
  return 0;
}
