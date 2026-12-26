// FEATURES: lang.diag.options
// MODE: compile-fail
// CFLAGS: -m32
// DIAG: only the 64-bit x86-64 target
// ORACLE: none
#include <stdio.h>
int main(void) {
  printf("ok\n");
  return 0;
}
