// FEATURES: lang.decl.func-ptr
// ORACLE: any
#include <stdio.h>
static int add(int a, int b) { return a + b; }
static int mul(int a, int b) { return a * b; }
static int sub(int a, int b) { return a - b; }
int main(void) {
  int (*const ops[3])(int, int) = {add, mul, sub};
  for (int i = 0; i < 3; i++)
    printf("%d\n", ops[i](9, 3));
  return 0;
}
