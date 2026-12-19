// FEATURES: lang.std.nonproto-decl lang.decl.storage-extern lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// extern int f(); is the same non-prototype declaration.
#include <stdio.h>
extern int get();
int main(void) {
  printf("%d\n", get());
  return 0;
}
int get(void) { return 9; }

