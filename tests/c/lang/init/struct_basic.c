// FEATURES: lang.init.struct lang.init.brace-elision
#include <stdio.h>
struct Point { int x, y; };
struct Rect { struct Point tl, br; };
int main(void) {
  struct Point p = {3, 4};
  struct Rect r = {{1, 2}, {5, 6}};
  struct Rect r2 = {10, 20, 30, 40};
  struct Point q = {7};
  printf("%d %d\n", p.x, p.y);
  printf("%d %d %d %d\n", r.tl.x, r.tl.y, r.br.x, r.br.y);
  printf("%d %d %d %d\n", r2.tl.x, r2.tl.y, r2.br.x, r2.br.y);
  return 0;
}
