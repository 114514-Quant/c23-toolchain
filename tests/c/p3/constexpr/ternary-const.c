// FEATURES: lang.decl.constexpr
// ORACLE: gcc
#include <stdio.h>
constexpr int M = 3;
constexpr int R = M > 2 ? M * 10 : M;
int main(void) {
  printf("%d\n", R);
  return 0;
}
