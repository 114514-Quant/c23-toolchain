// FEATURES: lang.decl.constexpr
// ORACLE: gcc
#include <stdio.h>
#include <stddef.h>
constexpr nullptr_t N = nullptr;
constexpr int *P = N;
int main(void) {
  printf("%d %d\n", P == nullptr, N == nullptr);
  return 0;
}
