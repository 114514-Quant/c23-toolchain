// FEATURES: lang.diag.options
// MODE: compile-fail
// CFLAGS: -march=i386
// DIAG: unsupported target 'i386'
// ORACLE: none
#include <stdio.h>
int main(void) {
  printf("ok\n");
  return 0;
}
