// FEATURES: lang.std.c23-kw-as-ident lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// The C23 keyword spellings are usable as function names in C11.
#include <stdio.h>
static int alignas(int x) { return x + 1; }
static int static_assert(int x) { return x + 2; }
int main(void) {
  printf("%d %d\n", alignas(1), static_assert(1));
  return 0;
}

