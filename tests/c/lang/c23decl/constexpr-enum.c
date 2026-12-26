// FEATURES: lang.decl.constexpr
// MODE: run
// ORACLE: gcc
#include <stdio.h>
enum E { E0, E1, E2 };
constexpr int FROM_ENUM = E2;
constexpr int MASK = (1 << 4) - 1;
int main(void) {
  constexpr int LOCAL = FROM_ENUM + MASK;
  printf("%d %d %d\n", FROM_ENUM, MASK, LOCAL);
  return 0;
}
