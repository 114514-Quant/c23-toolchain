// FEATURES: lang.diag.options
// MODE: compile-fail
// CFLAGS: -Zfoo
// DIAG: unknown option '-Zfoo'
// ORACLE: none
#include <stdio.h>
int main(void) {
  printf("ok\n");
  return 0;
}
