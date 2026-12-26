// FEATURES: lang.debug.line-table lang.debug.subprogram
// CFLAGS: -g
#include <stdio.h>

/* Static (local) functions also carry call frame information. */
static int twice(int a) { return a * 7; }

static int helper(int a) { return twice(a) + twice(2); }

int main(void) {
  printf("%d\n", helper(5));
  return 0;
}
