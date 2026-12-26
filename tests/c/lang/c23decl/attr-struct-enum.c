// FEATURES: lang.decl.attributes lang.decl.attr-std
// MODE: run
// ORACLE: any
#include <stdio.h>
struct [[deprecated]] OldPoint { int x; int y [[deprecated]]; };
enum Color { RED [[deprecated]] = 1, GREEN = 2, BLUE [[deprecated]] = 3 };
int main(void) {
  struct OldPoint p = { 1, 2 };
  printf("%d %d %d\n", p.x, p.y, GREEN);
  return 0;
}
