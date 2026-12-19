// FEATURES: lang.decl.anon-member lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// An anonymous union inside a structure (C11 6.7.2.1p19).
#include <stdio.h>
struct V { int tag; union { int n; char *s; }; };
int main(void) {
  struct V v;
  v.tag = 1;
  v.n = 42;
  printf("%d %d\n", v.tag, v.n);
  return 0;
}

