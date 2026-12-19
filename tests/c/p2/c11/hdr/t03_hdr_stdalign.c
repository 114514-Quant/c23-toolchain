// FEATURES: lang.std.c11-header-macros lang.decl.alignof
// CFLAGS: -std=c11
// ORACLE: gcc
// <stdalign.h> in C11 defines alignas/alignof as macros for
// _Alignas/_Alignof (C11 7.15).
#include <stdalign.h>
#include <stdio.h>
int main(void) {
  alignas(16) char buf[32];
  printf("%d %d %d\n", (int)alignof(int), (int)alignof(double),
         (int)((unsigned long)(void *)buf % 16 == 0));
  return 0;
}

