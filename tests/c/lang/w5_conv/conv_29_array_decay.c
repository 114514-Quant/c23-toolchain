// FEATURES: lang.type.pointer-conv
// MODE: run
// ORACLE: any
// 6.3.2.1p3: an lvalue of array type converts to a pointer to its first element
#include <stdio.h>
int main(void) {
  int a[5] = { 10, 20, 30, 40, 50 };
  printf("%d\n", *a);
  printf("%d\n", *(a + 2));
  int *p = a;
  printf("%d\n", p[3]);
  printf("%zu\n", sizeof(a));
  printf("%zu\n", sizeof(a + 0));
  printf("%d\n", &a[0] == a);
  printf("%ld\n", (long)(a + 1 - a));
  return 0;
}
