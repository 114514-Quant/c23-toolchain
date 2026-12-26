// FEATURES: lang.init.zero-fill lang.decl.complex-declarator
// ORACLE: any
#include <complex.h>
#include <stdio.h>
static double _Complex tab[2] = {
  [0] = (1.0 + I) * (1.0 - I),   /* 2 */
  [1] = I * I,                    /* -1 */
};
int main(void) {
  printf("%.1f %.1f\n", creal(tab[0]), cimag(tab[0]));
  printf("%.1f %.1f\n", creal(tab[1]), cimag(tab[1]));
  return 0;
}
