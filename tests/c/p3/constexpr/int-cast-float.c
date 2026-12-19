// FEATURES: lang.decl.constexpr
// ORACLE: gcc
#include <stdio.h>
constexpr int A = (int)5.0;
constexpr double D = 3;
int main(void) {
  printf("%d %d\n", A, (int)(D * 10));
  return 0;
}
