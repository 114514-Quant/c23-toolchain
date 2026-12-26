// FEATURES: lang.type.pointer-conv lang.type.bool
// MODE: run
// ORACLE: any
// 6.3.1.2: pointers convert to _Bool: null is false
#include <stdio.h>
int main(void) {
  int x;
  int *p = &x;
  int *n = 0;
  printf("%d\n", (_Bool)p);
  printf("%d\n", (_Bool)n);
  printf("%d\n", !!p);
  printf("%d\n", !n);
  printf("%d\n", p ? 10 : 20);
  printf("%d\n", n ? 10 : 20);
  return 0;
}
