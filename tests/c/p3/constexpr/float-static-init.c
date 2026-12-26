// FEATURES: lang.decl.constexpr
// ORACLE: gcc
#include <stdio.h>
constexpr float F = 0.25f;
static double Tbl[3] = { F, F * 2, F * 4 };
int main(void) {
  printf("%d %d %d\n", (int)(Tbl[0] * 100), (int)(Tbl[1] * 100), (int)(Tbl[2] * 100));
  return 0;
}
