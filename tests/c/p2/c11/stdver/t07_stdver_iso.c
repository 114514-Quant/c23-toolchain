// FEATURES: lang.std.c11-mode
// CFLAGS: -std=iso9899:2011
// ORACLE: any
// The ISO spelling of C11: __STDC_VERSION__ is 201112L.
#include <stdio.h>
int main(void) {
  printf("%ld\n", __STDC_VERSION__);
  return 0;
}

