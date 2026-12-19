#define _DEFAULT_SOURCE 1
// FEATURES: libc.time_posix.clock_nanosleep libc.time_posix.CLOCK_MONOTONIC
#include <time.h>
#include <stdio.h>

/* clock_nanosleep with flags = 0 sleeps relative to the given clock and
 * returns 0. */
int main(void) {
  struct timespec req, rem, t0, t1;
  long long ns;
  req.tv_sec = 0;
  req.tv_nsec = 20000000L;
  if (clock_gettime(CLOCK_MONOTONIC, &t0) != 0) return 1;
  if (clock_nanosleep(CLOCK_MONOTONIC, 0, &req, &rem) != 0) return 2;
  if (clock_gettime(CLOCK_MONOTONIC, &t1) != 0) return 3;
  ns = (long long) (t1.tv_sec - t0.tv_sec) * 1000000000L
     + (t1.tv_nsec - t0.tv_nsec);
  if (ns < 20000000L) return 4;
  if (ns > 1000000000L) return 5;
  printf("ok\n");
  return 0;
}
