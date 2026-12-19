// FEATURES: lang.decl.typeof-unqual
// MODE: run
// ORACLE: gcc
#include <stdio.h>
int main(void) {
  const volatile int cv = 5;
  typeof_unqual(cv) x = 6; /* int */
  x = 7;
  printf("%d %d\n", cv, x);
  return 0;
}
