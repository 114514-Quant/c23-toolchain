// FEATURES: lang.diag.options
// MODE: compile
// CFLAGS: -Wfoo
// DIAG: c23cc: warning: unknown warning option '-Wfoo' \[-Wunsupported-option\]
// ORACLE: none
#include <stdio.h>
int main(void) {
  printf("ok\n");
  return 0;
}
