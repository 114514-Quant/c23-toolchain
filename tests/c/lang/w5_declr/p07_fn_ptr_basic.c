// FEATURES: lang.decl.func-ptr
// ORACLE: any
#include <stdio.h>
static int inc(int v) { return v + 1; }
static int dbl(int v) { return v * 2; }
int main(void) {
  int (*fp)(int) = inc;
  int r = fp(40);
  fp = dbl;
  r += fp(1);
  printf("%d\n", r);
  return 0;
}
