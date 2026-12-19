// FEATURES: lang.diag.warning
// CFLAGS: -Wl,-z
// ORACLE: none
// DIAG: c23cc: warning: .*-Wl,-z
#include <stdio.h>
int main(void) {
  printf("ok\n");
  return 0;
}
