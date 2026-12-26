// FEATURES: lang.decl.constexpr
// ORACLE: gcc
#include <stdio.h>
constexpr long double L = 3.5;
constexpr long double M = L * 2;
int main(void) {
  printf("%d %d\n", (int)(L * 10), (int)(M * 10));
  return 0;
}
