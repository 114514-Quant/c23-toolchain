// FEATURES: lang.std.c17-mode
// CFLAGS: -std=c18
// ORACLE: any
// c18 is a spelling of c17: __STDC_VERSION__ is 201710L.
#include <stdio.h>
int main(void) {
  printf("%ld\n", __STDC_VERSION__);
  return 0;
}

