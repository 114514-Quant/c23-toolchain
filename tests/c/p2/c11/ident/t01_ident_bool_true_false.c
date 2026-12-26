// FEATURES: lang.std.c23-kw-as-ident lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// Without <stdbool.h>, bool/true/false are ordinary identifiers in C11.
#include <stdio.h>
int bool = 1, true = 2, false = 3;
int main(void) {
  printf("%d %d %d\n", bool, true, false);
  return 0;
}

