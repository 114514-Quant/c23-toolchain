#define _DEFAULT_SOURCE 1
// FEATURES: libc.time_posix.clock_getres libc.time_posix.CLOCK_REALTIME libc.time_posix.CLOCK_MONOTONIC libc.time_posix.CLOCK_PROCESS_CPUTIME_ID libc.time_posix.CLOCK_THREAD_CPUTIME_ID
#include <stdio.h>
#include <time.h>
#include <errno.h>

/* clock_getres reports the resolution of a clock: a nonzero nanosecond value
 * below one second for all four supported ids.  An unknown clock id fails
 * with EINVAL. */
int main(void) {
  struct timespec r;
  clockid_t ids[4];
  int i;
  ids[0] = CLOCK_REALTIME;
  ids[1] = CLOCK_MONOTONIC;
  ids[2] = CLOCK_PROCESS_CPUTIME_ID;
  ids[3] = CLOCK_THREAD_CPUTIME_ID;
  for (i = 0; i < 4; i++) {
    if (clock_getres(ids[i], &r) != 0) return 10 + i;
    if (r.tv_sec != 0) return 20 + i;
    if (r.tv_nsec < 1 || r.tv_nsec >= 1000000000L) return 30 + i;
  }
  if (clock_getres((clockid_t) -1, &r) == 0) return 2;
  if (errno != EINVAL) return 3;
  printf("ok\n");
  return 0;
}
