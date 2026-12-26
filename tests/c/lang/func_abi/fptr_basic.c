// FEATURES: lang.func.func-pointer-call lang.decl.func-ptr lang.expr.call
// ORACLE: any
#include <stdio.h>
static int add(int a, int b) { return a + b; }
static int mul(int a, int b) { return a * b; }
int main(void) {
  int (*op)(int, int) = add;
  int r1 = op(3, 4);
  op = mul;
  int r2 = op(3, 4);
  printf("%d %d\n", r1, r2);
  return 0;
}
