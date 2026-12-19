// FEATURES: lang.decl.constexpr
// MODE: run
// ORACLE: gcc
#include <stdio.h>
constexpr int A = 10;
constexpr int B = 3;
int main(void) {
  printf("%d %d %d %d %d\n", A + B, A - B, A * B, A / B, A % B);
  printf("%d %d\n", A << B, A >> B);
  return 0;
}
