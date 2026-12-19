// FEATURES: lang.std.c17-mode
// CFLAGS: -std=gnu17
// ORACLE: any
// The GNU dialect of C17 keeps __STDC_VERSION__ 201710L.
#include <stdio.h>
int main(void) {
  printf("%ld\n", __STDC_VERSION__);
  return 0;
}

