// FEATURES: lang.diag.wno
// CFLAGS: -Wno-foo
// NODIAG: warning
// NODIAG: error
// ORACLE: none
#include <stdio.h>
int main(void) {
  printf("ok\n");
  return 0;
}
