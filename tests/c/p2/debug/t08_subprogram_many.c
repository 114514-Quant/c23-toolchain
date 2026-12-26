// FEATURES: lang.debug.line-table lang.debug.subprogram
// CFLAGS: -g
#include <stdio.h>

static int f1(int x) { return x + 1; }
static int f2(int x) { return f1(x) * 2; }
static int f3(int x) { return f2(x) + 3; }
static int f4(int x) { return f3(x) * 4; }

int main(void) {
  printf("%d\n", f4(1));
  return 0;
}
