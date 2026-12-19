// FEATURES: lang.decl.complex-declarator lang.decl.alignof
// ORACLE: any
#include <complex.h>
#include <stdio.h>
int main(void) {
  printf("%zu %zu %zu\n", sizeof(float _Complex), sizeof(double _Complex),
         sizeof(long double _Complex));
  printf("%zu %zu\n", sizeof(float), sizeof(double));
  double _Complex z = CMPLX(1.0, 2.0);
  printf("%zu\n", sizeof z);
  printf("%zu\n", sizeof z + 0);   /* sizeof applies to z only */
  return 0;
}
