// FEATURES: lang.decl.constexpr
// ORACLE: gcc
#include <stdio.h>
constexpr double X = 1.5;
constexpr double Y = 0.5;
constexpr double Z = X * Y;
constexpr double W = X / Y;
static double S = Z;
int main(void) {
  printf("%d %d %d\n", (int)(Z * 1000), (int)(W * 1000), (int)(S * 1000));
  return 0;
}
