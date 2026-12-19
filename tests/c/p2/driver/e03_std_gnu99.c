// FEATURES: lang.diag.options
// MODE: compile-fail
// CFLAGS: -std=gnu99
// DIAG: unsupported -std value 'gnu99'
// ORACLE: none
#include <stdio.h>
int main(void) {
  printf("ok\n");
  return 0;
}
