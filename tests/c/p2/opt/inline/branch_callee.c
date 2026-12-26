#include <stdio.h>
// FEATURES: lang.opt.inline lang.stmt.if lang.stmt.switch lang.expr.div-mod
// ORACLE: any
static int classify(int x) {
  switch (x % 3) {
    case 0: return 100;
    case 1: return x < 0 ? 200 : 300;
    default: return -x;
  }
}
int main(void) {
  printf("%d %d %d %d\n", classify(9), classify(4), classify(-1), classify(2));
  return 0;
}
