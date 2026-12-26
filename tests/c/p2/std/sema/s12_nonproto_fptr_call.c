// FEATURES: lang.std.nonproto-decl lang.std.c11-mode
// MODE: run
// CFLAGS: -std=c11
// ORACLE: any
// A function pointer of unprototyped type may be called with any argument
// list (C11 6.5.2.2p5).
#include <stdio.h>
int old(x) int x; { return x + 1; }
int main(void) {
  int (*p)() = old;
  printf("%d\n", p(41));
  return 0;
}
