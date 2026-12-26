// FEATURES: lang.diag.options
// MODE: compile
// CFLAGS: -fno-strict-aliasing
// DIAG: unrecognized command-line option '-fno-strict-aliasing'
// ORACLE: none
#include <stdio.h>
int main(void) {
  printf("ok\n");
  return 0;
}
