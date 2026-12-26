// FEATURES: lang.diag.unused lang.diag.warning
// MODE: run
// CFLAGS: -Wall
// DIAG: warning: .*\[-Wunused-variable\]
// DIAG: warning: .*\[-Wunused-but-set-variable\]
// Warnings do not fail the build: unused and set-but-unused variables are
// diagnosed, the program still runs and prints ok.
#include <stdio.h>
int main(void) {
  int unused_v;
  int set_but_unused;
  set_but_unused = 5;
  printf("ok\n");
  return 0;
}
