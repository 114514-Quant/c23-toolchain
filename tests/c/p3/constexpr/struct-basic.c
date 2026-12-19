// FEATURES: lang.decl.constexpr
// ORACLE: gcc
#include <stdio.h>
struct Pt { int x; int y; };
constexpr struct Pt ORIGIN = { 3, 4 };
int main(void) {
  printf("%d %d %d\n", ORIGIN.x, ORIGIN.y, ORIGIN.x * ORIGIN.x + ORIGIN.y * ORIGIN.y);
  return 0;
}
