// FEATURES: lang.decl.constexpr
// ORACLE: gcc
#include <stdio.h>
constexpr int G = 4;
int tbl[G] = {1, 2, 3, 4};
int main(void) {
  constexpr int G2 = G * G;
  static int sq = G2;
  printf("%d %d %zu\n", G2, sq, sizeof tbl / sizeof tbl[0]);
  return 0;
}
