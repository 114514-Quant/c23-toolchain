// FEATURES: lang.decl.anon-member lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// An anonymous structure inside an anonymous union.
#include <stdio.h>
struct Shape { int kind; union { struct { int w, h; }; struct { int r2; }; }; };
int main(void) {
  struct Shape s;
  s.kind = 1;
  s.w = 3;
  s.h = 4;
  printf("%d %d %d\n", s.kind, s.w, s.h);
  return 0;
}

