// FEATURES: lang.std.c11-mode lang.func.prototype-conv
// MODE: run
// CFLAGS: -std=c11
// ORACLE: any
// `f(void)` in C11 takes no parameters; calling it with arguments is a
// constraint violation, calling it with none is fine.
#include <stdio.h>
int seven(void) { return 7; }
int main(void) {
  printf("%d\n", seven());
  return 0;
}
