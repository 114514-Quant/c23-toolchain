// FEATURES: lang.decl.typedef lang.decl.func-ptr
// ORACLE: any
#include <stdio.h>
static int add(int a, int b) { return a + b; }
static int mul(int a, int b) { return a * b; }
typedef int (*ops_t[2])(int, int);
static const ops_t table = {add, mul};
int main(void) {
  printf("%d %d\n", table[0](3, 4), table[1](3, 4));
  return 0;
}
