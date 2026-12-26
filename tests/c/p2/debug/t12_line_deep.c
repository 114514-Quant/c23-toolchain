// FEATURES: lang.debug.line-table lang.debug.subprogram
// CFLAGS: -g
#include <stdio.h>

static int level3(int v) { return v + 3; }
static int level2(int v) { return level3(v) * 2; }
static int level1(int v) { return level2(v) + 1; }

int main(void) {
  int r = level1(4);
  printf("%d\n", r);
  return 0;
}
