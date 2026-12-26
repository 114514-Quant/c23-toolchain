// FEATURES: lang.diag.werror lang.diag.wno lang.diag.format
// MODE: compile
// CFLAGS: -Wall -Werror -Wno-error=format-extra-args
// DIAG: warning: too many arguments for format \[-Wformat-extra-args\]
// NODIAG: error:
#include <stdio.h>
int main(void) {
  printf("s", 1);
  return 0;
}
