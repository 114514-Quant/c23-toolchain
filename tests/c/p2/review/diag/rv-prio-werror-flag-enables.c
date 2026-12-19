// FEATURES: lang.diag.werror lang.diag.format
// MODE: compile-fail
// CFLAGS: -Werror=format-extra-args
// DIAG: error: .*format-extra-args
// ORACLE: none
#include <stdio.h>
int main(void) {
  printf("s", 1);
  return 0;
}
