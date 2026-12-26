// FEATURES: lang.func.func-pointer-call lang.decl.func-ptr lang.decl.typedef
// ORACLE: any
#include <stdio.h>
static int add(int a, int b) { return a + b; }
static int sub(int a, int b) { return a - b; }
typedef int (*BinFn)(int, int);
static BinFn pick(int which) { return which ? sub : add; }
int main(void) {
  BinFn f = pick(0);
  BinFn g = pick(1);
  printf("%d %d\n", f(10, 3), g(10, 3));
  return 0;
}
