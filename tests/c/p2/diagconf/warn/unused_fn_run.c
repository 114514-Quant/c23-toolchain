// FEATURES: lang.diag.unused lang.diag.warning
// MODE: run
// CFLAGS: -Wall
// DIAG: warning: .*\[-Wunused-function\]
// DIAG: warning: .*\[-Wunused-label\]
// An unused static function and an unused label are diagnosed; the
// program still runs and prints ok.
#include <stdio.h>
static int unused_helper(void) { return 1; }
int main(void) {
  unused_label:
  printf("ok\n");
  return 0;
}
