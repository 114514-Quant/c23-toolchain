// FEATURES: lang.decl.func-ptr lang.decl.typedef
// ORACLE: any
#include <stdio.h>
typedef int (*op_t)(int, int);
static int add(int a, int b) { return a + b; }
static op_t pick(int i) { return i ? add : 0; }
int main(void) {
  op_t op = add;
  printf("%d\n", op(30, 12));
  op = pick(1);
  printf("%d\n", op(5, 5));
  printf("%d\n", pick(0) == 0);
  return 0;
}
