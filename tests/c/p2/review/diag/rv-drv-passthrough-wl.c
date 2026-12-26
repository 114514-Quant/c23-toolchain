// FEATURES: lang.diag.options
// MODE: compile
// CFLAGS: -Wl,--gc-sections
// DIAG: c23cc: warning: pass-through option '-Wl,--gc-sections' is not supported and was ignored
// ORACLE: none
#include <stdio.h>
int main(void) {
  printf("ok\n");
  return 0;
}
