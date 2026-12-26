// FEATURES: lang.decl.static-assert
// C23 6.7.12: a static assertion may appear among the members of a struct (C23).
// ORACLE: any
#include <stdio.h>
struct S {
  _Static_assert(sizeof(int) == 4, "int size");
  int x;
  _Static_assert(sizeof(int) <= sizeof(long), "int vs long");
  int y;
};
int main(void) {
  struct S s = { 10, 20 };
  printf("%d %d\n", s.x, s.y);
  return 0;
}
