// FEATURES: libc.time.ctime_s
// MODE: run
// ORACLE: none
/* K.3.8.3.3p2 ctime_s runtime constraints: null s/timer, maxsize < 26 and maxsize > RSIZE_MAX are violations; s[0] is set to '\0' */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <errno.h>
#include <wchar.h>
#include <time.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

int main(void) {
  char b[64];
  time_t t = 1167609600;
  set_constraint_handler_s(cnt);
  CHECK(ctime_s(b, (rsize_t)25, &t) != 0, 1);  /* maxsize < 26 */
  CHECK(b[0] == '\0', 2);
  CHECK(hits == 1, 3);
  hits = 0;
  CHECK(ctime_s(b, (rsize_t)RSIZE_MAX + 1, &t) != 0, 4);  /* maxsize > RSIZE_MAX */
  CHECK(hits == 1, 5);
  hits = 0;
  CHECK(ctime_s(NULL, (rsize_t)sizeof b, &t) != 0, 6);  /* null s */
  CHECK(ctime_s(b, (rsize_t)sizeof b, NULL) != 0, 7);   /* null timer */
  CHECK(hits == 2, 8);
  CHECK(ctime_s(b, (rsize_t)sizeof b, &t) == 0, 9);  /* normal case */
  CHECK(hits == 2, 10);
  return 0;
}
