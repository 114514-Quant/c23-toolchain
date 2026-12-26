// FEATURES: lang.diag.options
// MODE: compile
// CFLAGS: -Wno-totally-unknown-flag
// NODIAG: warning:
// NODIAG: error:
// ORACLE: none
#include <stdio.h>
int main(void) {
  printf("ok\n");
  return 0;
}
