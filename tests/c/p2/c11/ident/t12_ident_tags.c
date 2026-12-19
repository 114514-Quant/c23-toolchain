// FEATURES: lang.std.c23-kw-as-ident lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// The C23 keyword spellings are usable as struct tags in C11.
#include <stdio.h>
struct bool { int x; };
struct true { int x; };
int main(void) {
  struct bool b = {1};
  struct true t = {2};
  printf("%d %d\n", b.x, t.x);
  return 0;
}

