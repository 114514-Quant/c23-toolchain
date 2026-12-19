// FEATURES: lang.std.c23-kw-as-ident lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// static_assert is not a keyword in C11 (only _Static_assert is).
#include <stdio.h>
int static_assert = 5;
int main(void) {
  printf("%d\n", static_assert);
  return 0;
}

