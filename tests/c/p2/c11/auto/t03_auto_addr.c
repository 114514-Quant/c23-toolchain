// FEATURES: lang.std.auto-storage lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// The address of an auto object may be taken and written through.
#include <stdio.h>
int main(void) {
  auto int x = 7;
  int *p = &x;
  *p = 8;
  printf("%d\n", x);
  return 0;
}

