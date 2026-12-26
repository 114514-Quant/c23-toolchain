// FEATURES: lang.type.nan-inf
// MODE: run
// negative zero: compares equal to +0.0, sign visible through division
#include <stdio.h>

int main(void) {
  double nz = -0.0;
  printf("%d\n", (int)(nz == 0.0));
  printf("%d\n", (int)(nz < 0.0));
  printf("%d\n", (int)(nz > 0.0));
  printf("%d\n", (int)(1.0 / nz < 0.0)); /* 1/-0.0 = -inf */
  printf("%d\n", (int)(1.0 / nz == -__builtin_inf()));
  double z = 0.0;
  double nz2 = -z;
  printf("%d\n", (int)(nz2 == 0.0));
  printf("%d\n", (int)(1.0 / nz2 < 0.0));
  printf("%d\n", (int)(nz * nz == 0.0)); /* (-0)*(-0) = +0 */
  printf("%d\n", (int)(1.0 / (nz * nz) > 0.0));
  float fnz = -0.0f;
  printf("%d\n", (int)(1.0f / fnz < 0.0f));
  printf("%d\n", (int)(fnz == 0.0f));
  return 0;
}
