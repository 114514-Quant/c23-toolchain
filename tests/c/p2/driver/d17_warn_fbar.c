// FEATURES: lang.diag.warning
// CFLAGS: -fbar
// ORACLE: none
// DIAG: c23cc: warning: .*-fbar
#include <stdio.h>
int main(void) {
  printf("ok\n");
  return 0;
}
