// FEATURES: libc.time.gmtime_s libc.time.localtime_s libc.time.time
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.8.3.4 gmtime_s: converts the calendar time to a UTC broken-down time in *result (p4-p5) */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <wchar.h>
#include <time.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

int main(void) {
  struct tm r;
  time_t t = 1167609600;  /* 2007-01-01 00:00:00 UTC */
  CHECK(gmtime_s(&t, &r) == &r, 1);
  CHECK(r.tm_year == 107 && r.tm_mon == 0 && r.tm_mday == 1, 2);
  CHECK(r.tm_hour == 0 && r.tm_min == 0 && r.tm_sec == 0, 3);
  CHECK(localtime_s(&t, &r) == &r, 4);
  return 0;
}
