// FEATURES: lang.std.c11-header-macros lang.type.bool
// CFLAGS: -std=c11
// ORACLE: gcc
// <stdbool.h> in C11 defines bool as _Bool and true/false as 0/1.
#include <stdbool.h>
#include <stdio.h>
int main(void) {
  bool b = true, f = false;
  printf("%d %d %d\n", (int)sizeof(bool), (int)b, (int)f);
  return 0;
}

