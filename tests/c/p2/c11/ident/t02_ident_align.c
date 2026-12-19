// FEATURES: lang.std.c23-kw-as-ident lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// alignas/alignof keywords of C23 do not exist in C11; the spellings
// alignas/alignof are ordinary identifiers.
#include <stdio.h>
int alignas = 4, alignof = 8;
int main(void) {
  printf("%d %d\n", alignas, alignof);
  return 0;
}

