// FEATURES: lang.diag.options
// MODE: compile-fail
// CFLAGS: -Ofoo
// DIAG: argument to '-O'
// ORACLE: none
#include <stdio.h>
int main(void) {
  printf("ok\n");
  return 0;
}
