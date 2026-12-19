// FEATURES: lang.type.pointer-conv lang.expr.cast
// MODE: run
// ORACLE: any
// 6.3.2.3: explicit pointer conversions
#include <stdio.h>
int main(void) {
  char buf[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
  int *ip = (int *)buf;
  printf("%lu\n", (unsigned long)*ip);
  unsigned char *ub = (unsigned char *)ip;
  printf("%d\n", ub[0]);
  printf("%lu\n", (unsigned long)*(int *)(void *)buf);
  return 0;
}
