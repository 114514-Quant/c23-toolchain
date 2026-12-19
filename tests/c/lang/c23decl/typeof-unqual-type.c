// FEATURES: lang.decl.typeof-unqual
// MODE: run
// ORACLE: gcc
#include <stdio.h>
int main(void) {
  typeof_unqual(const int) a = 1; /* int */
  typeof_unqual(volatile long) b = 2;
  a = a + b;
  printf("%d %ld\n", a, (long)b);
  return 0;
}
