// FEATURES: lang.diag.options
// MODE: compile-fail
// CFLAGS: -ansi
// DIAG: unsupported option '-ansi'
// ORACLE: none
#include <stdio.h>
int main(void) {
  printf("ok\n");
  return 0;
}
