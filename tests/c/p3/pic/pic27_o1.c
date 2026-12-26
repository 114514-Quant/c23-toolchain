// FEATURES: lang.opt.o1
// MODE: run
// CFLAGS: -fPIC -O1
#include <stdio.h>
static int sq(int x) { return x * x; }
int main(void) {
  int s = 0;
  for (int i = 0; i < 5; i++) s += sq(i);
  printf("%d\n", s);
  return 0;
}
