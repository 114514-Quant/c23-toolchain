// FEATURES: lang.expr.pointer-arith
// MODE: run
// ORACLE: any
// 6.5.6: pointer subtraction yields ptrdiff_t via conversions
#include <stdio.h>
int main(void) {
  int a[10] = { 0 };
  int *p = a + 7, *q = a + 2;
  printf("%ld\n", (long)(p - q));
  char *cp = (char *)a;
  printf("%ld\n", (long)((char *)(a + 7) - cp));
  return 0;
}
