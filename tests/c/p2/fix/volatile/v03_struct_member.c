// v03: a member of a volatile-qualified struct object is a volatile access even
// though the member's own type is not volatile-qualified (C23 6.7.4p7: the
// qualifier of the object applies to every access through it).
// FEATURES: lang.type.qualifiers libc.stdio.printf
// MODE: run
#include <stdio.h>
struct S { volatile int t; int n; };
struct S s;
int main(void) {
  s.t = 3;
  s.n = 4;
  int a = s.t;
  int b = s.t;
  s.t = a + b;
  printf("%d %d %d\n", s.t, s.n, b);
  return 0;
}
