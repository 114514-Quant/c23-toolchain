// FEATURES: lang.opt.o2
// MODE: run
// CFLAGS: -fPIC -O2
#include <stdio.h>
int g = 3;
static long loop(int n) {
  long s = 0;
  for (int i = 0; i < n; i++) s += g * i;
  return s;
}
int main(void) {
  printf("%ld\n", loop(5));
  return 0;
}
