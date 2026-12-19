// FEATURES: lang.gnu.attribute lang.gnu.attr-misc
// MODE: run
#include <stdio.h>
struct __attribute__((deprecated)) S { int x; };
enum __attribute__((deprecated)) E { EA, EB };
int main(void) {
  struct S s = {7};
  enum E e = EB;
  printf("%d %d\n", s.x, (int)e);
  return 0;
}
