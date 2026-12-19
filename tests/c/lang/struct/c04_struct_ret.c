// FEATURES: lang.func.struct-ret lang.func.struct-ret-large lang.decl.struct
// ORACLE: any
#include <stdio.h>
/* structs returned by value: small (registers) and large (memory) */
struct Small { int x; int y; };
struct Large { long a, b, c, d, e, f; };

static struct Small mk_small(int x, int y) { struct Small s = { x, y }; return s; }
static struct Large mk_large(long v) {
  struct Large l = { v, v + 1, v + 2, v + 3, v + 4, v + 5 };
  return l;
}

int main(void) {
  struct Small s = mk_small(7, -2);
  struct Large l = mk_large(10);
  printf("%d %d\n", s.x, s.y);
  printf("%ld %ld %ld\n", l.a, l.c, l.f);
  return 0;
}
