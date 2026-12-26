// FEATURES: libc.time.gmtime_s libc.time.localtime_s
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.8.3.4p2-p3 gmtime_s runtime constraints: null timer and null result are violations; NULL is returned */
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
  set_constraint_handler_s(cnt);
  CHECK(gmtime_s(NULL, &r) == NULL, 1);  /* null timer: violation */
  CHECK(hits == 1, 2);
  hits = 0;
  CHECK(gmtime_s((time_t *)1, NULL) == NULL, 3);  /* null result: violation */
  CHECK(hits == 1, 4);
  hits = 0;
  CHECK(localtime_s(NULL, &r) == NULL, 5);
  CHECK(hits == 1, 6);
  return 0;
}
