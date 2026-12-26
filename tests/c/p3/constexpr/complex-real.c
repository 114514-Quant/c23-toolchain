// FEATURES: lang.decl.constexpr
// ORACLE: gcc
#include <stdio.h>
constexpr double _Complex C = 2.5;
int main(void) {
  double re = (double)C;
  double im = ((const double *)&C)[1];
  printf("%d %d\n", re == 2.5, im == 0.0);
  return 0;
}
