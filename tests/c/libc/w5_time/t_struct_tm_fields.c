// FEATURES: libc.time.struct_tm libc.time.struct_timespec
// MODE: compile
#include <time.h>

/* C23 7.27.1: struct tm holds the nine broken-down fields; struct timespec
 * holds tv_sec (a time_t) and tv_nsec (a long). */
static struct tm tmv;
static struct timespec tsv;

int main(void) {
  int *f[9];
  f[0] = &tmv.tm_sec; f[1] = &tmv.tm_min; f[2] = &tmv.tm_hour;
  f[3] = &tmv.tm_mday; f[4] = &tmv.tm_mon; f[5] = &tmv.tm_year;
  f[6] = &tmv.tm_wday; f[7] = &tmv.tm_yday; f[8] = &tmv.tm_isdst;
  tsv.tv_sec = (time_t)0;
  tsv.tv_nsec = 0L;
  return (f[0] != f[8]) ? 0 : 1;
}
