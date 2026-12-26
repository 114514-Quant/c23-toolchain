#define _DEFAULT_SOURCE 1
// FEATURES: libc.time_posix.clock_gettime libc.time_posix.CLOCK_MONOTONIC
// MODE: run
// EXIT: 0
#include <stdio.h>
#include <time.h>

/* CLOCK_MONOTONIC never goes backwards and the two calls are close
 * together. */
int main(void) {
  struct timespec a, b;
  if (clock_gettime(CLOCK_MONOTONIC, &a) != 0) return 1;
  if (a.tv_sec < 0) return 2;
  if (a.tv_nsec < 0 || a.tv_nsec >= 1000000000L) return 3;
  if (clock_gettime(CLOCK_MONOTONIC, &b) != 0) return 4;
  if (b.tv_sec < a.tv_sec) return 5;
  if (b.tv_sec == a.tv_sec && b.tv_nsec < a.tv_nsec) return 6;
  if (b.tv_sec - a.tv_sec > 60) return 7;
  printf("ok\n");
  return 0;
}
