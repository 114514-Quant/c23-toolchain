// FEATURES: lang.diag.options
// MODE: compile
// CFLAGS: -fPIC
// NODIAG: warning
// -fPIC/-fpic are supported options (task PH2-P3-PIC); like GCC they produce no diagnostic.
// ORACLE: none
#include <stdio.h>
int main(void) {
  printf("ok\n");
  return 0;
}
