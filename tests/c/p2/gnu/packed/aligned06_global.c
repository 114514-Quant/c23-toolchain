// FEATURES: lang.gnu.attr-aligned lang.gnu.attribute
// MODE: run
#include <stdio.h>

struct __attribute__((aligned(16))) S { int i; };

struct S g;

static int read(struct S s) { return s.i; }

int main(void) {
  g.i = 42;
  printf("%d\n", read(g));
  printf("%d\n", (int)((unsigned long)(char *)&g % 16 == 0));
  return 0;
}
