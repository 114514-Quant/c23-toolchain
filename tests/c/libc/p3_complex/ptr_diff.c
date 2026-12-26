// FEATURES: lang.decl.pointer-declarator lang.decl.complex-declarator
// ORACLE: any
#include <complex.h>
#include <stdio.h>
int main(void) {
  double _Complex a[8];
  double _Complex *p = a + 3, *q = a + 1;
  printf("%ld\n", (long)(p - q));
  printf("%ld\n", (long)sizeof *p);
  return 0;
}
