// FEATURES: lang.expr.addr-deref lang.decl.pointer-declarator
// MODE: run
#include <stdio.h>
int main(void) {
  int x = 41;
  int *p = &x;
  *p = *p + 1;
  printf("%d %d\n", x, *p);
  printf("%d %d\n", *&x, &*p == &x);
  *p += 5;
  printf("%d\n", x);
  return 0;
}
