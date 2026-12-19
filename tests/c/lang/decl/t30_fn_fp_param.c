// FEATURES: lang.decl.function-declarator lang.decl.func-ptr
// ORACLE: any
#include <stdio.h>
static int apply(int (*f)(int), int v) { return f(v); }
static int inc(int x) { return x + 1; }
static int dbl(int x) { return 2 * x; }
int main(void) {
  printf("%d %d\n", apply(inc, 41), apply(dbl, 21));
  return 0;
}
