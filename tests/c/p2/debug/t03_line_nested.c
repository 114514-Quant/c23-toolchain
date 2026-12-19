// FEATURES: lang.debug.line-table lang.debug.subprogram
// CFLAGS: -g
#include <stdio.h>

static int inner(int v) { return v * 2; }

static int middle(int v) { return inner(v) + 1; }

int outer(int v) { return middle(v) + 10; }

int main(void) {
  printf("%d\n", outer(5));
  return 0;
}
