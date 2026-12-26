// FEATURES: lang.func.func-pointer-call
// ORACLE: any
#include <stdio.h>
int add(int a, int b) { return a + b; }
int sub(int a, int b) { return a - b; }
int main(void) {
  int (*fp)(int, int) = add;
  int r1 = fp(7, 3);
  fp = sub;
  int r2 = (*fp)(7, 3);
  int (*fps[2])(int, int) = {add, sub};
  int r3 = fps[0](10, 4) + fps[1](10, 4);
  printf("%d %d %d\n", r1, r2, r3);
  return 0;
}
