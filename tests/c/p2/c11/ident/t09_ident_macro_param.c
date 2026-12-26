// FEATURES: lang.std.c23-kw-as-ident lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// The C23 keyword spellings are usable as macro parameter names in C11.
#include <stdio.h>
#define ID(x) x
int main(void) {
  int bool = 1, true = 2;
  printf("%d %d\n", ID(bool), ID(true));
  return 0;
}

