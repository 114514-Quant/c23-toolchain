// FEATURES: libc.time.localtime_s libc.time.time libc.time.mktime
// MODE: run
// ORACLE: none
/* K.3.8.3.5 localtime_s: converts the calendar time to a broken-down time in *result, returning result; a null timer or null result is a violation */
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
  CHECK(localtime_s(&t, &r) == &r, 1);
  CHECK(mktime(&r) == t, 2);  /* round trip through the same time scale */
  hits = 0;
  set_constraint_handler_s(cnt);
  CHECK(localtime_s(NULL, &r) == NULL, 3);  /* null timer: violation */
  CHECK(hits == 1, 4);
  CHECK(localtime_s(&t, NULL) == NULL, 5);  /* null result: violation */
  CHECK(hits == 2, 6);
  return 0;
}
