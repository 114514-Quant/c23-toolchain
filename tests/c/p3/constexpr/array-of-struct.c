// FEATURES: lang.decl.constexpr
// ORACLE: gcc
#include <stdio.h>
struct Pt { int x, y; };
constexpr struct Pt P[3] = { {1, 2}, {3, 4}, {5, 6} };
int main(void) {
  printf("%d %d %d %d\n", P[0].x, P[1].y, P[2].x, P[2].x * P[2].y);
  return 0;
}
