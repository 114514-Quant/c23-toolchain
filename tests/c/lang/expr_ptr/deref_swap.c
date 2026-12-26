// FEATURES: lang.expr.addr-deref lang.decl.pointer-declarator
// MODE: run
#include <stdio.h>
static void swap(int *a, int *b) { int t = *a; *a = *b; *b = t; }
int main(void) {
  int i = 3, j = 8;
  swap(&i, &j);
  printf("%d %d\n", i, j);
  int *p = &i, *q = &j;
  swap(p, q);
  printf("%d %d\n", i, j);
  return 0;
}
