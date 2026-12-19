#include <stdio.h>
// FEATURES: lang.opt.inline lang.decl.storage-static lang.expr.compound-assign
// ORACLE: any
int g;
static void bump(int by) { g += by; }
static void reset(void) { g = 0; }
int main(void) {
  bump(5);
  bump(7);
  printf("%d\n", g);
  reset();
  bump(11);
  printf("%d\n", g);
  return 0;
}
