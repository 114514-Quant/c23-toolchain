// FEATURES: lang.type.pointer-conv lang.expr.pointer-compare
// MODE: run
#include <stdio.h>
#include <stddef.h>
int main(void) {
  int *a = 0;
  int *b = NULL;
  void *c = 0;
  char *d = (void *)0;
  printf("%d %d %d %d\n", a == 0, b == NULL, c == 0, d == 0);
  int x = 5;
  int *p = &x;
  int nz = p != 0;
  p = 0;
  printf("%d %d\n", nz, p == NULL);
  printf("%d\n", p == 0);
  return 0;
}
