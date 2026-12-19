// FEATURES: lang.decl.constexpr
// ORACLE: gcc
#include <stdio.h>
enum E { E1 = 3, E2 = 8 };
constexpr int S = E1 + E2;
int t[S];
int main(void) {
  printf("%d %zu\n", S, sizeof t / sizeof t[0]);
  return 0;
}
