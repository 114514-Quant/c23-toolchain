// FEATURES: lang.decl.tag-redecl-c23
// MODE: run
// ORACLE: gcc
#include <stdio.h>
struct P { int x; int y; };
struct P { int x; int y; }; /* compatible redefinition: OK in C23 */
int main(void) {
  struct P p = { 1, 2 };
  printf("%d %d %d\n", p.x, p.y, (int)sizeof(struct P));
  return 0;
}
