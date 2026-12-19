// FEATURES: lang.func.func-pointer-call lang.decl.func-ptr lang.stmt.for
// ORACLE: any
#include <stdio.h>
static int square(int x) { return x * x; }
static int cube(int x) { return x * x * x; }
static int neg(int x) { return -x; }
static int (*const TABLE[])(int) = {square, cube, neg};
int main(void) {
  int sum = 0;
  for (int i = 0; i < 3; i++) sum += TABLE[i](4);
  printf("%d\n", sum);
  printf("%d %d %d\n", TABLE[0](2), TABLE[1](2), TABLE[2](2));
  return 0;
}
