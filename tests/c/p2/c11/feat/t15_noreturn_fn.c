// FEATURES: lang.decl.noreturn lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: gcc
// _Noreturn marks a function that never returns to its caller (C11 6.7.4).
#include <stdlib.h>
#include <stdio.h>
_Noreturn void stop(void) { exit(0); }
int main(void) {
  printf("start\n");
  stop();
  return 0;
}

