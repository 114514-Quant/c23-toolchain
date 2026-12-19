// FEATURES: lang.std.c23-kw-as-ident lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// nullptr and constexpr are ordinary identifiers in C11.
#include <stdio.h>
int nullptr = 10, constexpr = 11;
int main(void) {
  printf("%d %d\n", nullptr, constexpr);
  return 0;
}

