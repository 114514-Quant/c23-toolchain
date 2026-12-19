// FEATURES: lang.decl.attributes
// MODE: run
// C23 6.7.13: attributes on struct/union/enum type specifiers.
#include <stdio.h>
struct [[deprecated]] S { int x; };
struct [[nodiscard]] [[deprecated]] T { int y; };
union [[maybe_unused]] U { int a; };
int main(void) {
  struct S s = { 1 };
  struct T t = { 2 };
  union U u;
  u.a = 3;
  printf("%d %d %d\n", s.x, t.y, u.a);
  return 0;
}
