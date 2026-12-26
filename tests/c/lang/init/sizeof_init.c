// FEATURES: lang.init.scalar lang.expr.const-expr lang.expr.sizeof
#include <stdio.h>
struct S { char c; int i; };
static int n1 = sizeof(long);
static int n2 = sizeof(struct S);
static int n3 = sizeof("abc");
static int n4 = _Alignof(long);
int main(void) {
  static int n5 = sizeof(double);
  printf("%d %d %d %d %d\n", n1, n2, n3, n4, n5);
  return 0;
}
