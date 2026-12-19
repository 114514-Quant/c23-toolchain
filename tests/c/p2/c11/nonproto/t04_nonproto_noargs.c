// FEATURES: lang.std.nonproto-decl lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// A non-prototype declaration may also be called with no arguments.
#include <stdio.h>
int five();
int main(void) {
  printf("%d\n", five());
  return 0;
}
int five(void) { return 5; }

