// FEATURES: lang.std.c23-kw-as-ident lang.std.c17-mode
// CFLAGS: -std=c17
// ORACLE: any
// The same identifiers under -std=c17.
#include <stdio.h>
int bool = 1, true = 2, false = 3, nullptr = 4, constexpr = 5;
int main(void) {
  printf("%d %d %d %d %d\n", bool, true, false, nullptr, constexpr);
  return 0;
}

