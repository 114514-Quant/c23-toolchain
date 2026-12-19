// FEATURES: lang.debug.line-table lang.debug.subprogram
// CFLAGS: -g
#include <stdio.h>

struct pt { int x; int y; };

static int sum(struct pt p) { return p.x + p.y; }

static struct pt mk(int x, int y) {
  struct pt r = { x, y };
  return r;
}

int main(void) {
  struct pt p = mk(12, 30);
  printf("%d\n", sum(p));
  return 0;
}
