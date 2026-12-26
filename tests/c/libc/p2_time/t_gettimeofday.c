#define _DEFAULT_SOURCE 1
// FEATURES: libc.sys_time.gettimeofday libc.sys_time.struct_timeval libc.time_posix.clock_gettime libc.time_posix.CLOCK_REALTIME
#include <stdio.h>
#include <time.h>
#include <sys/time.h>

/* gettimeofday fills struct timeval with wall-clock time consistent with
 * CLOCK_REALTIME; successive calls never go backwards. */
int main(void) {
  struct timeval a, b;
  struct timespec ts;
  if (gettimeofday(&a, 0) != 0) return 1;
  if (a.tv_sec < 1000000000) return 2;
  if (a.tv_usec < 0 || a.tv_usec >= 1000000) return 3;
  if (gettimeofday(&b, 0) != 0) return 4;
  if (b.tv_sec < a.tv_sec) return 5;
  if (b.tv_sec == a.tv_sec && b.tv_usec < a.tv_usec) return 6;
  if (clock_gettime(CLOCK_REALTIME, &ts) != 0) return 7;
  if (ts.tv_sec - a.tv_sec > 2 || a.tv_sec - ts.tv_sec > 2) return 8;
  printf("ok\n");
  return 0;
}
