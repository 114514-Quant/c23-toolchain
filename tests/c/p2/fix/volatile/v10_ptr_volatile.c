// v10: the pointer itself is volatile (`int * volatile p`): reassigning p is a
// volatile write of the pointer object, so both assignments must survive and
// the second store through p must land in b.
// FEATURES: lang.expr.pointer-arith lang.type.qualifiers libc.stdio.printf
// MODE: run
#include <stdio.h>
int main(void) {
  int a = 1, b = 2;
  int * volatile p = &a;
  *p = 10;
  p = &b;
  *p = 20;
  int r = a + b;
  int q = *p;
  printf("%d %d\n", r, q);
  return 0;
}
