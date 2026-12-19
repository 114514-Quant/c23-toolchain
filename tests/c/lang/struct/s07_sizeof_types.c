// FEATURES: lang.decl.struct lang.expr.sizeof lang.type.int-sizes
// ORACLE: any
#include <stdio.h>
#include <stddef.h>

struct All { char c; short s; int i; long l; long long ll; double d; void *p; };

int main(void) {
  _Static_assert(sizeof(short) == 2, "short");
  _Static_assert(sizeof(int) == 4, "int");
  _Static_assert(sizeof(long) == 8, "long");
  _Static_assert(sizeof(long long) == 8, "long long");
  _Static_assert(sizeof(double) == 8, "double");
  _Static_assert(sizeof(void *) == 8, "ptr");
  _Static_assert(sizeof(struct All) == 40, "All size");
  _Static_assert(offsetof(struct All, c) == 0, "c");
  _Static_assert(offsetof(struct All, s) == 2, "s");
  _Static_assert(offsetof(struct All, i) == 4, "i");
  _Static_assert(offsetof(struct All, l) == 8, "l");
  _Static_assert(offsetof(struct All, ll) == 16, "ll");
  _Static_assert(offsetof(struct All, d) == 24, "d");
  _Static_assert(offsetof(struct All, p) == 32, "p");
  printf("%d %d %d\n", (int)sizeof(struct All), (int)offsetof(struct All, d), (int)offsetof(struct All, p));
  return 0;
}
