// FEATURES: lang.decl.alignas lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// _Alignas(32) on an object with static storage duration.
#include <stdio.h>
_Alignas(32) char gbuf[64];
int main(void) {
  printf("%d\n", (int)((unsigned long)(void *)gbuf % 32 == 0));
  return 0;
}

