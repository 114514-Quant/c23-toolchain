// FEATURES: lang.diag.options
// MODE: compile-fail
// CFLAGS: -std=c99
// DIAG: unsupported -std value 'c99'
// ORACLE: none
#include <stdio.h>
int main(void) {
  printf("ok\n");
  return 0;
}
