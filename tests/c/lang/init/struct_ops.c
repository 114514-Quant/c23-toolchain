// FEATURES: lang.init.static-address lang.func.func-pointer-call
#include <stdio.h>
int gv = 11;
int twice(int x) { return 2 * x; }
struct Ops { int *val; const char *name; int (*fn)(int); };
static struct Ops o = {&gv, "ops", twice};
int main(void) {
  printf("%d %s %d\n", *o.val, o.name, o.fn(21));
  return 0;
}
