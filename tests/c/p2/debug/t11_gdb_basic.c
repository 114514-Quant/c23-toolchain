// FEATURES: lang.debug.gdb lang.debug.line-table
// CFLAGS: -g
#include <stdio.h>

static int step_count;

static void bump(void) { step_count++; }

int main(void) {
  bump();
  bump();
  bump();
  printf("steps=%d\n", step_count);
  return 0;
}
