// FEATURES: lang.std.nonproto-decl lang.std.c11-mode
// MODE: run
// CFLAGS: -std=c11
// ORACLE: any
// Repeating an unprototyped declaration is compatible; the definition may
// still be prototyped (C11 6.7.6.3p15).
#include <stdio.h>
int get();
int get();
int get(void) { return 5; }
int main(void) {
  printf("%d\n", get());
  return 0;
}
