// FEATURES: libc.stdio.vsnprintf_s
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.5.3.13p2 vsnprintf_s runtime-constraint violations: %n in the format, a null %s argument and a null format are violations; truncation is not a violation */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <errno.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

static int call_vn(char *s, rsize_t n, const char *fmt, ...) {
  va_list ap;
  int r;
  va_start(ap, fmt);
  r = vsnprintf_s(s, n, fmt, ap);
  va_end(ap);
  return r;
}

int main(void) {
  char b[8];
  set_constraint_handler_s(cnt);
  CHECK(call_vn(b, sizeof b, "%nb") == -1, 1);  /* %n: violation */
  CHECK(hits == 1 && b[0] == '\0', 2);
  hits = 0;
  CHECK(call_vn(b, sizeof b, "%s", (char *)NULL) == -1, 3);  /* null %s argument */
  CHECK(hits == 1, 4);
  hits = 0;
  CHECK(call_vn(b, sizeof b, NULL) == -1, 5);  /* null format */
  CHECK(hits == 1, 6);
  hits = 0;
  CHECK(call_vn(b, 4, "%d", 12345) == 5, 7);  /* truncation is not a violation */
  CHECK(hits == 0, 8);
  CHECK(strcmp(b, "123") == 0, 9);
  return 0;
}
