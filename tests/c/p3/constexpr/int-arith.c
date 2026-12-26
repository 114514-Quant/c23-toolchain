// FEATURES: lang.decl.constexpr
// ORACLE: gcc
#include <stdio.h>
constexpr int A = 10;
constexpr int B = 3;
constexpr int C = A * B - A / B + A % B;
int main(void) {
  printf("%d %d %d %d\n", A + B, A - B, A * B, C);
  return 0;
}
