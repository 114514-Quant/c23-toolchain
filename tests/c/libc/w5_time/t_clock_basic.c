// FEATURES: libc.time.clock libc.time.CLOCKS_PER_SEC
// MODE: run
// EXIT: 0
#include <stdio.h>
#include <time.h>

/* C23 7.27.2.1: clock() approximates the processor time used; (clock_t)-1
 * means unavailable. The value never decreases within the process. */
int main(void) {
  clock_t c1 = clock();
  clock_t c2;
  volatile double x = 0.0;
  int i;
  if (c1 == (clock_t)-1) return 1;
  if (c1 < 0) return 2;
  for (i = 0; i < 20000; i++) x += (double)i / 3.0;
  c2 = clock();
  if (c2 < c1) return 3;
  printf("ok\n");
  return 0;
}
