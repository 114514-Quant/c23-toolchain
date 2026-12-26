// FEATURES: lang.diag.warning
// CFLAGS: -fPIC
// ORACLE: none
// NODIAG: warning
// -fPIC/-fpic are supported options (task PH2-P3-PIC); like GCC they produce no diagnostic.
#include <stdio.h>
int main(void) {
  printf("ok\n");
  return 0;
}
