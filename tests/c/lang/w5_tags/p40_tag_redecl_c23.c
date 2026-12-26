// FEATURES: lang.decl.tag-redecl-c23
// ORACLE: gcc
#include <stdio.h>

struct P { int x; long y; };
struct P { int x; long y; };   /* C23 6.7.2.3: compatible redefinition declares the same type */

int main(void) {
  struct P p = { 1, 2 };
  printf("%d %ld\n", p.x, p.y);
  return 0;
}
