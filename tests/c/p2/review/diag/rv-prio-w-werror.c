// FEATURES: lang.diag.wno lang.diag.werror lang.diag.format
// MODE: compile
// CFLAGS: -w -Werror
// NODIAG: warning:
// NODIAG: error:
#include <stdio.h>
int main(void) {
  printf("s", 1);
  return 0;
}
