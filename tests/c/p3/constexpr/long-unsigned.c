// FEATURES: lang.decl.constexpr
// ORACLE: gcc
#include <stdio.h>
constexpr long L = 1000000000000L;
constexpr unsigned U = 4000000000u;
constexpr short H = 300;
constexpr long LL = L * 2;
int main(void) {
  printf("%ld %u %d %ld\n", L, U, H, LL);
  return 0;
}
