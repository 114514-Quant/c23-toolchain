// MODE: run
// FEATURES: lang.stmt.switch lang.stmt.break-continue
// A wide switch: the case dispatch and the case bodies must not disturb values live
// across the dispatch.
#include <stdio.h>
static int cls(int c) {
  switch (c) {
    case 0: return 10;
    case 1: return 21;
    case 2: return 32;
    case 3: return 43;
    case 5: return 55;
    case 8: return 88;
    default: return -1;
  }
}
int main(void) {
  int acc = 0;
  for (int i = 0; i < 10; i++) acc += cls(i);
  printf("%d\n", acc);
  return 0;
}
