// FEATURES: lang.decl.anon-member lang.expr.member lang.expr.offsetof
// ORACLE: any
#include <stdio.h>
#include <stddef.h>

struct Deep {
  char tag;
  union {
    struct { int a; int b; };
    struct { long whole; };
  };
  short tail;
};

int main(void) {
  _Static_assert(sizeof(struct Deep) == 24, "deep");
  _Static_assert(offsetof(struct Deep, a) == 8, "a");
  _Static_assert(offsetof(struct Deep, b) == 12, "b");
  _Static_assert(offsetof(struct Deep, whole) == 8, "whole");
  _Static_assert(offsetof(struct Deep, tail) == 16, "tail");
  struct Deep d;
  d.tag = 't';
  d.a = 1;
  d.b = 2;
  d.tail = 9;
  printf("%c %d %d %d\n", d.tag, d.a, d.b, d.tail);
  d.whole = 0;
  printf("%d %d\n", d.a, d.b);
  return 0;
}
