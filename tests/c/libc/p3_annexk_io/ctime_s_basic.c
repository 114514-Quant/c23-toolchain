// FEATURES: libc.time.ctime_s libc.time.localtime_s libc.time.time
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.8.3.3 ctime_s: equivalent to asctime_s(s, maxsize, localtime_s(timer)) (K.3.8.3.3p4) */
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
  char b[64];
  time_t t = 1167609600;
  CHECK(ctime_s(b, sizeof b, &t) == 0, 1);
  CHECK(strlen(b) == 25 && b[24] == '\n' && b[25] == '\0', 2);
  return 0;
}
