// FEATURES: lang.decl.typeof
// MODE: run
// ORACLE: any
#include <stdio.h>
int main(void) {
  int x = 5;
  __typeof__(x) y = x * 2;
  __typeof__(1L) big = 4000000000L;
  __typeof__(&x) p = &x;
  printf("%d %ld %d\n", y, (long)big, *p);
  return 0;
}
