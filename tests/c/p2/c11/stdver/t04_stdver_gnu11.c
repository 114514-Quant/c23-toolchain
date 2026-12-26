// FEATURES: lang.std.c11-mode
// CFLAGS: -std=gnu11
// ORACLE: any
// The GNU dialect of C11 keeps __STDC_VERSION__ 201112L.
#include <stdio.h>
int main(void) {
  printf("%ld\n", __STDC_VERSION__);
  return 0;
}

