// FEATURES: lang.diag.options
// MODE: compile
// CFLAGS: -MMD -MF /dev/null
// NODIAG: warning
// ORACLE: none
#include <stdio.h>
int main(void) {
  printf("ok\n");
  return 0;
}
