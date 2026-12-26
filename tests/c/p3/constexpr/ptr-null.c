// FEATURES: lang.decl.constexpr
// ORACLE: gcc
#include <stdio.h>
constexpr int *P = 0;
constexpr int *Q = nullptr;
int main(void) {
  int x = 42;
  const int *pp = P;
  printf("%d %d %d\n", P == 0, Q == nullptr, P == Q);
  if (!P) printf("null\n");
  printf("%d\n", x);
  return 0;
}
