// FEATURES: libc.time.asctime_s
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.8.3.2p2-p3 asctime_s runtime constraints: null s or null timeptr, maxsize < 26 or > RSIZE_MAX, non-normalized broken-down time (out-of-range tm fields) or calendar year outside [0,9999] are violations; on violation s[0] is set to '\0' (when s != NULL and maxsize is valid) and a nonzero value is returned */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stdint.h>
#include <wchar.h>
#include <time.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

int main(void) {
  struct tm tmv;
  char b[32];
  set_constraint_handler_s(cnt);

  memset(&tmv, 0, sizeof tmv);
  tmv.tm_year = 107;  /* 2007, otherwise normalized */
  tmv.tm_mday = 1;
  tmv.tm_wday = 1;

  /* tm_sec out of range (K.3.8.3.2p3: normalized time required) */
  tmv.tm_sec = 61;
  CHECK(asctime_s(b, sizeof b, &tmv) != 0, 1);
  CHECK(b[0] == '\0', 2);
  CHECK(hits == 1, 3);
  tmv.tm_sec = 0;

  /* tm_min out of range */
  tmv.tm_min = 60;
  CHECK(asctime_s(b, sizeof b, &tmv) != 0, 4);
  CHECK(hits == 2, 5);
  tmv.tm_min = 0;

  /* tm_mon out of range */
  tmv.tm_mon = 12;
  CHECK(asctime_s(b, sizeof b, &tmv) != 0, 5);
  CHECK(hits == 3, 6);
  tmv.tm_mon = 0;

  /* tm_mday out of range */
  tmv.tm_mday = 32;
  CHECK(asctime_s(b, sizeof b, &tmv) != 0, 7);
  CHECK(hits == 4, 8);
  tmv.tm_mday = 1;

  /* calendar year outside [0,9999] (K.3.8.3.2p3) */
  tmv.tm_year = -1901;  /* year -1 */
  CHECK(asctime_s(b, sizeof b, &tmv) != 0, 9);
  CHECK(hits == 5, 10);
  tmv.tm_year = 107;

  /* null timeptr (K.3.8.3.2p2) */
  CHECK(asctime_s(b, sizeof b, NULL) != 0, 11);
  CHECK(b[0] == '\0', 12);
  CHECK(hits == 6, 13);

  /* null s (K.3.8.3.2p2) */
  CHECK(asctime_s(NULL, sizeof b, &tmv) != 0, 14);
  CHECK(hits == 7, 15);

  /* maxsize < 26 (K.3.8.3.2p2) */
  CHECK(asctime_s(b, 25, &tmv) != 0, 16);
  CHECK(b[0] == '\0', 17);
  CHECK(hits == 8, 18);

  /* maxsize > RSIZE_MAX (K.3.8.3.2p2) */
  CHECK(asctime_s(b, (rsize_t)RSIZE_MAX + 1, &tmv) != 0, 19);
  CHECK(hits == 9, 20);

  /* normal call still succeeds */
  CHECK(asctime_s(b, sizeof b, &tmv) == 0, 21);
  CHECK(strcmp(b, "Mon Jan  1 00:00:00 2007\n") == 0, 22);
  CHECK(hits == 9, 23);
  return 0;
}
