// FEATURES: lang.decl.constexpr
// ORACLE: gcc
#include <stdio.h>
constexpr float F = 1.5f;
constexpr double D = 2.25;
int main(void) {
  printf("%d %d %d\n", (int)(F * 100), (int)(D * 100), (int)((F + D) * 100));
  return 0;
}
