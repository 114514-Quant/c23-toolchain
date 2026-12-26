// FEATURES: lang.diag.options
// MODE: compile-fail
// CFLAGS: -std=c89
// DIAG: unsupported -std value 'c89'
// ORACLE: none
#include <stdio.h>
int main(void) {
  printf("ok\n");
  return 0;
}
