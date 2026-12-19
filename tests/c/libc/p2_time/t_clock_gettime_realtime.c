#define _DEFAULT_SOURCE 1
// FEATURES: libc.time_posix.clock_gettime libc.time_posix.CLOCK_REALTIME
// MODE: run
// EXIT: 0
#include <stdio.h>
#include <time.h>

/* CLOCK_REALTIME is wall-clock time since the epoch: the seconds count must
 * be past 2001-09-09 (1e9) and the nanoseconds in [0, 1e9).  Successive
 * calls never go backwards. */
int main(void) {
  struct timespec a, b;
  if (clock_gettime(CLOCK_REALTIME, &a) != 0) return 1;
  if (a.tv_sec < 1000000000) return 2;
  if (a.tv_nsec < 0 || a.tv_nsec >= 1000000000L) return 3;
  if (clock_gettime(CLOCK_REALTIME, &b) != 0) return 4;
  if (b.tv_sec < a.tv_sec) return 5;
  if (b.tv_sec == a.tv_sec && b.tv_nsec < a.tv_nsec) return 6;
  printf("ok\n");
  return 0;
}
