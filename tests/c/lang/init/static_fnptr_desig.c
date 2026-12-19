// FEATURES: lang.init.static-address lang.init.designated
// ORACLE: any
#include <stdio.h>
int add(int a, int b) { return a + b; }
int mul(int a, int b) { return a * b; }
int (*ops[4])(int, int) = {[1] = add, [3] = mul};
int main(void) {
  printf("%d %d\n", ops[1](2, 3), ops[3](2, 3));
  printf("%d %d\n", ops[0] == 0, ops[2] == 0);
  return 0;
}
