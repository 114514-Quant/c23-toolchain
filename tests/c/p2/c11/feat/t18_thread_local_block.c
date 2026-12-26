// FEATURES: lang.decl.thread-local lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: gcc
// A block-scope _Thread_local object needs static (or extern).
#include <stdio.h>
int main(void) {
  static _Thread_local int local = 5;
  local++;
  printf("%d\n", local);
  return 0;
}

