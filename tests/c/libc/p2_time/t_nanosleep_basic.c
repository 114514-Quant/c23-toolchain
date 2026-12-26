#define _DEFAULT_SOURCE 1
// FEATURES: libc.time_posix.nanosleep libc.time_posix.clock_gettime libc.time_posix.CLOCK_MONOTONIC
#include <stdio.h>
#include <time.h>

/* nanosleep sleeps at least the requested interval (measured on
 * CLOCK_MONOTONIC) and reports success. */
int main(void) {
  struct timespec req, rem, t0, t1;
  long long ns;
  req.tv_sec = 0;
  req.tv_nsec = 20000000L;   /* 20 ms */
  if (clock_gettime(CLOCK_MONOTONIC, &t0) != 0) return 1;
  if (nanosleep(&req, &rem) != 0) return 2;
  if (clock_gettime(CLOCK_MONOTONIC, &t1) != 0) return 3;
  ns = (long long) (t1.tv_sec - t0.tv_sec) * 1000000000L
     + (t1.tv_nsec - t0.tv_nsec);
  if (ns < 20000000L) return 4;          /* slept less than requested */
  if (ns > 1000000000L) return 5;        /* slept far too long */
  printf("ok\n");
  return 0;
}
