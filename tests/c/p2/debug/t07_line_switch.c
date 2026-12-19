// FEATURES: lang.debug.line-table
// CFLAGS: -g
#include <stdio.h>

static int pick(int k) {
  switch (k) {
  case 1: return 10;
  case 2: return 20;
  case 3: return 30;
  default: return -1;
  }
}

int main(void) {
  printf("%d %d %d %d\n", pick(1), pick(2), pick(3), pick(9));
  return 0;
}
