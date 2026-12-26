// FEATURES: lang.diag.wno lang.diag.format
// MODE: compile
// CFLAGS: -Wall -Wformat -Wno-format
// NODIAG: warning:
// GCC behaviour: -Wno-format disables the whole -Wformat family, incl. -Wformat-extra-args.
#include <stdio.h>
int main(void) {
  printf("x", 1);
  return 0;
}
