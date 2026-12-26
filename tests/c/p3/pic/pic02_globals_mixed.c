// FEATURES: lang.decl.storage-static lang.expr.assign
// MODE: run
// CFLAGS: -fPIC
#include <stdio.h>
int gvar = 7;
static int svar = 3;
int main(void) {
  gvar = gvar * 6;
  svar = svar + 9;
  printf("%d %d\n", gvar, svar);
  int *p = &gvar;
  *p += 1;
  printf("%d\n", gvar);
  return 0;
}
