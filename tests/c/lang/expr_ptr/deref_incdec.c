// FEATURES: lang.expr.addr-deref lang.expr.incdec
// MODE: run
#include <stdio.h>
int main(void) {
  int x = 10;
  int *p = &x;
  (*p)++;
  printf("%d\n", x);
  ++*p;
  printf("%d\n", x);
  (*p)--;
  --*p;
  printf("%d\n", x);
  return 0;
}
