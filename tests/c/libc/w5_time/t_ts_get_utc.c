// FEATURES: libc.time.timespec_get libc.time.time libc.time.struct_timespec
// MODE: run
// EXIT: 0
#include <stdio.h>
#include <time.h>

/* C23 7.27.2.5: timespec_get(ts, TIME_UTC) sets ts to the calendar time
 * and returns TIME_UTC. tv_nsec is in [0, 999999999]. */
int main(void) {
  struct timespec ts;
  time_t now = time(0);
  long long d;
  if (timespec_get(&ts, TIME_UTC) != TIME_UTC) return 1;
  if (ts.tv_nsec < 0 || ts.tv_nsec > 999999999L) return 2;
  d = (long long)ts.tv_sec - (long long)now;
  if (d < -2 || d > 2) return 3;
  if (ts.tv_sec < (time_t)946684800) return 4;
  printf("ok\n");
  return 0;
}
