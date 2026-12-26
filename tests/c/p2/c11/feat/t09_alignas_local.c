// FEATURES: lang.decl.alignas lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// _Alignas(16) on a block-scope object.
#include <stdio.h>
int main(void) {
  _Alignas(16) char buf[32];
  printf("%d\n", (int)((unsigned long)(void *)buf % 16 == 0));
  return 0;
}

