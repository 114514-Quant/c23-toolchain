// FEATURES: lang.decl.func-ptr lang.decl.typedef
// ORACLE: any
#include <stdio.h>
typedef int (*op_t)(int, int);
static int add(int a, int b) { return a + b; }
static int apply(op_t f, int x, int y) { return f(x, y); }
int main(void) {
  printf("%d\n", apply(add, 40, 2));
  return 0;
}
