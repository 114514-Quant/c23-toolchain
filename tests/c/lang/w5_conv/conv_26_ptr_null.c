// FEATURES: lang.type.pointer-conv
// MODE: run
// ORACLE: any
// 6.3.2.3: null pointer constants convert to any pointer type
#include <stdio.h>
int main(void) {
  int *p = 0;
  char *q = 0;
  void *v = 0;
  printf("%d\n", p == 0);
  printf("%d\n", p == q);
  printf("%d\n", p == v);
  int x = 5;
  p = &x;
  printf("%d\n", p != 0);
  p = 0;
  printf("%d\n", p == (void *)0);
  printf("%d\n", q == v);
  return 0;
}
