// v14: an access through a cast to `volatile int *` is volatile even though the
// object itself is not declared volatile (C23 6.7.4p7: the access, not the
// object, carries the qualifier).
// FEATURES: lang.type.qualifiers lang.expr.cast lang.expr.assign libc.stdio.printf
// MODE: run
#include <stdio.h>
int main(void) {
  int x = 3;
  volatile int *vp = (volatile int *)&x;
  int a = *vp;
  int b = *vp;
  *vp = a + b;
  printf("%d %d %d\n", a, b, x);
  return 0;
}
