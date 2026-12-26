// FEATURES: lang.decl.attributes
// MODE: run
// C23 6.7.13: attributes on struct members and on enumerators.
#include <stdio.h>
struct S { [[maybe_unused]] int x; [[deprecated]] int y; };
enum E { A [[deprecated]] = 1, B [[maybe_unused]] = 2 };
int main(void) {
  struct S s = { 10, 20 };
  printf("%d %d %d\n", s.x, s.y, A + B);
  return 0;
}
