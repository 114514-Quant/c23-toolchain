// FEATURES: lang.diag.warning
// CFLAGS: -MMD -MF /dev/null
// ORACLE: none
// NODIAG: warning
#include <stdio.h>
int main(void) {
  printf("ok\n");
  return 0;
}
