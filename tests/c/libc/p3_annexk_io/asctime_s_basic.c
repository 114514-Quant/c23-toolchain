// FEATURES: libc.time.asctime_s
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.8.3.2 asctime_s: converts a normalized broken-down time into the 26-character " Www Mmm dd hh:mm:ss yyyy\n" form (K.3.8.3.2p4); maxsize >= 26 (K.3.8.3.2p2) */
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
  struct tm tmv;
  char b[64];
  time_t t = 1167609600;  /* 2007-01-01 00:00:00 UTC */
  gmtime_r(&t, &tmv);
  CHECK(asctime_s(b, sizeof b, &tmv) == 0, 1);
  CHECK(strcmp(b, "Mon Jan  1 00:00:00 2007\n") == 0, 2);
  return 0;
}
