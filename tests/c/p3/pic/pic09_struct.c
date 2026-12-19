// FEATURES: lang.decl.struct lang.init.struct
// MODE: run
// CFLAGS: -fPIC
#include <stdio.h>
struct P { int x; long y; char name[8]; };
struct P g = { 3, 44, "pp" };
int main(void) {
  g.x++; g.y *= 2;
  printf("%d %ld %s\n", g.x, g.y, g.name);
  struct P l = g;
  l.x = 99;
  printf("%d %d\n", g.x, l.x);
  return 0;
}
