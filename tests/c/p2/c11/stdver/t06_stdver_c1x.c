// FEATURES: lang.std.c11-mode
// CFLAGS: -std=c1x
// ORACLE: any
// c1x is a spelling of c11: __STDC_VERSION__ is 201112L.
#include <stdio.h>
int main(void) {
  printf("%ld\n", __STDC_VERSION__);
  return 0;
}

