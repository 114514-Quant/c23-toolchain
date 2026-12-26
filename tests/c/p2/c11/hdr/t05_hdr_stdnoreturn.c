// FEATURES: lang.std.c11-header-macros lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: gcc
// <stdnoreturn.h> defines noreturn as _Noreturn (C11 7.23).
#include <stdnoreturn.h>
#include <stdlib.h>
#include <stdio.h>
noreturn void die(void) { exit(0); }
int main(void) {
  printf("ok\n");
  die();
  return 0;
}

