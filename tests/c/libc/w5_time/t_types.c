// FEATURES: libc.time.clock_t libc.time.time_t libc.time.CLOCKS_PER_SEC libc.time.TIME_UTC libc.time.struct_tm libc.time.struct_timespec
// MODE: compile
#include <time.h>

/* time_t and clock_t are arithmetic types capable of holding the described
 * times (C23 7.27.1); the clock bases keep their C23 values. */
_Static_assert(TIME_UTC == 1, "TIME_UTC");
_Static_assert(TIME_MONOTONIC == 2, "TIME_MONOTONIC");
_Static_assert(CLOCKS_PER_SEC > 1, "CLOCKS_PER_SEC");

time_t g_t = (time_t)0;
clock_t g_c = (clock_t)0;
struct tm g_tm;
struct timespec g_ts;

int main(void) {
  g_ts.tv_sec = g_t;
  g_ts.tv_nsec = 0;
  g_tm.tm_year = 70;
  g_tm.tm_isdst = 0;
  g_c = (clock_t)CLOCKS_PER_SEC;
  return (g_t == (time_t)0 && g_c > 0) ? 0 : 1;
}
