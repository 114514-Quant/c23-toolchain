// FEATURES: lang.decl.noreturn lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: gcc
// _Noreturn on a declaration and on the definition.
#include <stdlib.h>
#include <stdio.h>
_Noreturn void bail(int code);
_Noreturn void bail(int code) { exit(code); }
static int check(int v) { if (v < 0) bail(1); return v * 2; }
int main(void) {
  printf("%d\n", check(21));
  return 0;
}

