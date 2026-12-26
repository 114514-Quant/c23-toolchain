// FEATURES: lang.decl.constexpr
// ORACLE: gcc
#include <stdio.h>
#include <stdbool.h>
constexpr bool P = true;
constexpr bool Q = !P;
constexpr int R = P ? 10 : 20;
int main(void) {
  if (P && !Q) puts("yes");
  printf("%d %d %d\n", P, Q, R);
  return 0;
}
