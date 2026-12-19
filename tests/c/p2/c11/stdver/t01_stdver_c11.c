// FEATURES: lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// __STDC_VERSION__ is 201112L in C11 mode (C11 6.10.8.1).
#include <stdio.h>
int main(void) {
  printf("%ld\n", __STDC_VERSION__);
  return 0;
}

