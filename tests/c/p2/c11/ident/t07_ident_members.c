// FEATURES: lang.std.c23-kw-as-ident lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// The C23 keyword spellings are usable as struct member names in C11.
#include <stdio.h>
struct S { int bool; int true; int static_assert; int alignof; int typeof; };
int main(void) {
  struct S s = {1, 2, 3, 4, 5};
  printf("%d %d %d %d %d\n", s.bool, s.true, s.static_assert, s.alignof, s.typeof);
  return 0;
}

