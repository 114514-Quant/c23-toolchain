// FEATURES: lang.diag.werror
// CFLAGS: -Werror=pedantic
// NODIAG: warning
// ORACLE: none
#include <stdio.h>
int main(void) {
  printf("ok\n");
  return 0;
}
