// FEATURES: lang.diag.warning
// CFLAGS: -Wfoo
// ORACLE: none
// DIAG: c23cc: warning: .*-Wfoo
#include <stdio.h>
int main(void) {
  printf("ok\n");
  return 0;
}
