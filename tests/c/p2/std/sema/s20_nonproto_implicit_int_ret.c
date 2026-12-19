// FEATURES: lang.std.nonproto-decl lang.std.c11-mode
// MODE: run
// CFLAGS: -std=c11
// ORACLE: any
// Calling through an unprototyped declaration passes each argument through
// the default argument promotions, including unsigned types.
#include <stdio.h>
unsigned uadd();
unsigned uadd(a, b) unsigned a; unsigned b; { return a + b; }
int main(void) {
  unsigned x = 4000000000u;
  printf("%u\n", uadd(x, 1000000000u));
  return 0;
}
