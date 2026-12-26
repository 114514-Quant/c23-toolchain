// FEATURES: lang.diag.format lang.diag.options
// MODE: compile
// CFLAGS: -Wformat
// DIAG: warning: .*format-extra-args
// GCC behaviour: -Wformat enables the whole -Wformat family, incl. -Wformat-extra-args.
#include <stdio.h>
int main(void) {
  printf("s", 1);
  return 0;
}
