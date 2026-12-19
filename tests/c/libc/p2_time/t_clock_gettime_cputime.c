#define _DEFAULT_SOURCE 1
// FEATURES: libc.time_posix.clock_gettime libc.time_posix.CLOCK_PROCESS_CPUTIME_ID
#include <stdio.h>
#include <time.h>

/* CLOCK_PROCESS_CPUTIME_ID counts processor time of the process: it advances
 * with a busy loop and never goes backwards. */
int main(void) {
  struct timespec a, b;
  volatile double x = 0.0;
  int i;
  if (clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &a) != 0) return 1;
  if (a.tv_nsec < 0 || a.tv_nsec >= 1000000000L) return 2;
  for (i = 0; i < 200000; i++) x += (double) i / 3.0;
  if (clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &b) != 0) return 3;
  if (b.tv_sec < a.tv_sec) return 4;
  if (b.tv_sec == a.tv_sec && b.tv_nsec < a.tv_nsec) return 5;
  printf("ok\n");
  return 0;
}
