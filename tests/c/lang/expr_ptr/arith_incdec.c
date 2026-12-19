// FEATURES: lang.expr.pointer-arith lang.expr.incdec
// MODE: run
#include <stdio.h>
int main(void) {
  int a[5] = {0, 10, 20, 30, 40};
  int *p = a;
  printf("%d", *p++);
  printf(" %d", *p);
  p += 2;
  printf(" %d", *p);
  p--;
  printf(" %d", *p);
  p = a + 4;
  printf(" %d", *p);
  p -= 3;
  printf(" %d\n", *p);
  return 0;
}
