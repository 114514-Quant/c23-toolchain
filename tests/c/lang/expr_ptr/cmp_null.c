// FEATURES: lang.expr.pointer-compare lang.type.pointer-conv
// MODE: run
#include <stdio.h>
#include <stddef.h>
int main(void) {
  int x = 5;
  int *p = &x;
  int *n = 0;
  printf("%d %d\n", p != 0, n == 0);
  printf("%d %d\n", n == NULL, p != NULL);
  n = p;
  printf("%d\n", n == p);
  void *v = 0;
  printf("%d\n", v == NULL);
  return 0;
}
