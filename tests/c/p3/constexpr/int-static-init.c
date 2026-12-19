// FEATURES: lang.decl.constexpr
// ORACLE: gcc
#include <stdio.h>
constexpr int K = 7;
static int s1 = K * 6;
static int s2 = K + K;
int main(void) {
  printf("%d %d\n", s1, s2);
  return 0;
}
