// FEATURES: lang.decl.func-ptr lang.decl.array-declarator
// ORACLE: any
#include <stdio.h>
static int add(int a, int b) { return a + b; }
static int mul(int a, int b) { return a * b; }
int main(void) {
  int (*ops[2])(int, int) = { add, mul };
  int r = 0;
  for (int i = 0; i < 2; i++) r += ops[i](6, 7);
  printf("%d\n", r);
  return 0;
}
