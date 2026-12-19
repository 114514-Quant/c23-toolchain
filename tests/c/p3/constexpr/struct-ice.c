// FEATURES: lang.decl.constexpr
// ORACLE: gcc
#include <stdio.h>
struct Dim { int w; int h; };
constexpr struct Dim D = { 2, 3 };
int grid[D.w * D.h];
int area[D.w + D.h];
int main(void) {
  switch (D.w) {
    case 2: puts("w2"); break;
    default: puts("w?");
  }
  printf("%zu %zu\n", sizeof grid / sizeof grid[0], sizeof area / sizeof area[0]);
  return 0;
}
