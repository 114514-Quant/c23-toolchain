// FEATURES: lang.std.c17-mode
// CFLAGS: -std=c17
// ORACLE: any
// __STDC_VERSION__ is 201710L in C17 mode.
#include <stdio.h>
int main(void) {
  printf("%ld\n", __STDC_VERSION__);
  return 0;
}

