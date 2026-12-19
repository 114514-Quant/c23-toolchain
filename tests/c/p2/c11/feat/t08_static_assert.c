// FEATURES: lang.decl.static-assert lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// _Static_assert at file scope and block scope (C11 6.7.10).
#include <stdio.h>
_Static_assert(sizeof(int) == 4, "int is 4 bytes");
_Static_assert(sizeof(long) == 8, "long is 8 bytes");
int main(void) {
  _Static_assert(sizeof(char) == 1, "char is one byte");
  printf("ok\n");
  return 0;
}

