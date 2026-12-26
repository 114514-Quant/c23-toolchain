// FEATURES: lang.decl.alignas lang.decl.struct lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// _Alignas on a structure member.
#include <stdio.h>
struct A { char c; _Alignas(8) int i; };
int main(void) {
  struct A a;
  printf("%d\n", (int)((unsigned long)(void *)&a.i % 8 == 0));
  return 0;
}

