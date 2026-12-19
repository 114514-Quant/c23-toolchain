// FEATURES: lang.decl.constexpr
// ORACLE: gcc
#include <stdio.h>
constexpr int S = sizeof(int) * 2;
constexpr long L = sizeof(long);
int main(void) {
  printf("%d %ld\n", S, L);
  return 0;
}
