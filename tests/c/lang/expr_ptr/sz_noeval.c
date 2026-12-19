// FEATURES: lang.expr.sizeof
// MODE: run
#include <stdio.h>
int main(void) {
  int i = 0;
  printf("%zu %d\n", sizeof(i++), i);
  int a[5];
  printf("%zu %d\n", sizeof(a[i = 3]), i);
  return 0;
}
