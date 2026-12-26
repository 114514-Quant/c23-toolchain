#define _DEFAULT_SOURCE 1
// FEATURES: libc.time_posix.clock_nanosleep libc.time_posix.CLOCK_REALTIME
#include <time.h>
#include <stdio.h>

/* TIMER_ABSTIME sleeps until an absolute time on the given clock. */
int main(void) {
  struct timespec now, tgt, t0, t1;
  long long ns;
  if (clock_gettime(CLOCK_REALTIME, &now) != 0) return 1;
  tgt.tv_sec = now.tv_sec;
  tgt.tv_nsec = now.tv_nsec + 30000000L;
  if (tgt.tv_nsec >= 1000000000L) {
    tgt.tv_nsec -= 1000000000L;
    tgt.tv_sec += 1;
  }
  if (clock_gettime(CLOCK_MONOTONIC, &t0) != 0) return 2;
  if (clock_nanosleep(CLOCK_REALTIME, TIMER_ABSTIME, &tgt, &now) != 0) return 3;
  if (clock_gettime(CLOCK_MONOTONIC, &t1) != 0) return 4;
  ns = (long long) (t1.tv_sec - t0.tv_sec) * 1000000000L
     + (t1.tv_nsec - t0.tv_nsec);
  if (ns < 25000000L) return 5;   /* at least ~30 ms minus slack */
  if (ns > 1000000000L) return 6;
  printf("ok\n");
  return 0;
}
