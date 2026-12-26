// FEATURES: lang.decl.func-ptr lang.decl.function-declarator
// ORACLE: any
#include <stdio.h>
static int apply(int (*op)(int), int v) { return op(v); }
static int inc(int v) { return v + 1; }
int main(void) {
  printf("%d\n", apply(inc, 41));
  return 0;
}
