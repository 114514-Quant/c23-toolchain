// FEATURES: lang.gnu.attr-aligned lang.gnu.attribute
// MODE: run
#include <stdio.h>

struct __attribute__((aligned(16))) S { int a; int b; };

static int sum(struct S s) { return s.a + s.b; }

int main(void) {
  struct S s;
  s.a = 20;
  s.b = 22;
  printf("%d\n", sum(s));
  return 0;
}
